// Konfigurasi sistem dari MicroSD:
//   /RETROPHONE/SYSTEM/config.json   -> Wi-Fi, zona waktu, server NTP (diedit di PC)
//   /RETROPHONE/SYSTEM/settings.json -> preferensi pengguna (kecerahan)
// File dibuat dengan nilai default bila belum ada.
#pragma once
#include <Arduino.h>

namespace settings {

struct Config {
  String wifiSsid;
  String wifiPassword;
  String timezone = "WIB-7";     // POSIX TZ, UTC+7
  String ntpServer = "pool.ntp.org";
};

struct Prefs {
  uint8_t brightness = 200;      // 0..255
};

void load();
bool savePrefs();

Config& config();
Prefs& prefs();

}  // namespace settings
