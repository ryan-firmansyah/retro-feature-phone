#include "lvgl_port.h"
#include <Arduino.h>
#include <esp_heap_caps.h>
#include "config.h"
#include "hardware/display.h"

namespace lvgl_port {

// Buffer parsial 240 x 40 baris, dua buah, di SRAM internal yang DMA-capable.
static constexpr uint32_t kBufLines = 40;
static lv_display_t* s_disp = nullptr;

static uint32_t tickCb() { return (uint32_t)millis(); }

static void flushCb(lv_display_t* disp, const lv_area_t* area, uint8_t* px) {
  RetroLGFX& lcd = display::lcd();
  int32_t w = lv_area_get_width(area);
  int32_t h = lv_area_get_height(area);
  lcd.startWrite();
  lcd.pushImage(area->x1, area->y1, w, h, (const lgfx::rgb565_t*)px);
  lcd.endWrite();
  lv_display_flush_ready(disp);
}

static void logCb(lv_log_level_t, const char* buf) { Serial.print(buf); }

bool begin() {
  lv_init();
  lv_tick_set_cb(tickCb);
  lv_log_register_print_cb(logCb);

  s_disp = lv_display_create(TFT_WIDTH, TFT_HEIGHT);
  lv_display_set_color_format(s_disp, LV_COLOR_FORMAT_RGB565);
  lv_display_set_flush_cb(s_disp, flushCb);

  const size_t bytes = TFT_WIDTH * kBufLines * sizeof(uint16_t);
  void* b1 = heap_caps_malloc(bytes, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  void* b2 = heap_caps_malloc(bytes, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  if (!b1 || !b2) {
    Serial.println(F("[lvgl] alokasi buffer gambar GAGAL"));
    return false;
  }
  lv_display_set_buffers(s_disp, b1, b2, bytes, LV_DISPLAY_RENDER_MODE_PARTIAL);
  Serial.printf("[lvgl] v%d.%d.%d siap, buffer 2 x %u B\n", LVGL_VERSION_MAJOR, LVGL_VERSION_MINOR,
                LVGL_VERSION_PATCH, (unsigned)bytes);
  return true;
}

lv_display_t* display() { return s_disp; }

uint32_t handle() { return lv_timer_handler(); }

}  // namespace lvgl_port
