#include "services/mrt_service.h"

#include <ArduinoJson.h>
#include <WiFi.h>

#include <cstdio>
#include <cstring>

#include "app_config.h"
#include "app_secrets.h"
#include "mrt_config_gen.h"
#include "net/http_client.h"

namespace {

constexpr uint8_t kMaxMessages = 2;
constexpr size_t kMessageBufLen = 200;

// Data model from the design doc: per-line states in config order, plus
// the Message[] advisories - preserved in the model and cache for
// diagnostics even though the widget doesn't render them (v1).
struct MrtStatus {
  MrtLine lines[MRT_LINE_CONFIGS_COUNT];
  char messages[kMaxMessages][kMessageBufLen];
  uint8_t messageCount;
};

// Last successful fetch; only overwritten on a fully successful parse, so
// a failed refetch can't clobber what's still being rendered.
MrtStatus gCache;
bool gHaveCache = false;
time_t gLastUpdated = 0;

// All-operational fallback rows, derived from the same config table so
// the mock can never drift from the configuration.
MrtLine gMockLines[MRT_LINE_CONFIGS_COUNT];
bool gMockInitialized = false;

const MrtLine *mockLines() {
  if (!gMockInitialized) {
    for (uint8_t i = 0; i < MRT_LINE_CONFIGS_COUNT; i++) {
      gMockLines[i] = {MRT_LINE_CONFIGS[i].display, MrtLineState::Operational};
    }
    gMockInitialized = true;
  }
  return gMockLines;
}

int8_t configIndexForApiCode(const char *apiCode) {
  for (uint8_t i = 0; i < MRT_LINE_CONFIGS_COUNT; i++) {
    if (strcmp(MRT_LINE_CONFIGS[i].apiCode, apiCode) == 0) {
      return (int8_t)i;
    }
  }
  return -1;
}

// Advisories are logged only when they change - at a 60s poll cadence,
// logging every cycle would drown the serial console.
bool messagesChanged(const MrtStatus &fresh) {
  if (!gHaveCache || fresh.messageCount != gCache.messageCount) {
    return true;
  }
  for (uint8_t i = 0; i < fresh.messageCount; i++) {
    if (strcmp(fresh.messages[i], gCache.messages[i]) != 0) {
      return true;
    }
  }
  return false;
}

bool fetchLiveStatus(MrtStatus &out) {
  if (WiFi.status() != WL_CONNECTED) {
    return false;
  }
  if (LTA_ACCOUNT_KEY[0] == '\0') {
    return false;
  }

  String url = String(LTA_BASE_URL) + "/TrainServiceAlerts";
  const HttpHeader headers[] = {
      {"AccountKey", LTA_ACCOUNT_KEY},
      {"accept", "application/json"},
  };
  HttpResponse response = httpGet(url, headers, 2, LTA_TIMEOUT_MS);
  if (!response.ok()) {
    Serial.printf("[mrt] HTTP %d\n", response.statusCode);
    return false;
  }

  JsonDocument filter;
  filter["value"]["Status"] = true;
  filter["value"]["AffectedSegments"].add<JsonObject>()["Line"] = true;
  JsonObject messageFilter = filter["value"]["Message"].add<JsonObject>();
  messageFilter["Content"] = true;
  messageFilter["CreatedDate"] = true;

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, response.body, DeserializationOption::Filter(filter));
  if (err != DeserializationError::Ok) {
    Serial.printf("[mrt] JSON parse failed (%s)\n", err.c_str());
    return false;
  }
  JsonObjectConst value = doc["value"];
  if (value.isNull() || value["Status"].isNull()) {
    Serial.println("[mrt] response missing 'value.Status'");
    return false;
  }

  for (uint8_t i = 0; i < MRT_LINE_CONFIGS_COUNT; i++) {
    out.lines[i] = {MRT_LINE_CONFIGS[i].display, MrtLineState::Operational};
  }
  for (JsonObjectConst segment : value["AffectedSegments"].as<JsonArrayConst>()) {
    const char *apiCode = segment["Line"];
    if (apiCode == nullptr) {
      continue;
    }
    int8_t index = configIndexForApiCode(apiCode);
    if (index < 0) {
      Serial.printf("[mrt] ignoring unmapped line code '%s'\n", apiCode);
      continue;
    }
    out.lines[index].state = MrtLineState::Disrupted;
  }

  out.messageCount = 0;
  for (JsonObjectConst message : value["Message"].as<JsonArrayConst>()) {
    const char *content = message["Content"];
    if (content == nullptr || out.messageCount >= kMaxMessages) {
      continue;
    }
    snprintf(out.messages[out.messageCount], kMessageBufLen, "%s", content);
    out.messageCount++;
  }

  if (messagesChanged(out)) {
    if (out.messageCount == 0) {
      Serial.println("[mrt] advisories cleared");
    }
    for (JsonObjectConst message : value["Message"].as<JsonArrayConst>()) {
      const char *content = message["Content"];
      const char *createdDate = message["CreatedDate"];
      if (content != nullptr) {
        Serial.printf("[mrt] advisory (%s): %s\n", createdDate != nullptr ? createdDate : "?", content);
      }
    }
  }

  return true;
}

}  // namespace

MrtDataStatus getMrtLines(const MrtLine *&lines, uint8_t &lineCount, time_t &lastUpdated) {
  lineCount = MRT_LINE_CONFIGS_COUNT;

  MrtStatus fresh;
  if (fetchLiveStatus(fresh)) {
    gCache = fresh;
    gHaveCache = true;
    gLastUpdated = time(nullptr);
    lines = gCache.lines;
    lastUpdated = gLastUpdated;
    return MrtDataStatus::Live;
  }
  lastUpdated = gLastUpdated;
  if (gHaveCache) {
    Serial.println("[mrt] fetch failed, using cached status");
    lines = gCache.lines;
    return MrtDataStatus::Cached;
  }
  lines = mockLines();
  return MrtDataStatus::Mock;
}

bool getMrtHasAdvisory() { return gHaveCache && gCache.messageCount > 0; }
