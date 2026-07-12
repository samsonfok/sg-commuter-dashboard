#pragma once

// Indirection so the firmware builds with or without a local secrets.h
// (which is gitignored - copy secrets.h.example to create it). Empty
// credentials make WiFi/fetch fail, which lands on the mock-data fallback.
#if __has_include("secrets.h")
#include "secrets.h"
#else
#define WIFI_SSID ""
#define WIFI_PASSWORD ""
#define LTA_ACCOUNT_KEY ""
#endif
