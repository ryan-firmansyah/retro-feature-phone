// Jembatan LVGL <-> driver display (LovyanGFX).
#pragma once
#include <lvgl.h>

namespace lvgl_port {

// lv_init + display LVGL + buffer gambar. false bila alokasi buffer gagal.
bool begin();
lv_display_t* display();
// Panggil dari loop(); mengembalikan waktu (ms) sampai pemanggilan berikutnya.
uint32_t handle();

}  // namespace lvgl_port
