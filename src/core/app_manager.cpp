#include "app_manager.h"
#include <Arduino.h>
#include <lvgl.h>
#include <vector>
#include "apps/tasks/tasks_app.h"
#include "apps/notes/notes_app.h"
#include "apps/calendar/calendar_app.h"
#include "apps/calculator/calculator_app.h"
#include "apps/files/files_app.h"
#include "apps/snake/snake_app.h"
#include "ui/screens/common_screens.h"
#include "ui/screens/settings_screen.h"

namespace apps {

static std::vector<AppInfo> s_apps;

void registerAll() {
  s_apps = {
    {"Tasks",      LV_SYMBOL_LIST,     tasks::open},
    {"Calendar",   LV_SYMBOL_DIRECTORY, calendar::open},
    {"Notes",      LV_SYMBOL_EDIT,     notes::open},
    {"Alarm",      LV_SYMBOL_BELL,     nullptr},
    {"Calculator", LV_SYMBOL_PLUS,     calculator::open},
    {"Snake",      LV_SYMBOL_PLAY,     snake::open},
    {"Files",      LV_SYMBOL_SD_CARD,  files::open},
    {"Settings",   LV_SYMBOL_SETTINGS, ui::openSettings},
  };
}

size_t count() { return s_apps.size(); }
const AppInfo& get(size_t i) { return s_apps[i]; }

void open(size_t i) {
  if (i >= s_apps.size()) return;
  const AppInfo& a = s_apps[i];
  Serial.printf("[app] buka %s\n", a.name);
  if (a.open) {
    a.open();
  } else {
    ui::showMessage(a.name, "Not available in prototype V1.1.\n\nPlanned for a later version.");
  }
}

}  // namespace apps
