// Aplikasi Calendar V1.1: grid bulanan, daftar event per hari, tambah/ubah/hapus event.
// Kontrol grid: UP/DOWN = +/-7 hari, LEFT/RIGHT = +/-1 hari (bulan berganti otomatis),
// SELECT = buka hari, tahan CENTER = kembali.
#include "calendar_app.h"
#include <lvgl.h>
#include <time.h>
#include "apps/calendar/calendar_date.h"
#include "apps/calendar/calendar_store.h"
#include "core/screen_manager.h"
#include "core/storage_manager.h"
#include "core/time_service.h"
#include "ui/components/widgets.h"
#include "ui/screens/common_screens.h"
#include "ui/theme/theme.h"

namespace calendar {

using caldate::Date;

static constexpr size_t kTitleMax = 40;

static bool saveOrWarn() {
  storage::Result r = store().save();
  if (r != storage::Result::Ok) {
    ui::showMessage("SAVE FAILED", String(storage::resultText(r)) +
                                       "\n\nChanges stay in memory, but are lost when the card is re-inserted or the device restarts.");
    return false;
  }
  return true;
}

// Tanggal hari ini bila jam sudah diatur.
static bool todayDate(Date& out) {
  if (!timesvc::valid()) return false;
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  Date d{t.tm_year + 1900, t.tm_mon + 1, t.tm_mday};
  if (!caldate::valid(d.y, d.m, d.d)) return false;
  out = d;
  return true;
}

static String keyOf(const Date& d) { return String(caldate::key(d).c_str()); }

static String dayTitle(const Date& d) {
  char b[32];
  snprintf(b, sizeof(b), "%s %d %s %d", caldate::weekdayShort(caldate::weekday(d.y, d.m, d.d)), d.d,
           caldate::monthShort(d.m), d.y);
  return b;
}

static String whenText(const Event& e) {
  return e.time.isEmpty() ? e.date + " (all day)" : e.date + " " + e.time;
}

// ---------------------------------------------------------------- Event
class EventScreen : public Screen {
 public:
  explicit EventScreen(uint32_t id) : id_(id) {}
  const char* name() const override { return "Event"; }
  void build(lv_obj_t* root) override { layout_ = ui::makeLayout(root, "EVENT", ui::HINT_LIST); }

  void onResume() override {
    Event* e = store().find(id_);
    if (!e) { screens::pop(); return; }   // sudah dihapus
    int keep = list_ ? ui::focusedIndex(list_, group()) : 0;
    if (list_) lv_obj_delete(list_);
    list_ = ui::makeList(layout_.content);
    ui::addItem(list_, group(), LV_SYMBOL_EDIT, ("Title: " + e->title).c_str(), onTitle, this);
    ui::addItem(list_, group(), LV_SYMBOL_BELL, ("When: " + whenText(*e)).c_str(), onWhen, this);
    if (!e->time.isEmpty()) ui::addItem(list_, group(), LV_SYMBOL_CLOSE, "Make all-day", onAllDay, this);
    ui::addItem(list_, group(), LV_SYMBOL_TRASH, "Delete event", onDelete, this);
    ui::focusIndex(list_, group(), keep < 0 ? 0 : keep);
  }

 private:
  static uint32_t idOf(lv_event_t* e) { return static_cast<EventScreen*>(lv_event_get_user_data(e))->id_; }

  static void onTitle(lv_event_t* ev) {
    uint32_t id = idOf(ev);
    Event* e = store().find(id);
    if (!e) return;
    ui::editText("EVENT TITLE", e->title, kTitleMax, ui::TextKind::SingleLine, [id](const String& v) {
      Event* e = store().find(id);
      if (!e || v.isEmpty()) return;
      e->title = v;
      saveOrWarn();
    });
  }
  static void onWhen(lv_event_t* ev) {
    uint32_t id = idOf(ev);
    Event* e = store().find(id);
    if (!e) return;
    String initial = e->date + " " + (e->time.isEmpty() ? String("09:00") : e->time);
    ui::editText("DATE & TIME", initial, 16, ui::TextKind::DateTime, [id](const String& v) {
      Event* e = store().find(id);
      if (!e) return;
      int y, mo, d, h, mi;
      if (!timesvc::parseStamp(v, y, mo, d, h, mi) || !caldate::valid(y, mo, d)) {
        ui::showMessage("INVALID", "Use YYYY-MM-DD HH:MM\n(year 2000-2099).");
        return;
      }
      char b[8];
      snprintf(b, sizeof(b), "%02d:%02d", h, mi);
      e->date = keyOf(Date{y, mo, d});
      e->time = b;
      saveOrWarn();
    });
  }
  static void onAllDay(lv_event_t* ev) {
    Event* e = store().find(idOf(ev));
    if (!e) return;
    e->time = "";
    saveOrWarn();
    screens::pop();   // kembali; daftar dibangun ulang saat halaman dibuka lagi
    screens::open<EventScreen>(e->id);
  }
  static void onDelete(lv_event_t* ev) {
    uint32_t id = idOf(ev);
    Event* e = store().find(id);
    if (!e) return;
    ui::confirm("DELETE EVENT", "Delete \"" + e->title + "\"?", "Delete", [id]() {
      store().remove(id);
      saveOrWarn();
    });
  }

