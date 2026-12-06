#include "home_screen.h"
#include <lvgl.h>
#include "apps/tasks/tasks_store.h"
#include "core/storage_manager.h"
#include "core/time_service.h"
#include "ui/components/widgets.h"
#include "ui/screens/common_screens.h"
#include "ui/screens/settings_screen.h"
#include "ui/theme/theme.h"

namespace home {

class HomeScreen : public Screen {
 public:
  const char* name() const override { return "Home"; }

  void build(lv_obj_t* root) override {
    clock_ = lv_label_create(root);
    lv_obj_set_style_text_font(clock_, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(clock_, lv_color_hex(theme::TEXT), 0);
    lv_obj_align(clock_, LV_ALIGN_TOP_MID, 0, 34);

    date_ = lv_label_create(root);
    lv_obj_set_style_text_font(date_, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(date_, lv_color_hex(theme::ACCENT), 0);
    lv_obj_align(date_, LV_ALIGN_TOP_MID, 0, 92);

    lv_obj_t* line = lv_obj_create(root);
    lv_obj_remove_style_all(line);
    lv_obj_set_size(line, 216, 1);
    lv_obj_set_style_bg_color(line, lv_color_hex(theme::SURFACE), 0);
    lv_obj_set_style_bg_opa(line, LV_OPA_COVER, 0);
    lv_obj_align(line, LV_ALIGN_TOP_MID, 0, 124);

    summary_ = lv_label_create(root);
    lv_obj_set_width(summary_, 216);
    lv_obj_set_style_text_color(summary_, lv_color_hex(theme::TEXT), 0);
    lv_obj_align(summary_, LV_ALIGN_TOP_LEFT, 12, 134);

    next_ = lv_label_create(root);
    lv_obj_set_width(next_, 216);
    lv_label_set_long_mode(next_, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_color(next_, lv_color_hex(theme::MUTED), 0);
    lv_obj_align(next_, LV_ALIGN_TOP_LEFT, 12, 156);

    lv_obj_t* menu = makeSoftKey(root, "MENU");
    lv_obj_align(menu, LV_ALIGN_BOTTOM_LEFT, 8, -8);
    lv_obj_t* info = makeSoftKey(root, "INFO");
    lv_obj_align(info, LV_ALIGN_BOTTOM_RIGHT, -8, -8);
  }

  void onResume() override {
    refreshClock();
    tasks::Store& ts = tasks::store();
    char buf[64];
    if (!storage::available()) {
      lv_label_set_text(summary_, "Tasks: SD card missing");
      lv_obj_set_style_text_color(summary_, lv_color_hex(theme::DANGER), 0);
      lv_label_set_text(next_, "");
      return;
    }
    lv_obj_set_style_text_color(summary_, lv_color_hex(theme::TEXT), 0);
    if (!ts.writable()) {
      snprintf(buf, sizeof(buf), "Tasks: %s", storage::resultText(ts.lastLoadResult()));
      lv_label_set_text(summary_, buf);
      lv_label_set_text(next_, "");
      return;
    }
    snprintf(buf, sizeof(buf), "Tasks: %02u Pending", (unsigned)ts.pendingCount());
    lv_label_set_text(summary_, buf);
    const tasks::Task* n = ts.nextPending();
    String next = "Next: " + (n ? n->title : String("-"));
    lv_label_set_text(next_, next.c_str());
  }

  void onTick() override { refreshClock(); }

  bool onEvent(UiEvent e) override {
    switch (e) {
      case UiEvent::Select:
      case UiEvent::Left: ui::openMainMenu(); return true;
      case UiEvent::Right: ui::openDeviceInfo(); return true;
      default: return true;   // UP/DOWN/BACK tidak dipakai di Home
    }
  }

 private:
  static lv_obj_t* makeSoftKey(lv_obj_t* parent, const char* text) {
    lv_obj_t* l = lv_label_create(parent);
    lv_label_set_text_fmt(l, "[%s]", text);
    lv_obj_set_style_text_color(l, lv_color_hex(theme::ACCENT), 0);
    return l;
  }
  void refreshClock() {
    lv_label_set_text(clock_, timesvc::hhmm().c_str());
    lv_label_set_text(date_, timesvc::dateLine().c_str());
    ui::statusBarUpdate();
  }
  lv_obj_t *clock_ = nullptr, *date_ = nullptr, *summary_ = nullptr, *next_ = nullptr;
};

std::unique_ptr<Screen> create() { return std::unique_ptr<Screen>(new HomeScreen()); }

}  // namespace home
