#include "common_screens.h"
#include <lvgl.h>
#include "core/app_manager.h"
#include "core/screen_manager.h"
#include "ui/components/widgets.h"
#include "ui/theme/theme.h"

namespace ui {

// ---------------------------------------------------------------- Main Menu
class MenuScreen : public Screen {
 public:
  const char* name() const override { return "MainMenu"; }

  void build(lv_obj_t* root) override {
    Layout l = makeLayout(root, "MAIN MENU", "UP/DOWN        SELECT");
    list_ = makeList(l.content);
    for (size_t i = 0; i < apps::count(); i++) {
      const apps::AppInfo& a = apps::get(i);
      addItem(list_, group(), a.icon, a.name, onClick, (void*)(uintptr_t)i);
    }
  }

  void onResume() override { focusIndex(list_, group(), lastIndex_); }

 private:
  static void onClick(lv_event_t* e) {
    size_t idx = (size_t)(uintptr_t)lv_event_get_user_data(e);
    auto* self = static_cast<MenuScreen*>(screens::top());
    if (self) self->lastIndex_ = (int)idx;
    apps::open(idx);
  }
  lv_obj_t* list_ = nullptr;
  int lastIndex_ = 0;
};

void openMainMenu() { screens::open<MenuScreen>(); }

// ---------------------------------------------------------------- Message
class MessageScreen : public Screen {
 public:
  MessageScreen(const char* title, const String& text) : title_(title), text_(text) {}
  const char* name() const override { return "Message"; }

  void build(lv_obj_t* root) override {
    Layout l = makeLayout(root, title_.c_str(), "SELECT = OK");
    box_ = l.content;
    lv_obj_set_style_pad_all(box_, 10, 0);
    lv_obj_set_scroll_dir(box_, LV_DIR_VER);
    lv_obj_t* label = lv_label_create(box_);
    lv_obj_set_width(label, LV_PCT(100));
    lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_color(label, lv_color_hex(theme::TEXT), 0);
    lv_label_set_text(label, text_.c_str());
  }

  bool onEvent(UiEvent e) override {
    switch (e) {
      case UiEvent::Up: lv_obj_scroll_by_bounded(box_, 0, 40, LV_ANIM_ON); return true;
      case UiEvent::Down: lv_obj_scroll_by_bounded(box_, 0, -40, LV_ANIM_ON); return true;
      case UiEvent::Select:
      case UiEvent::Right:
      case UiEvent::Left: screens::pop(); return true;
      default: return false;
    }
  }

 private:
  String title_, text_;
  lv_obj_t* box_ = nullptr;
};

void showMessage(const char* title, const String& text) { screens::open<MessageScreen>(title, text); }

// ---------------------------------------------------------------- Confirm
class ConfirmScreen : public Screen {
 public:
  ConfirmScreen(const char* title, const String& q, const char* yes, std::function<void()> onYes)
      : title_(title), question_(q), yes_(yes), onYes_(std::move(onYes)) {}
  const char* name() const override { return "Confirm"; }

