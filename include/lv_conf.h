// Konfigurasi LVGL 9.5 untuk Retro Feature Phone.
// Hanya opsi yang berbeda dari default; sisanya diisi lv_conf_internal.h.
#ifndef LV_CONF_H
#define LV_CONF_H

#define LV_COLOR_DEPTH 16

// Memori: malloc C standar (objek besar dapat ditempatkan di PSRAM oleh heap
// ESP-IDF). Buffer gambar dialokasikan terpisah di SRAM internal (DEVLOG D-03).
#define LV_USE_STDLIB_MALLOC   LV_STDLIB_CLIB
#define LV_USE_STDLIB_STRING   LV_STDLIB_CLIB
#define LV_USE_STDLIB_SPRINTF  LV_STDLIB_CLIB

#define LV_USE_OS              LV_OS_NONE   // LVGL hanya dipanggil dari loop()
#define LV_DEF_REFR_PERIOD     30
#define LV_DPI_DEF             200

// Log LVGL diteruskan ke Serial lewat callback di ui/lvgl_port.
#define LV_USE_LOG             1
#define LV_LOG_LEVEL           LV_LOG_LEVEL_WARN
#define LV_LOG_PRINTF          0

#define LV_USE_ASSERT_NULL          1
#define LV_USE_ASSERT_MALLOC        1

// Font
#define LV_FONT_MONTSERRAT_12  1
#define LV_FONT_MONTSERRAT_14  1
#define LV_FONT_MONTSERRAT_16  1
#define LV_FONT_MONTSERRAT_20  1
#define LV_FONT_MONTSERRAT_48  1
#define LV_FONT_DEFAULT        &lv_font_montserrat_14

// Tema
#define LV_USE_THEME_DEFAULT   1
#define LV_THEME_DEFAULT_DARK  1
#define LV_THEME_DEFAULT_GROW  0
#define LV_THEME_DEFAULT_TRANSITION_TIME 0

// Tidak dipakai
#define LV_BUILD_EXAMPLES      0
#define LV_BUILD_DEMOS         0
#define LV_USE_DEMO_WIDGETS    0

#endif  // LV_CONF_H
