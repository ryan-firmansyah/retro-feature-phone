#pragma once
#include "core/screen_manager.h"

namespace home {

// Halaman root (Bab 8.2): jam, tanggal, ringkasan Tasks.
// SELECT/LEFT = Main Menu, RIGHT = Info perangkat.
std::unique_ptr<Screen> create();

}  // namespace home