  void build(lv_obj_t* root) override {
    Layout l = makeLayout(root, title_.c_str(), HINT_LIST);
    lv_obj_t* q = lv_label_create(l.content);
    lv_obj_set_width(q, 220);
    lv_label_set_long_mode(q, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_align(q, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(q, question_.c_str());
    lv_obj_align(q, LV_ALIGN_TOP_MID, 0, 12);

    lv_obj_t* list = makeList(l.content);
    lv_obj_set_size(list, LV_PCT(100), 90);
    lv_obj_align(list, LV_ALIGN_BOTTOM_MID, 0, 0);
    addItem(list, group(), LV_SYMBOL_CLOSE, "Cancel", onCancel, this);
    lv_obj_t* y = addItem(list, group(), LV_SYMBOL_TRASH, yes_.c_str(), onConfirm, this);
    lv_obj_set_style_text_color(y, lv_color_hex(theme::DANGER), 0);
    lv_obj_set_style_text_color(y, lv_color_hex(theme::BG), LV_STATE_FOCUSED);
  }

 private:
  static void onCancel(lv_event_t*) { screens::pop(); }
  static void onConfirm(lv_event_t* e) {
    auto* self = static_cast<ConfirmScreen*>(lv_event_get_user_data(e));
    std::function<void()> cb = self->onYes_;  // salin: halaman akan dihapus saat pop
    screens::pop();
    if (cb) cb();
  }
  String title_, question_, yes_;
  std::function<void()> onYes_;
};

void confirm(const char* title, const String& question, const char* yesLabel,
             std::function<void()> onYes) {
  screens::open<ConfirmScreen>(title, question, yesLabel, std::move(onYes));
}

// ---------------------------------------------------------------- Text edit
static const char* kDateMap[] = {
  "1", "2", "3", "-", LV_SYMBOL_BACKSPACE, "\n",
  "4", "5", "6", ":", LV_SYMBOL_LEFT, "\n",
  "7", "8", "9", " ", LV_SYMBOL_RIGHT, "\n",
  LV_SYMBOL_CLOSE, "0", LV_SYMBOL_OK, "",
};
static const lv_buttonmatrix_ctrl_t kDateCtrl[] = {
  (lv_buttonmatrix_ctrl_t)2, (lv_buttonmatrix_ctrl_t)2, (lv_buttonmatrix_ctrl_t)2, (lv_buttonmatrix_ctrl_t)2, (lv_buttonmatrix_ctrl_t)2,
  (lv_buttonmatrix_ctrl_t)2, (lv_buttonmatrix_ctrl_t)2, (lv_buttonmatrix_ctrl_t)2, (lv_buttonmatrix_ctrl_t)2, (lv_buttonmatrix_ctrl_t)2,
  (lv_buttonmatrix_ctrl_t)2, (lv_buttonmatrix_ctrl_t)2, (lv_buttonmatrix_ctrl_t)2, (lv_buttonmatrix_ctrl_t)2, (lv_buttonmatrix_ctrl_t)2,
  (lv_buttonmatrix_ctrl_t)3, (lv_buttonmatrix_ctrl_t)3, (lv_buttonmatrix_ctrl_t)4,
};

// Gaya tombol keyboard: tombol biasa gelap berbingkai tipis; tombol TERPILIH
// terang (aksen) berbingkai tebal agar posisi kursor pilihan jelas di layar kecil.
static lv_style_t s_keyNormal, s_keySelected;
static bool s_keyStylesReady = false;

static void initKeyStyles() {
  if (s_keyStylesReady) return;
  s_keyStylesReady = true;
  lv_style_init(&s_keyNormal);
  lv_style_set_bg_color(&s_keyNormal, lv_color_hex(theme::SURFACE));
  lv_style_set_bg_opa(&s_keyNormal, LV_OPA_COVER);
  lv_style_set_text_color(&s_keyNormal, lv_color_hex(theme::TEXT));
  lv_style_set_border_width(&s_keyNormal, 1);
  lv_style_set_border_color(&s_keyNormal, lv_color_hex(theme::MUTED));
  lv_style_set_radius(&s_keyNormal, 4);
  lv_style_set_shadow_width(&s_keyNormal, 0);

  lv_style_init(&s_keySelected);
  lv_style_set_bg_color(&s_keySelected, lv_color_hex(theme::ACCENT));
  lv_style_set_bg_opa(&s_keySelected, LV_OPA_COVER);
  lv_style_set_text_color(&s_keySelected, lv_color_hex(theme::BG));
  lv_style_set_border_width(&s_keySelected, 3);
  lv_style_set_border_color(&s_keySelected, lv_color_hex(0xFFFFFF));
  lv_style_set_radius(&s_keySelected, 4);
  lv_style_set_shadow_width(&s_keySelected, 0);
  lv_style_set_outline_width(&s_keySelected, 0);
}

void applyKeypadStyle(lv_obj_t* btnm) {
  initKeyStyles();
  lv_obj_add_style(btnm, &s_keyNormal, LV_PART_ITEMS);
  lv_obj_add_style(btnm, &s_keySelected, LV_PART_ITEMS | LV_STATE_FOCUS_KEY);
  lv_obj_add_style(btnm, &s_keySelected, LV_PART_ITEMS | LV_STATE_FOCUSED);
  lv_obj_add_style(btnm, &s_keySelected, LV_PART_ITEMS | LV_STATE_EDITED);
  lv_obj_add_style(btnm, &s_keySelected, LV_PART_ITEMS | LV_STATE_PRESSED);
}

// Nama ramah untuk tombol khusus (teks tombol bisa berupa simbol ikon).
static String keyLabel(const char* t) {
  if (!t || !*t) return "-";
  String s(t);
  if (s == LV_SYMBOL_BACKSPACE) return "Backspace";
  if (s == LV_SYMBOL_OK) return "OK (done)";
  if (s == LV_SYMBOL_CLOSE) return "Cancel";
  if (s == LV_SYMBOL_LEFT) return "Cursor left";
  if (s == LV_SYMBOL_RIGHT) return "Cursor right";
  if (s == LV_SYMBOL_NEW_LINE) return "Enter";
  if (s == LV_SYMBOL_KEYBOARD) return "Hide keyboard";
  if (s == " ") return "Space";
  return String("[ ") + s + " ]";
}

class TextEditScreen : public Screen {
 public:
  TextEditScreen(const char* title, const String& initial, size_t maxLen, TextKind kind,
                 std::function<void(const String&)> onDone)
      : title_(title), initial_(initial), maxLen_(maxLen), kind_(kind), onDone_(std::move(onDone)) {}
  ~TextEditScreen() override {
    if (timer_) lv_timer_delete(timer_);
  }
  const char* name() const override { return "TextEdit"; }
  InputMode inputMode() const override { return InputMode::Edit; }

  void build(lv_obj_t* root) override {
    initKeyStyles();
    Layout l = makeLayout(root, title_.c_str(), "Hold SELECT = cancel");
    footer_ = l.footer;
    const bool multi = kind_ == TextKind::MultiLine;
    const int taH = multi ? 62 : 34;

    ta_ = lv_textarea_create(l.content);
    lv_obj_set_size(ta_, 232, taH);
    lv_obj_align(ta_, LV_ALIGN_TOP_MID, 0, 3);
    lv_textarea_set_one_line(ta_, !multi);
    if (maxLen_) lv_textarea_set_max_length(ta_, maxLen_);
    lv_textarea_set_text(ta_, initial_.c_str());
    if (kind_ == TextKind::DateTime) lv_textarea_set_placeholder_text(ta_, "YYYY-MM-DD HH:MM");
    lv_obj_set_style_bg_color(ta_, lv_color_hex(theme::SURFACE), 0);
    lv_obj_set_style_text_color(ta_, lv_color_hex(theme::TEXT), 0);
    lv_obj_add_state(ta_, LV_STATE_FOCUSED);  // tampilkan kursor
    lv_obj_add_event_cb(ta_, onReady, LV_EVENT_READY, this);

    kb_ = lv_keyboard_create(l.content);
    lv_obj_update_layout(l.content);
    lv_obj_set_size(kb_, 240, lv_obj_get_height(l.content) - taH - 6);
    lv_obj_align(kb_, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_text_font(kb_, kind_ == TextKind::DateTime ? &lv_font_montserrat_20 : &lv_font_montserrat_14,
                               LV_PART_ITEMS);
    lv_obj_add_style(kb_, &s_keyNormal, LV_PART_ITEMS);
    // Ditambahkan setelah gaya tema, jadi menimpanya untuk tiap kondisi fokus.
    lv_obj_add_style(kb_, &s_keySelected, LV_PART_ITEMS | LV_STATE_FOCUS_KEY);
    lv_obj_add_style(kb_, &s_keySelected, LV_PART_ITEMS | LV_STATE_FOCUSED);
    lv_obj_add_style(kb_, &s_keySelected, LV_PART_ITEMS | LV_STATE_EDITED);
    lv_obj_add_style(kb_, &s_keySelected, LV_PART_ITEMS | LV_STATE_PRESSED);
    lv_obj_set_style_pad_all(kb_, 2, 0);
    lv_obj_set_style_pad_gap(kb_, 2, 0);
    lv_keyboard_set_textarea(kb_, ta_);
    if (kind_ == TextKind::DateTime) {
      lv_keyboard_set_map(kb_, LV_KEYBOARD_MODE_USER_1, kDateMap, kDateCtrl);
      lv_keyboard_set_mode(kb_, LV_KEYBOARD_MODE_USER_1);
    }
    lv_obj_add_event_cb(kb_, onCancel, LV_EVENT_CANCEL, this);
    lv_group_add_obj(group(), kb_);
    lv_group_focus_obj(kb_);
    // Saat build belum ada indev aktif, jadi LVGL tidak memilih tombol awal.
    lv_buttonmatrix_set_selected_button(kb_, 0);
    updateIndicator();
    timer_ = lv_timer_create(onTimer, 80, this);
  }

 private:
  // Footer menyebut tombol yang sedang dipilih (cadangan bila warna sulit dilihat).
  void updateIndicator() {
    if (!footer_ || !kb_) return;
    uint32_t id = lv_buttonmatrix_get_selected_button(kb_);
    if (id == LV_BUTTONMATRIX_BUTTON_NONE) return;
    String t = String("Key: ") + keyLabel(lv_buttonmatrix_get_button_text(kb_, id)) + "   |   Hold = cancel";
    if (t != shown_) {
      shown_ = t;
      lv_label_set_text(footer_, t.c_str());
    }
  }
  static void onTimer(lv_timer_t* tm) {
    static_cast<TextEditScreen*>(lv_timer_get_user_data(tm))->updateIndicator();
  }

  static void onReady(lv_event_t* e) {
    auto* self = static_cast<TextEditScreen*>(lv_event_get_user_data(e));
    if (self->done_) return;
    self->done_ = true;
    String text = lv_textarea_get_text(self->ta_);
    text.trim();
    std::function<void(const String&)> cb = self->onDone_;
    screens::pop();
    if (cb) cb(text);
  }
  static void onCancel(lv_event_t* e) {
    auto* self = static_cast<TextEditScreen*>(lv_event_get_user_data(e));
    if (self->done_) return;
    self->done_ = true;
    screens::pop();
  }

  String title_, initial_;
  size_t maxLen_;
  TextKind kind_;
  std::function<void(const String&)> onDone_;
  lv_obj_t* ta_ = nullptr;
  lv_obj_t* kb_ = nullptr;
  lv_obj_t* footer_ = nullptr;
  lv_timer_t* timer_ = nullptr;
  String shown_;
  bool done_ = false;
};

void editText(const char* title, const String& initial, size_t maxLen, TextKind kind,
              std::function<void(const String&)> onDone) {
  screens::open<TextEditScreen>(title, initial, maxLen, kind, std::move(onDone));
}

}  // namespace ui
