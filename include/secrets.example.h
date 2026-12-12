#pragma once

// Copy to include/secrets.h (git-ignored) and fill in your network.
//
// Router network: AIR2DMX and ESP32 join the same Wi-Fi; SNTP works,
// so scheduled fades run.
// AIR2DMX hotspot: use its SSID/password instead. There is no internet
// there, so the clock never syncs and the schedule stays paused.

#define AUTO_ARTNET_WIFI_SSID "your-ssid"
#define AUTO_ARTNET_WIFI_PASSWORD "your-password"
