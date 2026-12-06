#include "theme.h"

namespace theme {

static lv_style_t s_screen;
static lv_style_t s_item;
static lv_style_t s_itemFocused;

void init(lv_display_t* disp) {
  lv_theme_t* th = lv_theme_default_init(disp, lv_color_hex(ACCENT), lv_color_hex(WARNING),
                                         true, &lv_font_montserrat_14);
  lv_display_set_theme(disp, th);

  lv_style_init(&s_screen);
  lv_style_set_bg_color(&s_screen, lv_color_hex(BG));
  lv_style_set_bg_opa(&s_screen, LV_OPA_COVER);
  lv_style_set_text_color(&s_screen, lv_color_hex(TEXT));

  lv_style_init(&s_item);
  lv_style_set_bg_color(&s_item, lv_color_hex(BG));
  lv_style_set_bg_opa(&s_item, LV_OPA_COVER);
  lv_style_set_text_color(&s_item, lv_color_hex(TEXT));
  lv_style_set_border_width(&s_item, 0);
  lv_style_set_radius(&s_item, 6);
  lv_style_set_pad_ver(&s_item, 7);
  lv_style_set_pad_hor(&s_item, 8);

  lv_style_init(&s_itemFocused);
  lv_style_set_bg_color(&s_itemFocused, lv_color_hex(ACCENT));
  lv_style_set_text_color(&s_itemFocused, lv_color_hex(BG));
  lv_style_set_outline_width(&s_itemFocused, 0);
}

void applyScreen(lv_obj_t* scr) {
  lv_obj_add_style(scr, &s_screen, 0);
  lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
}

lv_style_t* listItem() { return &s_item; }
lv_style_t* listItemFocused() { return &s_itemFocused; }

}  // namespace theme
