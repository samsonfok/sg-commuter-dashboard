#include "services/bus_service.h"

#include <ArduinoJson.h>
#include <WiFi.h>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>

#include "app_config.h"
#include "app_secrets.h"
#include "net/http_client.h"

namespace {

constexpr uint8_t kMaxStops = 8;
constexpr uint8_t kMaxServicesPerStop = 4;
constexpr size_t kEtaBufLen = 8;
constexpr const char *kNoArrival = "-";

// Storage the returned BusStop pointers refer into; the renderer's data
// model is non-owning const char*, so the live strings must outlive the
// render pass. Double-buffered: each fetch builds into the inactive bank
// and only flips it active once every stop succeeded, so a failed
// refetch can never clobber data the caller is still rendering (the
// scheduler keeps re-rendering the last good fetch between refreshes).
struct StopBank {
  BusStop stops[kMaxStops];
  BusService services[kMaxStops][kMaxServicesPerStop];
  char etas[kMaxStops][kMaxServicesPerStop][2][kEtaBufLen];
};
StopBank gBanks[2];
uint8_t gActiveBank = 0;

// Days since 1970-01-01 for a civil date (Howard Hinnant's algorithm).
// Used instead of mktime so ETA math never depends on the device's TZ
// setting - everything is computed in epoch seconds.
long long daysFromCivil(int y, int m, int d) {
  y -= m <= 2;
  long long era = (y >= 0 ? y : y - 399) / 400;
  unsigned yoe = (unsigned)(y - era * 400);
  unsigned doy = (unsigned)((153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1);
  unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (long long)doe - 719468;
}

// Parses LTA's EstimatedArrival format ("2026-07-12T14:35:21+08:00")
// into a UTC epoch timestamp.
bool parseIso8601(const char *s, time_t &out) {
  int y, mo, d, h, mi, se, offH, offM;
  char sign;
  if (sscanf(s, "%4d-%2d-%2dT%2d:%2d:%2d%c%2d:%2d", &y, &mo, &d, &h, &mi, &se, &sign, &offH, &offM) != 9) {
    return false;
  }
  if (sign != '+' && sign != '-') {
    return false;
  }
  long long secs = daysFromCivil(y, mo, d) * 86400LL + h * 3600 + mi * 60 + se;
  long long offset = offH * 3600LL + offM * 60;
  out = (time_t)(sign == '+' ? secs - offset : secs + offset);
  return true;
}

// Port of bus_provider._eta_from: writes "Arr" or whole minutes into buf,
// returns false when the service has no estimated arrival.
bool etaFrom(JsonObjectConst rawService, const char *key, char *buf) {
  const char *estimated = rawService[key]["EstimatedArrival"];
  if (estimated == nullptr || estimated[0] == '\0') {
    return false;
  }
  time_t arrival;
  if (!parseIso8601(estimated, arrival)) {
    return false;
  }
  double minutes = difftime(arrival, time(nullptr)) / 60.0;
  if (minutes <= 1) {
    snprintf(buf, kEtaBufLen, "Arr");
  } else {
    snprintf(buf, kEtaBufLen, "%ld", lround(minutes));
  }
  return true;
}

// Current SGT minutes-since-midnight, for peak-window comparisons.
// Self-contained (not reaching into main.cpp's sgtFromEpoch) to keep this
// module independently testable/portable, same as mrt_service.cpp.
int currentSgtMinutes() {
  time_t shifted = time(nullptr) + 8 * 3600;
  struct tm sgt;
  gmtime_r(&shifted, &sgt);
  return sgt.tm_hour * 60 + sgt.tm_min;
}

JsonObjectConst findByRoute(JsonArrayConst rawServices, const char *route) {
  for (JsonObjectConst raw : rawServices) {
    const char *serviceNo = raw["ServiceNo"];
    if (serviceNo != nullptr && strcmp(serviceNo, route) == 0) {
      return raw;
    }
  }
  return JsonObjectConst();
}

bool buildStop(StopBank &bank, const StopConfig &cfg, uint8_t stopIndex) {
  String url = String(LTA_BASE_URL) + "/v3/BusArrival?BusStopCode=" + cfg.code;
  const HttpHeader headers[] = {
      {"AccountKey", LTA_ACCOUNT_KEY},
      {"accept", "application/json"},
  };
  HttpResponse response = httpGet(url, headers, 2, LTA_TIMEOUT_MS);
  if (!response.ok()) {
    Serial.printf("[bus] stop %s: HTTP %d\n", cfg.code, response.statusCode);
    return false;
  }

  // Only the fields the dashboard uses survive parsing; a full response
  // carries operator/load/coordinate fields we would otherwise buffer.
  JsonDocument filter;
  JsonObject serviceFilter = filter["Services"].add<JsonObject>();
  serviceFilter["ServiceNo"] = true;
  serviceFilter["NextBus"]["EstimatedArrival"] = true;
  serviceFilter["NextBus2"]["EstimatedArrival"] = true;

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, response.body, DeserializationOption::Filter(filter));
  if (err != DeserializationError::Ok) {
    Serial.printf("[bus] stop %s: JSON parse failed (%s)\n", cfg.code, err.c_str());
    return false;
  }
  JsonArrayConst rawServices = doc["Services"];
  if (rawServices.isNull()) {
    Serial.printf("[bus] stop %s: response missing 'Services'\n", cfg.code);
    return false;
  }

  BusStop &stop = bank.stops[stopIndex];
  stop = {cfg.name, cfg.code, false, {}, bank.services[stopIndex], 0};

  for (uint8_t i = 0; i < cfg.serviceCount; i++) {
    const ServiceConfig &svcCfg = cfg.services[i];
    JsonObjectConst raw = findByRoute(rawServices, svcCfg.route);

    char *eta1Buf = bank.etas[stopIndex][i][0];
    char *eta2Buf = bank.etas[stopIndex][i][1];
    bool hasEta1 = !raw.isNull() && etaFrom(raw, "NextBus", eta1Buf);
    bool hasEta2 = !raw.isNull() && etaFrom(raw, "NextBus2", eta2Buf);

    if (!hasEta1 && svcCfg.peakOnly) {
      // A real response confirming no upcoming bus for a known peak-only
      // route: this stop has exactly one such route, so the whole stop
      // becomes the "no service" block (same rule as bus_provider.py).
      // BusArrival can't distinguish "outside operating hours" from
      // "should be running but isn't showing an arrival" from
      // "suspended" - it only ever reports "no arrival". We can at least
      // rule the first case in/out by clock time; the other two remain
      // indistinguishable, so "No Arrivals Reported" is deliberately
      // non-committal rather than implying either.
      int nowMin = currentSgtMinutes();
      bool inWindow = nowMin >= svcCfg.peakStartMin && nowMin < svcCfg.peakEndMin;
      stop.noService = true;
      stop.noServiceInfo = inWindow ? NoServiceInfo{svcCfg.route, svcCfg.destination, "No Arrivals Reported"}
                                     : NoServiceInfo{svcCfg.route, nullptr, "Peak Hours Only"};
      stop.services = nullptr;
      stop.serviceCount = 0;
      return true;
    }

    bank.services[stopIndex][i] = {
        svcCfg.route,
        svcCfg.destination,
        hasEta1 ? eta1Buf : kNoArrival,
        hasEta2 ? eta2Buf : kNoArrival,
    };
    stop.serviceCount++;
  }

  return true;
}

}  // namespace

bool fetchLiveBusStops(const BusStop *&stops, uint8_t &stopCount) {
  if (WiFi.status() != WL_CONNECTED) {
    return false;
  }
  if (LTA_ACCOUNT_KEY[0] == '\0') {
    Serial.println("[bus] no LTA account key configured");
    return false;
  }
  if (STOP_CONFIGS_COUNT > kMaxStops) {
    return false;
  }

  StopBank &bank = gBanks[1 - gActiveBank];
  for (uint8_t i = 0; i < STOP_CONFIGS_COUNT; i++) {
    if (STOP_CONFIGS[i].serviceCount > kMaxServicesPerStop) {
      return false;
    }
    if (!buildStop(bank, STOP_CONFIGS[i], i)) {
      return false;
    }
  }

  gActiveBank = 1 - gActiveBank;
  stops = bank.stops;
  stopCount = STOP_CONFIGS_COUNT;
  return true;
}
