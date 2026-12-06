#include "settings_screen.h"
#include <Arduino.h>
#include <WiFi.h>
#include <esp_flash.h>
#include <lvgl.h>
#include "config.h"
#include "core/screen_manager.h"
#include "core/settings.h"
#include "core/storage_manager.h"
#include "core/time_service.h"
#include "hardware/display.h"
#include "ui/components/widgets.h"
#include "ui/screens/common_screens.h"
#include "ui/theme/theme.h"

namespace ui {

static String formatBytes(uint64_t b) {
  char buf[24];
  if (b >= 1000000000ULL) snprintf(buf, sizeof(buf), "%.2f GB", b / 1e9);
  else if (b >= 1000000ULL) snprintf(buf, sizeof(buf), "%.1f MB", b / 1e6);
  else snprintf(buf, sizeof(buf), "%.1f KB", b / 1e3);
  return buf;
}

static String deviceInfoText() {
  uint32_t flashSize = 0;
  esp_flash_get_size(nullptr, &flashSize);
  String s;
  s += "Firmware: " FW_NAME " " FW_VERSION "\n";
  s += "Chip: " + String(ESP.getChipModel()) + " @ " + String(ESP.getCpuFreqMHz()) + " MHz\n";
  s += "Flash: " + String(flashSize / (1024 * 1024)) + " MB\n";
  s += "PSRAM: " + String(ESP.getFreePsram() / 1024) + " / " + String(ESP.getPsramSize() / 1024) + " KB free\n";
  s += "Heap: " + String(ESP.getFreeHeap() / 1024) + " KB free\n";
  s += "Uptime: " + String(millis() / 1000) + " s\n\n";
  s += "SD: " + String(storage::statusText()) + "\n";
  if (storage::available()) {
    s += "Type: " + String(storage::cardType()) + "\n";
    s += "Used: " + formatBytes(storage::usedBytes()) + " / " + formatBytes(storage::totalBytes()) + "\n";
  }
  s += "\nTime: " + String(timesvc::sourceText());
  if (timesvc::valid()) s += " (" + timesvc::stamp() + ")";
  s += "\nWi-Fi: ";
  if (timesvc::wifiConnected()) s += WiFi.SSID() + " " + WiFi.localIP().toString();
  else if (settings::config().wifiSsid.length()) s += "connecting...";
  else s += "not configured";
  return s;
}

void openDeviceInfo() { showMessage("DEVICE INFO", deviceInfoText()); }

// ---------------------------------------------------------------- Storage
class StorageScreen : public Screen {
 public:
  const char* name() const override { return "Storage"; }
  void build(lv_obj_t* root) override {
    Layout l = makeLayout(root, "STORAGE", HINT_LIST);
    list_ = makeList(l.content);
    status_ = lv_list_add_text(list_, "");
    lv_obj_set_style_bg_color(status_, lv_color_hex(theme::BG), 0);
    lv_obj_set_style_text_color(status_, lv_color_hex(theme::TEXT), 0);
    lv_label_set_long_mode(status_, LV_LABEL_LONG_WRAP);
    addItem(list_, group(), LV_SYMBOL_REFRESH, "Remount SD card", onRemount, this);
  }
  void onResume() override { refresh(); }

 private:
  void refresh() {
    String s = storage::statusText();
    if (storage::available()) {
      s += "\nType: " + String(storage::cardType());
      s += "\nUsed: " + formatBytes(storage::usedBytes());
      s += "\nTotal: " + formatBytes(storage::totalBytes());
    } else {
      s += "\nInsert a FAT32 card,\nthen choose Remount.";
    }
    lv_label_set_text(status_, s.c_str());
    lv_obj_set_style_text_color(status_, lv_color_hex(storage::available() ? theme::SUCCESS : theme::DANGER), 0);
  }
  static void onRemount(lv_event_t* e) {
    auto* self = static_cast<StorageScreen*>(lv_event_get_user_data(e));
    storage::remount();
    if (storage::available()) settings::load();
    self->refresh();
    statusBarUpdate();
  }
  lv_obj_t* list_ = nullptr;
  lv_obj_t* status_ = nullptr;
};

// ---------------------------------------------------------------- Settings
class SettingsScreen : public Screen {
 public:
  const char* name() const override { return "Settings"; }
  void build(lv_obj_t* root) override {
    Layout l = makeLayout(root, "SETTINGS", HINT_LIST);
    list_ = makeList(l.content);
    brightness_ = addItem(list_, group(), LV_SYMBOL_EYE_OPEN, "", onBrightness, this);
    time_ = addItem(list_, group(), LV_SYMBOL_BELL, "", onTime, this);
    addItem(list_, group(), LV_SYMBOL_SD_CARD, "Storage", onStorage, this);
    wifi_ = addItem(list_, group(), LV_SYMBOL_WIFI, "", onWifi, this);
    addItem(list_, group(), LV_SYMBOL_HOME, "Device info", onInfo, this);
  }
  void onResume() override { refresh(); }
  void onTick() override { refresh(); }

 private:
  void refresh() {
    char buf[48];
    int pct = (settings::prefs().brightness * 100 + 127) / 255;
    snprintf(buf, sizeof(buf), "Brightness: %d%%", pct);
    setItemText(brightness_, buf);
    snprintf(buf, sizeof(buf), "Date & time: %s", timesvc::valid() ? timesvc::hhmm().c_str() : "not set");
    setItemText(time_, buf);
    const String& ssid = settings::config().wifiSsid;
    snprintf(buf, sizeof(buf), "Wi-Fi: %s", ssid.length() ? (timesvc::wifiConnected() ? "connected" : "offline")
                                                           : "not configured");
    setItemText(wifi_, buf);
  }

  static void onBrightness(lv_event_t* e) {
    auto* self = static_cast<SettingsScreen*>(lv_event_get_user_data(e));
    static const uint8_t levels[] = {64, 128, 191, 255};
    uint8_t cur = settings::prefs().brightness;
    uint8_t next = levels[0];
    for (uint8_t lv : levels) {
      if (lv > cur) { next = lv; break; }
    }
    settings::prefs().brightness = next;
    display::setBrightness(next);
    if (!settings::savePrefs() && !storage::available()) {
      Serial.println(F("[settings] kecerahan tidak tersimpan (SD tidak tersedia)"));
    }
    self->refresh();
  }

  static void onTime(lv_event_t*) {
    editText("DATE & TIME", timesvc::stamp(), 16, TextKind::DateTime, [](const String& v) {
      int y, mo, d, h, mi;
      if (!timesvc::parseStamp(v, y, mo, d, h, mi) || !timesvc::setLocal(y, mo, d, h, mi)) {
        showMessage("DATE & TIME", "Invalid value.\nUse format:\nYYYY-MM-DD HH:MM");
        return;
      }
      statusBarUpdate();
    });
  }

  static void onStorage(lv_event_t*) { screens::open<StorageScreen>(); }

  static void onWifi(lv_event_t*) {
    showMessage("WI-FI",
                "Wi-Fi is used only for network time (NTP).\n\n"
                "Edit /RETROPHONE/SYSTEM/config.json on a PC: set wifi.ssid and wifi.password, "
                "then restart the device.\n\nTimezone: " + settings::config().timezone);
  }

  static void onInfo(lv_event_t*) { openDeviceInfo(); }

  lv_obj_t* list_ = nullptr;
  lv_obj_t* brightness_ = nullptr;
  lv_obj_t* time_ = nullptr;
  lv_obj_t* wifi_ = nullptr;
};

void openSettings() { screens::open<SettingsScreen>(); }

}  // namespace ui