  uint32_t id_;
  ui::Layout layout_{};
  lv_obj_t* list_ = nullptr;
};

// ---------------------------------------------------------------- Day
class DayScreen : public Screen {
 public:
  explicit DayScreen(Date d) : date_(d) {}
  const char* name() const override { return "Day"; }
  void build(lv_obj_t* root) override {
    layout_ = ui::makeLayout(root, dayTitle(date_).c_str(), ui::HINT_LIST);
  }

  void onResume() override {
    int keep = list_ ? ui::focusedIndex(list_, group()) : 0;
    if (list_) lv_obj_delete(list_);
    list_ = ui::makeList(layout_.content);

    if (!store().writable()) {
      lv_obj_t* warn = lv_list_add_text(list_, "");
      lv_label_set_long_mode(warn, LV_LABEL_LONG_WRAP);
      lv_obj_set_style_bg_color(warn, lv_color_hex(theme::BG), 0);
      lv_obj_set_style_text_color(warn, lv_color_hex(theme::DANGER), 0);
      String msg = storage::resultText(store().lastLoadResult());
      msg += store().lastLoadResult() == storage::Result::ParseError
                 ? ".\nevents.json was not changed. Fix or delete it on a PC."
                 : ".\nInsert the card, then open Calendar again.";
      lv_label_set_text(warn, msg.c_str());
    }

    ui::addItem(list_, group(), LV_SYMBOL_PLUS, "New event", onNew, this);
    String key = keyOf(date_);
    auto& all = store().all();
    std::vector<size_t> v = store().onDate(key);
    if (v.empty()) {
      lv_obj_t* empty = lv_list_add_text(list_, "No events");
      lv_obj_set_style_bg_color(empty, lv_color_hex(theme::BG), 0);
      lv_obj_set_style_text_color(empty, lv_color_hex(theme::MUTED), 0);
    }
    for (size_t i : v) {
      const Event& e = all[i];
      String label = e.time.isEmpty() ? e.title : e.time + "  " + e.title;
      ui::addItem(list_, group(), LV_SYMBOL_BELL, label.c_str(), onOpen, (void*)(uintptr_t)e.id);
    }
    ui::focusIndex(list_, group(), keep < 0 ? 0 : keep);
  }

 private:
  static void onNew(lv_event_t* ev) {
    auto* self = static_cast<DayScreen*>(lv_event_get_user_data(ev));
    if (!store().writable()) {
      ui::showMessage("CALENDAR", "Cannot add events:\n" + String(storage::resultText(store().lastLoadResult())));
      return;
    }
    String key = keyOf(self->date_);
    ui::editText("NEW EVENT TITLE", "", kTitleMax, ui::TextKind::SingleLine, [key](const String& v) {
      if (v.isEmpty()) return;
      Event& e = store().add(key, v);
      uint32_t id = e.id;
      if (!saveOrWarn()) return;
      screens::open<EventScreen>(id);   // atur jam bila perlu
    });
  }
  static void onOpen(lv_event_t* ev) {
    screens::open<EventScreen>((uint32_t)(uintptr_t)lv_event_get_user_data(ev));
  }

  Date date_;
  ui::Layout layout_{};
  lv_obj_t* list_ = nullptr;
};

// ---------------------------------------------------------------- Month grid
class CalendarScreen : public Screen {
 public:
  const char* name() const override { return "Calendar"; }

