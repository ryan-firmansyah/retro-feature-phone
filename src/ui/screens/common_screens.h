// Halaman umum yang dipakai ulang: pesan, konfirmasi, input teks, Main Menu.
#pragma once
#include <Arduino.h>
#include <functional>
#include <lvgl.h>

namespace ui {

// Petunjuk tombol standar (CENTER = ●)
constexpr const char* HINT_LIST = "UP/DOWN   SELECT   LEFT=BACK";

void openMainMenu();

// Terapkan gaya tombol keyboard (tombol terpilih terang + bingkai) ke sebuah buttonmatrix.
void applyKeypadStyle(lv_obj_t* buttonmatrix);

// Pesan sederhana; SELECT/BACK menutup.
void showMessage(const char* title, const String& text);

// Konfirmasi ya/tidak. `onYes` dipanggil setelah halaman konfirmasi ditutup.
void confirm(const char* title, const String& question, const char* yesLabel,
             std::function<void()> onYes);

enum class TextKind : uint8_t {
  SingleLine,
  MultiLine,
  DateTime,    // keyboard angka dengan '-', ':' dan spasi (YYYY-MM-DD HH:MM)
};

// Input teks dengan keyboard layar. `onDone` dipanggil dengan teks hasil
// setelah halaman input ditutup (tidak dipanggil bila dibatalkan).
void editText(const char* title, const String& initial, size_t maxLen, TextKind kind,
              std::function<void(const String&)> onDone);

}  // namespace ui
