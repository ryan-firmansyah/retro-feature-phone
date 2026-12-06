#include "widgets.h"
#include "ui/theme/theme.h"
#include "core/storage_manager.h"
#include "core/time_service.h"

namespace ui {

Layout makeLayout(lv_obj_t* root, const char* title, const char* hint) {
  Layout l{};
  const int top = theme::STATUS_H;

  l.header = lv_obj_create(root);
  lv_obj_remove_style_all(l.header);
  lv_obj_set_size(l.header, LV_PCT(100), theme::HEADER_H);
  lv_obj_set_pos(l.header, 0, top);
  lv_obj_set_style_bg_color(l.header, lv_color_hex(theme::SURFACE), 0);
  lv_obj_set_style_bg_opa(l.header, LV_OPA_COVER, 0);
  lv_obj_remove_flag(l.header, LV_OBJ_FLAG_SCROLLABLE);

  l.title = lv_label_create(l.header);
  lv_obj_set_style_text_font(l.title, &lv_font_montserrat_16, 0);
  lv_obj_set_style_text_color(l.title, lv_color_hex(theme::ACCENT), 0);
  lv_label_set_long_mode(l.title, LV_LABEL_LONG_DOT);
  lv_obj_set_width(l.title, 228);
  lv_obj_set_style_text_align(l.title, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_text(l.title, title);
  lv_obj_center(l.title);

  const int footerH = hint ? theme::FOOTER_H : 0;
  l.content = lv_obj_create(root);
  lv_obj_remove_style_all(l.content);
  lv_obj_set_pos(l.content, 0, top + theme::HEADER_H);
  lv_obj_set_size(l.content, LV_PCT(100), 240 - top - theme::HEADER_H - footerH);

  if (hint) {
    l.footer = lv_label_create(root);
    lv_obj_set_style_text_font(l.footer, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(l.footer, lv_color_hex(theme::MUTED), 0);
    lv_obj_set_width(l.footer, LV_PCT(100));
    lv_obj_set_style_text_align(l.footer, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(l.footer, hint);
    lv_obj_align(l.footer, LV_ALIGN_BOTTOM_MID, 0, -2);
  }
  return l;
}

lv_obj_t* makeList(lv_obj_t* parent) {
  lv_obj_t* list = lv_list_create(parent);
  lv_obj_set_size(list, LV_PCT(100), LV_PCT(100));
  lv_obj_set_style_bg_color(list, lv_color_hex(theme::BG), 0);
  lv_obj_set_style_border_width(list, 0, 0);
  lv_obj_set_style_radius(list, 0, 0);
  lv_obj_set_style_pad_all(list, 4, 0);
  lv_obj_set_style_pad_row(list, 2, 0);
  lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_ACTIVE);
  return list;
}

lv_obj_t* addItem(lv_obj_t* list, lv_group_t* group, const char* icon, const char* text,
                  lv_event_cb_t cb, void* userData) {
  lv_obj_t* btn = lv_list_add_button(list, icon, text);
  lv_obj_add_style(btn, theme::listItem(), 0);
  lv_obj_add_style(btn, theme::listItemFocused(), LV_STATE_FOCUSED);
  lv_obj_add_style(btn, theme::listItemFocused(), LV_STATE_FOCUS_KEY);
  if (cb) lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, userData);
  if (group) lv_group_add_obj(group, btn);
  return btn;
}

void setItemText(lv_obj_t* item, const char* text) {
  // Label teks adalah anak terakhir pada tombol list (ikon, lalu label).
  uint32_t n = lv_obj_get_child_count(item);
  for (int32_t i = (int32_t)n - 1; i >= 0; i--) {
    lv_obj_t* c = lv_obj_get_child(item, i);
    if (lv_obj_check_type(c, &lv_label_class)) {
      lv_label_set_text(c, text);
      return;
    }
  }
}

void focusIndex(lv_obj_t* list, lv_group_t* group, int index) {
  // Hanya anak yang terdaftar di group yang bisa difokus.
  int count = 0;
  lv_obj_t* last = nullptr;
  uint32_t n = lv_obj_get_child_count(list);
  for (uint32_t i = 0; i < n; i++) {
    lv_obj_t* c = lv_obj_get_child(list, i);
    if (lv_obj_get_group(c) != group) continue;
    last = c;
    if (count == index) { lv_group_focus_obj(c); return; }
    count++;
  }
  if (last) lv_group_focus_obj(last);
}

int focusedIndex(lv_obj_t* list, lv_group_t* group) {
  lv_obj_t* f = lv_group_get_focused(group);
  int count = 0;
  uint32_t n = lv_obj_get_child_count(list);
  for (uint32_t i = 0; i < n; i++) {
    lv_obj_t* c = lv_obj_get_child(list, i);
    if (lv_obj_get_group(c) != group) continue;
    if (c == f) return count;
    count++;
  }
  return -1;
}

// ---------------------------------------------------------------------------
static lv_obj_t* s_bar = nullptr;
static lv_obj_t* s_time = nullptr;
static lv_obj_t* s_wifi = nullptr;
static lv_obj_t* s_sd = nullptr;

void statusBarCreate() {
  s_bar = lv_obj_create(lv_layer_top());
  lv_obj_remove_style_all(s_bar);
  lv_obj_set_size(s_bar, 240, theme::STATUS_H);
  lv_obj_set_style_bg_color(s_bar, lv_color_hex(theme::BG), 0);
  lv_obj_set_style_bg_opa(s_bar, LV_OPA_COVER, 0);
  lv_obj_set_style_pad_hor(s_bar, 6, 0);
  lv_obj_remove_flag(s_bar, LV_OBJ_FLAG_SCROLLABLE);

  s_time = lv_label_create(s_bar);
  lv_obj_set_style_text_font(s_time, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(s_time, lv_color_hex(theme::TEXT), 0);
  lv_obj_align(s_time, LV_ALIGN_LEFT_MID, 0, 0);

  s_sd = lv_label_create(s_bar);
  lv_obj_set_style_text_font(s_sd, &lv_font_montserrat_12, 0);
  lv_label_set_text(s_sd, LV_SYMBOL_SD_CARD);
  lv_obj_align(s_sd, LV_ALIGN_RIGHT_MID, 0, 0);

  s_wifi = lv_label_create(s_bar);
  lv_obj_set_style_text_font(s_wifi, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(s_wifi, lv_color_hex(theme::TEXT), 0);
  lv_label_set_text(s_wifi, LV_SYMBOL_WIFI);
  lv_obj_align(s_wifi, LV_ALIGN_RIGHT_MID, -18, 0);
  statusBarUpdate();
}

void statusBarUpdate() {
  if (!s_bar) return;
  lv_label_set_text(s_time, timesvc::hhmm().c_str());
  lv_obj_set_style_text_color(s_sd, lv_color_hex(storage::available() ? theme::ACCENT : theme::DANGER), 0);
  if (timesvc::wifiConnected()) lv_obj_remove_flag(s_wifi, LV_OBJ_FLAG_HIDDEN);
  else lv_obj_add_flag(s_wifi, LV_OBJ_FLAG_HIDDEN);
}

}  // namespace ui
