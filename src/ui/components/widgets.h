// Komponen UI yang dipakai ulang oleh semua halaman.
#pragma once
#include <lvgl.h>

namespace ui {

// Kerangka halaman standar: header (judul) + area konten + footer (petunjuk).
// Area konten berada di bawah status bar global. Mengembalikan area konten.
struct Layout {
  lv_obj_t* header;
  lv_obj_t* title;
  lv_obj_t* content;
  lv_obj_t* footer;
};
Layout makeLayout(lv_obj_t* root, const char* title, const char* hint);

// List vertikal yang mengisi `parent`.
lv_obj_t* makeList(lv_obj_t* parent);
// Menambah item list + mendaftarkannya ke group. `cb` dipanggil saat dipilih.
lv_obj_t* addItem(lv_obj_t* list, lv_group_t* group, const char* icon, const char* text,
                  lv_event_cb_t cb, void* userData);
// Mengganti teks item list.
void setItemText(lv_obj_t* item, const char* text);
// Memfokuskan item ke-`index` (dibatasi ke jumlah item).
void focusIndex(lv_obj_t* list, lv_group_t* group, int index);
// Indeks item yang sedang fokus di dalam `list`, -1 bila tidak ada.
int focusedIndex(lv_obj_t* list, lv_group_t* group);

// Status bar global di lv_layer_top (jam, Wi-Fi, SD).
void statusBarCreate();
void statusBarUpdate();

}  // namespace ui
