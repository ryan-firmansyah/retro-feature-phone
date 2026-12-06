// Tema "Retro Modern" (Bab 8.1).
#pragma once
#include <lvgl.h>

namespace theme {

// Palet dari dokumen
constexpr uint32_t BG      = 0x101820;
constexpr uint32_t SURFACE = 0x1D2A35;
constexpr uint32_t ACCENT  = 0x45D6C5;
constexpr uint32_t TEXT    = 0xF2F0E6;
constexpr uint32_t WARNING = 0xE6B84A;
constexpr uint32_t DANGER  = 0xE05A5A;
constexpr uint32_t SUCCESS = 0x62C58A;
constexpr uint32_t MUTED   = 0x8A97A3;   // tambahan: teks sekunder

// Tata letak 240x240
constexpr int STATUS_H = 20;   // status bar global (lv_layer_top)
constexpr int HEADER_H = 26;
constexpr int FOOTER_H = 18;

void init(lv_display_t* disp);
void applyScreen(lv_obj_t* scr);

// Gaya item list (normal + fokus)
lv_style_t* listItem();
lv_style_t* listItemFocused();

}  // namespace theme
