#pragma once

// Reusable HTTPS GET client. Nothing in here is specific to any one API;
// service layers (bus, and later weather/MRT) build their own URLs and
// headers and interpret the body themselves.

#include <Arduino.h>

struct HttpHeader {
  const char *name;
  const char *value;
};

struct HttpResponse {
  // HTTP status code on a completed request; <= 0 means the request never
  // completed (connection/TLS/timeout failure) and body is empty.
  int statusCode;
  String body;

  bool ok() const { return statusCode == 200; }
};

HttpResponse httpGet(const String &url, const HttpHeader *headers, uint8_t headerCount, uint32_t timeoutMs);
