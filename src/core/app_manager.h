// App Manager: daftar aplikasi pada Main Menu dan cara membukanya.
#pragma once
#include <stddef.h>

namespace apps {

struct AppInfo {
  const char* name;
  const char* icon;          // simbol LVGL
  void (*open)();            // nullptr = belum tersedia di V1.1
};

// Didaftarkan sekali saat boot (urutan = urutan Main Menu, Bab 8.3).
void registerAll();
size_t count();
const AppInfo& get(size_t index);
// Membuka aplikasi; aplikasi yang belum tersedia menampilkan pesan.
void open(size_t index);

}  // namespace apps
