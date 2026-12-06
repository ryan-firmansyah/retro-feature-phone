// Input Manager: mengubah event joystick menjadi event UI (Bab 4.1).
//   UP/DOWN/LEFT/RIGHT  -> Up/Down/Left/Right (termasuk auto-repeat)
//   CENTER singkat      -> Select
//   CENTER tekan lama   -> Back
// Juga menyediakan input device "keypad" untuk LVGL.
#pragma once
#include <lvgl.h>

enum class UiEvent : uint8_t { Up, Down, Left, Right, Select, Back };

namespace input {

void begin();
// Membaca joystick; mengembalikan true dan mengisi `out` bila ada event UI.
bool poll(UiEvent& out);

// Indev keypad LVGL. Event diumpankan lewat feedKey().
lv_indev_t* indev();
void feedKey(uint32_t lvKey);

const char* eventName(UiEvent e);

}  // namespace input