  void build(lv_obj_t* root) override {
    layout_ = ui::makeLayout(root, "CALENDAR", "");
    if (!todayDate(cur_)) cur_ = caldate::fromBuildDate(__DATE__);

    lv_obj_t* box = layout_.content;
    static const char* kHead[] = {"Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"};
    for (int c = 0; c < 7; c++) {
      lv_obj_t* h = lv_label_create(box);
      lv_obj_set_style_text_font(h, &lv_font_montserrat_12, 0);
      lv_obj_set_style_text_color(h, lv_color_hex(c >= 5 ? theme::DANGER : theme::MUTED), 0);
      lv_obj_set_width(h, kCellW);
      lv_obj_set_style_text_align(h, LV_TEXT_ALIGN_CENTER, 0);
      lv_label_set_text(h, kHead[c]);
      lv_obj_set_pos(h, kX0 + c * (kCellW + 1), 0);
    }
    for (int i = 0; i < 42; i++) {
      int r = i / 7, c = i % 7;
      lv_obj_t* cell = lv_obj_create(box);
      lv_obj_remove_style_all(cell);
      lv_obj_set_size(cell, kCellW, kCellH);
      lv_obj_set_pos(cell, kX0 + c * (kCellW + 1), 16 + r * (kCellH + 2));
      lv_obj_set_style_radius(cell, 5, 0);
      lv_obj_remove_flag(cell, LV_OBJ_FLAG_SCROLLABLE);
      cell_[i] = cell;

      num_[i] = lv_label_create(cell);
      lv_obj_set_style_text_font(num_[i], &lv_font_montserrat_14, 0);
      lv_obj_align(num_[i], LV_ALIGN_CENTER, 0, -1);

      dot_[i] = lv_obj_create(cell);
      lv_obj_remove_style_all(dot_[i]);
      lv_obj_set_size(dot_[i], 5, 5);
      lv_obj_set_style_radius(dot_[i], LV_RADIUS_CIRCLE, 0);
      lv_obj_set_style_bg_opa(dot_[i], LV_OPA_COVER, 0);
      lv_obj_align(dot_[i], LV_ALIGN_BOTTOM_MID, 0, -1);
    }
    refresh();
  }

  void onResume() override { refresh(); }   // event mungkin berubah

  bool onEvent(UiEvent e) override {
    switch (e) {
      case UiEvent::Up:     move(-7); return true;
      case UiEvent::Down:   move(7); return true;
      case UiEvent::Left:   move(-1); return true;
      case UiEvent::Right:  move(1); return true;
      case UiEvent::Select: screens::open<DayScreen>(cur_); return true;
      default: return false;
    }
  }

 private:
  static constexpr int kCellW = 31, kCellH = 24, kX0 = 6;

  void move(int days) {
    cur_ = caldate::addDays(cur_, days);
    refresh();
  }

  void refresh() {
    char title[32];
    snprintf(title, sizeof(title), "%s %d", caldate::monthName(cur_.m), cur_.y);
    lv_label_set_text(layout_.title, title);

    Date today;
    bool haveToday = todayDate(today);
    int first = caldate::weekday(cur_.y, cur_.m, 1);
    int dim = caldate::daysInMonth(cur_.y, cur_.m);
    for (int i = 0; i < 42; i++) {
      int day = i - first + 1;
      lv_obj_t* cell = cell_[i];
      if (day < 1 || day > dim) {
        lv_obj_set_style_bg_opa(cell, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(cell, 0, 0);
        lv_label_set_text(num_[i], "");
        lv_obj_add_flag(dot_[i], LV_OBJ_FLAG_HIDDEN);
        continue;
      }
      bool sel = day == cur_.d;
      bool isToday = haveToday && today == Date{cur_.y, cur_.m, day};
      bool weekend = (i % 7) >= 5;
      bool hasEv = store().countOn(keyOf(Date{cur_.y, cur_.m, day})) > 0;

      char n[4];
      snprintf(n, sizeof(n), "%d", day);
      lv_label_set_text(num_[i], n);

      lv_obj_set_style_bg_color(cell, lv_color_hex(theme::ACCENT), 0);
      lv_obj_set_style_bg_opa(cell, sel ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
      lv_obj_set_style_border_color(cell, lv_color_hex(theme::ACCENT), 0);
      lv_obj_set_style_border_width(cell, (isToday && !sel) ? 2 : 0, 0);
      lv_obj_set_style_text_color(num_[i],
                                  lv_color_hex(sel ? theme::BG : (weekend ? theme::DANGER : theme::TEXT)), 0);
      lv_obj_set_style_bg_color(dot_[i], lv_color_hex(sel ? theme::BG : theme::WARNING), 0);
      if (hasEv) lv_obj_remove_flag(dot_[i], LV_OBJ_FLAG_HIDDEN);
      else lv_obj_add_flag(dot_[i], LV_OBJ_FLAG_HIDDEN);
    }

    size_t n = store().countOn(keyOf(cur_));
    char foot[64];
    snprintf(foot, sizeof(foot), "%s  -  %u event%s%s", dayTitle(cur_).c_str(), (unsigned)n, n == 1 ? "" : "s",
             timesvc::valid() ? "" : "  (clock not set)");
    lv_label_set_text(layout_.footer, foot);
  }

  ui::Layout layout_{};
  Date cur_;
  lv_obj_t* cell_[42] = {};
  lv_obj_t* num_[42] = {};
  lv_obj_t* dot_[42] = {};
};

void open() {
  if (!store().loaded() ||
      (store().lastLoadResult() == storage::Result::NotMounted && storage::available())) {
    store().load();
  }
  screens::open<CalendarScreen>();
}

}  // namespace calendar
