#include "net/http_client.h"

#include <HTTPClient.h>
#include <WiFiClientSecure.h>

HttpResponse httpGet(const String &url, const HttpHeader *headers, uint8_t headerCount, uint32_t timeoutMs) {
  HttpResponse response{0, ""};

  WiFiClientSecure client;
  // Sprint simplification: no CA bundle yet, so TLS is unauthenticated.
  // Revisit with a pinned root cert before this leaves the desk.
  client.setInsecure();

  HTTPClient http;
  http.setConnectTimeout(timeoutMs);
  http.setTimeout(timeoutMs);
  if (!http.begin(client, url)) {
    return response;
  }

  for (uint8_t i = 0; i < headerCount; i++) {
    http.addHeader(headers[i].name, headers[i].value);
  }

  int status = http.GET();
  if (status > 0) {
    response.statusCode = status;
    response.body = http.getString();
  }

  http.end();
  return response;
}
