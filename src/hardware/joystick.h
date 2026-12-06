// Driver joystick 5-way digital (5 sakelar aktif-LOW, INPUT_PULLUP).
// Non-blocking: panggil joystick::update() sesering mungkin dari loop.
// Fitur: debounce, short/long press CENTER, auto-repeat arah.
#pragma once
#include <stdint.h>

namespace joystick {

enum class Key : uint8_t { Up = 0, Down, Left, Right, Center, Count };

enum class EventType : uint8_t {
  Press,        // arah ditekan (atau auto-repeat saat ditahan)
  ShortPress,   // CENTER dilepas sebelum batas long-press
  LongPress,    // CENTER ditahan melewati JOY_LONGPRESS_MS
};

struct Event {
  Key key;
  EventType type;
  bool repeat;       // true bila Press berasal dari auto-repeat
  uint32_t timeMs;
};

void begin();
// Memindai pin dan mengisi antrean event. Mengembalikan jumlah event baru.
uint8_t update();
// Mengambil satu event dari antrean. false bila kosong.
bool poll(Event& out);
// Level stabil (setelah debounce): true = sedang ditekan.
bool isPressed(Key k);

const char* keyName(Key k);
const char* typeName(EventType t);

}  // namespace joystick
