#include "settings.h"
#include "core/storage_manager.h"

namespace settings {

static Config s_config;
static Prefs s_prefs;

static void writeDefaultConfig() {
  JsonDocument doc;
  doc["wifi"]["ssid"] = "";
  doc["wifi"]["password"] = "";
  doc["timezone"] = s_config.timezone;
  doc["ntp_server"] = s_config.ntpServer;
  storage::Result r = storage::writeJson(storage::path::CONFIG, doc);
  Serial.printf("[settings] config.json default dibuat: %s\n", storage::resultText(r));
}

void load() {
  JsonDocument doc;
  storage::Result r = storage::readJson(storage::path::CONFIG, doc);
  if (r == storage::Result::Ok) {
    s_config.wifiSsid = doc["wifi"]["ssid"] | "";
    s_config.wifiPassword = doc["wifi"]["password"] | "";
    s_config.timezone = doc["timezone"] | "WIB-7";
    s_config.ntpServer = doc["ntp_server"] | "pool.ntp.org";
  } else if (r == storage::Result::NotFound) {
    writeDefaultConfig();
  } else {
    Serial.printf("[settings] config.json: %s (memakai default)\n", storage::resultText(r));
  }

  doc.clear();
  r = storage::readJson(storage::path::SETTINGS, doc);
  if (r == storage::Result::Ok) {
    s_prefs.brightness = doc["brightness"] | 200;
  } else if (r == storage::Result::NotFound) {
    savePrefs();
  } else {
    Serial.printf("[settings] settings.json: %s (memakai default)\n", storage::resultText(r));
  }
  if (s_prefs.brightness < 10) s_prefs.brightness = 10;  // cegah layar gelap total
}

bool savePrefs() {
  JsonDocument doc;
  doc["brightness"] = s_prefs.brightness;
  storage::Result r = storage::writeJson(storage::path::SETTINGS, doc);
  if (r != storage::Result::Ok) {
    Serial.printf("[settings] simpan settings.json: %s\n", storage::resultText(r));
  }
  return r == storage::Result::Ok;
}

Config& config() { return s_config; }
Prefs& prefs() { return s_prefs; }

}  // namespace settings
