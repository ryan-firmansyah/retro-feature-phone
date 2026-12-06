// Driver display ST7789 240x240 berbasis LovyanGFX (DEVLOG D-02).
// Satu-satunya modul yang mengakses panel. Lapisan UI memakai fungsi di sini.
#pragma once
#include <stdint.h>

#define LGFX_USE_V1
#include <LovyanGFX.hpp>

class RetroLGFX : public lgfx::LGFX_Device {
 public:
  RetroLGFX();
 private:
  lgfx::Panel_ST7789 panel_;
  lgfx::Bus_SPI bus_;
  lgfx::Light_PWM light_;
};

namespace display {

// Inisialisasi panel + backlight. Mengembalikan false bila init gagal.
bool begin();
RetroLGFX& lcd();

// Kecerahan backlight 0..255 (0 = mati).
void setBrightness(uint8_t level);
uint8_t brightness();

}  // namespace display
