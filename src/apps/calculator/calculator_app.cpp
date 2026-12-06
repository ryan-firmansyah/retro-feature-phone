// Aplikasi Calculator V1.1: kalkulator 4 fungsi dengan keypad di layar.
// Kontrol: arah = pindah tombol, SELECT = tekan tombol, tahan CENTER = keluar.
#include "calculator_app.h"
#include <lvgl.h>
#include <string.h>
#include <string>
#include "apps/calculator/calc_engine.h"
#include "core/screen_manager.h"
#include "ui/components/widgets.h"
#include "ui/screens/common_screens.h"
#include "ui/theme/theme.h"

namespace calculator {

// Teks tombol -> kode tombol mesin. Ikon backspace dipetakan ke 'D'.
static const char* kMap[] = {
  "C",  LV_SYMBOL_BACKSPACE, "%", "/", "\n",
  "7",  "8", "9", "x", "\n",
  "4",  "5", "6", "-", "\n",
  "1",  "2", "3", "+", "\n",
  "+/-", "0", ".", "=", "",
};

static char keyCode(const char* t) {
  if (!t || !*t) return 0;
  if (!strcmp(t, LV_SYMBOL_BACKSPACE)) return 'D';
  if (!strcmp(t, "+/-")) return 'N';
  if (!strcmp(t, "x")) return '*';
  return t[0];   // C % / - + . = 0-9
}

class CalculatorScreen : public Screen {
 public:
  const char* name() const override { return "Calculator"; }
  InputMode inputMode() const override { return InputMode::Edit; }

  void build(lv_obj_t* root) override {
    ui::Layout l = ui::makeLayout(root, "CALCULATOR", "Hold SELECT = exit");
    lv_obj_t* box = l.content;

    expr_ = lv_label_create(box);
    lv_obj_set_width(expr_, 228);
    lv_obj_set_style_text_font(expr_, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(expr_, lv_color_hex(theme::MUTED), 0);
    lv_obj_set_style_text_align(expr_, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_pos(expr_, 4, 2);

    result_ = lv_label_create(box);
    lv_obj_set_width(result_, 228);
    lv_obj_set_style_text_font(result_, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(result_, lv_color_hex(theme::TEXT), 0);
    lv_obj_set_style_text_align(result_, LV_TEXT_ALIGN_RIGHT, 0);
    lv_label_set_long_mode(result_, LV_LABEL_LONG_CLIP);
    lv_obj_set_pos(result_, 4, 16);

    pad_ = lv_buttonmatrix_create(box);
    lv_buttonmatrix_set_map(pad_, kMap);
    // Tinggi area konten dihitung dari konstanta tema: lv_obj_get_height() belum valid
  // sebelum layout dihitung (keypad sempat tidak tergambar).
  const int contentH = 240 - theme::STATUS_H - theme::HEADER_H - theme::FOOTER_H;
  lv_obj_set_size(pad_, 236, contentH - 46);
    lv_obj_align(pad_, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_opa(pad_, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(pad_, 0, 0);
    lv_obj_set_style_pad_all(pad_, 2, 0);
    lv_obj_set_style_pad_gap(pad_, 3, 0);
    lv_obj_set_style_text_font(pad_, &lv_font_montserrat_16, LV_PART_ITEMS);
    ui::applyKeypadStyle(pad_);
    lv_obj_add_event_cb(pad_, onValue, LV_EVENT_VALUE_CHANGED, this);
    lv_group_add_obj(group(), pad_);
    lv_group_focus_obj(pad_);
    lv_buttonmatrix_set_selected_button(pad_, 4);   // mulai di "7"
    refresh();
  }

 private:
  static void onValue(lv_event_t* e) {
    auto* self = static_cast<CalculatorScreen*>(lv_event_get_user_data(e));
    uint32_t id = lv_buttonmatrix_get_selected_button(self->pad_);
    if (id == LV_BUTTONMATRIX_BUTTON_NONE) return;
    char k = keyCode(lv_buttonmatrix_get_button_text(self->pad_, id));
    if (!k) return;
    self->eng_.press(k);
    self->refresh();
  }

  void refresh() {
    lv_label_set_text(result_, eng_.display().c_str());
    lv_obj_set_style_text_color(result_, lv_color_hex(eng_.isError() ? theme::DANGER : theme::TEXT), 0);
    lv_label_set_text(expr_, eng_.expression().c_str());
  }

  calc::Engine eng_;
  lv_obj_t *expr_ = nullptr, *result_ = nullptr, *pad_ = nullptr;
};

void open() { screens::open<CalculatorScreen>(); }

}  // namespace calculator
