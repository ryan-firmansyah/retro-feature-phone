// =============================================================================
//  Retro Feature Phone — Prototype V1.1 — firmware utama (env: app)
//  Alur (Bab 4.1): Joystick -> Input Manager -> Screen/App Manager -> LVGL
//                  -> Display;  Aplikasi -> Storage Manager -> MicroSD
// =============================================================================
#include <Arduino.h>
#include "config.h"
#include "hardware/display.h"
#include "core/app_manager.h"
#include "core/input_manager.h"
#include "core/screen_manager.h"
#include "core/settings.h"
#include "core/storage_manager.h"
#include "core/time_service.h"
#include "apps/home/home_screen.h"
#include "apps/calendar/calendar_store.h"
#include "apps/notes/notes_store.h"
#include "apps/tasks/tasks_store.h"
#include "ui/components/widgets.h"
#include "ui/screens/common_screens.h"
#include "ui/lvgl_port.h"
#include "ui/theme/theme.h"

static void fatal(const char* msg) {
  Serial.printf("[FATAL] %s\n", msg);
  while (true) delay(1000);
}

void setup() {
  Serial.begin(LOG_BAUD);
  delay(300);
  Serial.printf("\n[boot] %s %s\n", FW_NAME, FW_VERSION);

  // CS MicroSD HIGH sebelum perangkat SPI apa pun diinisialisasi (DEVLOG D-04).
  pinMode(PIN_SD_CS, OUTPUT);
  digitalWrite(PIN_SD_CS, HIGH);

  if (!display::begin()) fatal("display init gagal");
  display::setBrightness(0);   // nyalakan setelah frame pertama siap
  if (!lvgl_port::begin()) fatal("LVGL init gagal");
  theme::init(lvgl_port::display());

  // Storage & konfigurasi
  storage::begin();
  if (storage::available()) settings::load();
  timesvc::begin(settings::config().timezone.c_str());
  timesvc::startNtp(settings::config().wifiSsid.c_str(), settings::config().wifiPassword.c_str(),
                    settings::config().ntpServer.c_str());

  // Data aplikasi untuk ringkasan di Home
  tasks::store().load();
  notes::store().load();
  calendar::store().load();

  input::begin();
  apps::registerAll();
  screens::begin();
  ui::statusBarCreate();
  screens::push(home::create());
  screens::process();
  lvgl_port::handle();
  display::setBrightness(settings::prefs().brightness);

  Serial.printf("[boot] selesai dalam %lu ms | heap %u KB | PSRAM %u KB\n", (unsigned long)millis(),
                (unsigned)(ESP.getFreeHeap() / 1024), (unsigned)(ESP.getFreePsram() / 1024));
}

void loop() {
  static uint32_t lastStatus = 0;

  UiEvent ev;
  while (input::poll(ev)) {
    screens::handleEvent(ev);
  }

  lvgl_port::handle();
  screens::process();
  timesvc::loop();

  switch (storage::poll()) {
    case storage::CardEvent::Removed:
      ui::statusBarUpdate();
      ui::showMessage("SD CARD", "Card removed.\nChanges cannot be saved\nuntil it is back.");
      break;
    case storage::CardEvent::Inserted:
      settings::load();
      tasks::store().load();
      notes::store().load();
      calendar::store().load();
      ui::statusBarUpdate();
      ui::showMessage("SD CARD", "Card detected.\nData reloaded.");
      break;
    default:
      break;
  }

  if (millis() - lastStatus >= 1000) {
    lastStatus = millis();
    ui::statusBarUpdate();
  }
  delay(2);
}
