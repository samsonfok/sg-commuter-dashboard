#include "services/weather_service.h"

#include <ArduinoJson.h>
#include <WiFi.h>

#include <cmath>
#include <cstdio>
#include <cstring>

#include "app_config.h"
#include "net/http_client.h"

namespace {

// Shown only until the first fetch ever succeeds - "-" matches the dash
// convention already used elsewhere on the dashboard for "no data".
const Weather kNoDataWeather = {"Unavailable", "-", "-"};

// Last successful reading; the Weather returned to callers points into
// these buffers. Only overwritten on a fully successful fetch, so a
// failed refetch can't clobber what's still being rendered.
char gCondition[48];
char gTempC[8];
char gFeelsLikeC[8];
bool gHaveCache = false;
time_t gLastUpdated = 0;

// Port of nea_client._get: shared envelope handling for all three
// endpoints ({"code": 0, "data": {...}}). Returns false (and logs) on any
// transport, HTTP, JSON, or API-level error.
bool neaGet(const char *path, JsonDocument &doc, const JsonDocument &filter) {
  String url = String(NEA_BASE_URL) + path;
  HttpResponse response = httpGet(url, nullptr, 0, NEA_TIMEOUT_MS);
  if (!response.ok()) {
    Serial.printf("[weather] %s: HTTP %d\n", path, response.statusCode);
    return false;
  }
  DeserializationError err = deserializeJson(doc, response.body, DeserializationOption::Filter(filter));
  if (err != DeserializationError::Ok) {
    Serial.printf("[weather] %s: JSON parse failed (%s)\n", path, err.c_str());
    return false;
  }
  if (doc["code"].as<int>() != 0) {
    Serial.printf("[weather] %s: API error code %d\n", path, doc["code"].as<int>());
    return false;
  }
  return true;
}

// Port of nea_client._reading_for_station: air-temperature and
// relative-humidity share the same response shape.
bool fetchReading(const char *path, float &value) {
  JsonDocument filter;
  filter["code"] = true;
  JsonObject readingFilter = filter["data"]["readings"].add<JsonObject>();
  JsonObject pointFilter = readingFilter["data"].add<JsonObject>();
  pointFilter["stationId"] = true;
  pointFilter["value"] = true;

  JsonDocument doc;
  if (!neaGet(path, doc, filter)) {
    return false;
  }
  JsonArrayConst readings = doc["data"]["readings"];
  if (readings.isNull() || readings.size() == 0) {
    Serial.printf("[weather] %s: no readings\n", path);
    return false;
  }
  for (JsonObjectConst point : readings[0]["data"].as<JsonArrayConst>()) {
    const char *stationId = point["stationId"];
    if (stationId != nullptr && strcmp(stationId, NEA_STATION_ID) == 0) {
      value = point["value"].as<float>();
      return true;
    }
  }
  Serial.printf("[weather] %s: station %s not in response\n", path, NEA_STATION_ID);
  return false;
}

// Port of nea_client.fetch_two_hour_forecast. On success writes the raw
// forecast text ("Partly Cloudy (Night)") into buf.
bool fetchForecast(char *buf, size_t bufLen) {
  JsonDocument filter;
  filter["code"] = true;
  JsonObject itemFilter = filter["data"]["items"].add<JsonObject>();
  JsonObject forecastFilter = itemFilter["forecasts"].add<JsonObject>();
  forecastFilter["area"] = true;
  forecastFilter["forecast"] = true;

  JsonDocument doc;
  if (!neaGet("/two-hr-forecast", doc, filter)) {
    return false;
  }
  JsonArrayConst items = doc["data"]["items"];
  if (items.isNull() || items.size() == 0) {
    Serial.println("[weather] /two-hr-forecast: no items");
    return false;
  }
  for (JsonObjectConst entry : items[0]["forecasts"].as<JsonArrayConst>()) {
    const char *area = entry["area"];
    const char *forecast = entry["forecast"];
    if (area != nullptr && forecast != nullptr && strcmp(area, NEA_FORECAST_AREA) == 0) {
      snprintf(buf, bufLen, "%s", forecast);
      return true;
    }
  }
  Serial.printf("[weather] /two-hr-forecast: area %s not in response\n", NEA_FORECAST_AREA);
  return false;
}

// Port of weather_provider._clean_condition: NEA's forecast text carries
// a "(Day)"/"(Night)" qualifier; dropped since the widget's condition
// column is narrow and the qualifier isn't essential information.
void stripSuffix(char *s, const char *suffix) {
  size_t len = strlen(s), sufLen = strlen(suffix);
  if (len >= sufLen && strcmp(s + len - sufLen, suffix) == 0) {
    s[len - sufLen] = '\0';
  }
}

// Port of weather_provider._heat_index_c: NOAA/Rothfusz heat index
// regression, computed in Fahrenheit (its native units) and converted
// back to Celsius. Singapore's climate sits well within its valid range.
float heatIndexC(float tempC, float humidityPct) {
  float t = tempC * 9.0f / 5.0f + 32.0f;
  float r = humidityPct;
  float heatIndexF = -42.379f + 2.04901523f * t + 10.14333127f * r - 0.22475541f * t * r - 0.00683783f * t * t -
                     0.05481717f * r * r + 0.00122874f * t * t * r + 0.00085282f * t * r * r -
                     0.00000199f * t * t * r * r;
  return (heatIndexF - 32.0f) * 5.0f / 9.0f;
}

bool fetchLiveWeather() {
  if (WiFi.status() != WL_CONNECTED) {
    return false;
  }
  float tempC, humidityPct;
  char condition[sizeof(gCondition)];
  if (!fetchReading("/air-temperature", tempC) || !fetchReading("/relative-humidity", humidityPct) ||
      !fetchForecast(condition, sizeof(condition))) {
    return false;
  }
  stripSuffix(condition, " (Day)");
  stripSuffix(condition, " (Night)");

  snprintf(gCondition, sizeof(gCondition), "%s", condition);
  snprintf(gTempC, sizeof(gTempC), "%ld", lroundf(tempC));
  snprintf(gFeelsLikeC, sizeof(gFeelsLikeC), "%ld", lroundf(heatIndexC(tempC, humidityPct)));
  gHaveCache = true;
  gLastUpdated = time(nullptr);
  return true;
}

}  // namespace

Weather getWeather(bool &usingCache, time_t &lastUpdated) {
  bool fresh = fetchLiveWeather();
  lastUpdated = gLastUpdated;
  if (!fresh && !gHaveCache) {
    Serial.println("[weather] unavailable, no cache yet - rendering no-data placeholder");
    usingCache = false;
    return kNoDataWeather;
  }
  if (!fresh) {
    Serial.println("[weather] unavailable, using cached reading");
  }
  usingCache = !fresh;
  return {gCondition, gTempC, gFeelsLikeC};
}
