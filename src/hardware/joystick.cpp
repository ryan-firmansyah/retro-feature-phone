#include "joystick.h"
#include <Arduino.h>
#include "config.h"

namespace joystick {

static const uint8_t kPins[(int)Key::Count] = {
  PIN_JOY_UP, PIN_JOY_DOWN, PIN_JOY_LEFT, PIN_JOY_RIGHT, PIN_JOY_CENTER,
};

struct KeyState {
  bool raw;            // pembacaan mentah terakhir (true = ditekan)
  bool stable;         // level setelah debounce
  uint32_t rawSince;   // waktu raw terakhir berubah
  uint32_t pressedAt;  // waktu stable menjadi ditekan
  uint32_t nextRepeat; // jadwal auto-repeat berikutnya
  bool longFired;      // long-press CENTER sudah dikirim
};

static KeyState s_keys[(int)Key::Count];

static constexpr uint8_t kQueueSize = 16;
static Event s_queue[kQueueSize];
static uint8_t s_head = 0, s_tail = 0;

static void push(Key k, EventType t, bool repeat, uint32_t now) {
  uint8_t next = (s_head + 1) % kQueueSize;
  if (next == s_tail) return;  // antrean penuh: buang event terbaru
  s_queue[s_head] = {k, t, repeat, now};
  s_head = next;
}

void begin() {
  uint32_t now = millis();
  for (int i = 0; i < (int)Key::Count; i++) {
    pinMode(kPins[i], INPUT_PULLUP);
  }
  delay(2);
  for (int i = 0; i < (int)Key::Count; i++) {
    bool pressed = digitalRead(kPins[i]) == LOW;
    // Tombol yang sudah ditekan saat boot dianggap "sedang ditahan" tanpa event,
    // agar tidak memicu aksi palsu.
    s_keys[i] = {pressed, pressed, now, now, UINT32_MAX, true};
  }
  s_head = s_tail = 0;
}

uint8_t update() {
  uint32_t now = millis();
  uint8_t before = (s_head - s_tail + kQueueSize) % kQueueSize;

  for (int i = 0; i < (int)Key::Count; i++) {
    KeyState& ks = s_keys[i];
    Key key = (Key)i;
    bool raw = digitalRead(kPins[i]) == LOW;
    if (raw != ks.raw) {
      ks.raw = raw;
      ks.rawSince = now;
    }

    // Debounce: level dianggap stabil bila tidak berubah selama JOY_DEBOUNCE_MS.
    if (ks.stable != ks.raw && (now - ks.rawSince) >= JOY_DEBOUNCE_MS) {
      ks.stable = ks.raw;
      if (ks.stable) {
        ks.pressedAt = now;
        ks.longFired = false;
        if (key == Key::Center) {
          ks.nextRepeat = UINT32_MAX;  // CENTER: tunggu lepas / long-press
        } else {
          push(key, EventType::Press, false, now);
          ks.nextRepeat = now + JOY_REPEAT_DELAY_MS;
        }
      } else {
        if (key == Key::Center && !ks.longFired) {
          push(key, EventType::ShortPress, false, now);
        }
        ks.nextRepeat = UINT32_MAX;
      }
    }

    if (ks.stable) {
      if (key == Key::Center) {
        if (!ks.longFired && (now - ks.pressedAt) >= JOY_LONGPRESS_MS) {
          ks.longFired = true;
          push(key, EventType::LongPress, false, now);
        }
      } else if (ks.nextRepeat != UINT32_MAX && (int32_t)(now - ks.nextRepeat) >= 0) {
        push(key, EventType::Press, true, now);
        ks.nextRepeat = now + JOY_REPEAT_RATE_MS;
      }
    }
  }

  uint8_t after = (s_head - s_tail + kQueueSize) % kQueueSize;
  return after > before ? after - before : 0;
}

bool poll(Event& out) {
  if (s_tail == s_head) return false;
  out = s_queue[s_tail];
  s_tail = (s_tail + 1) % kQueueSize;
  return true;
}

bool isPressed(Key k) { return s_keys[(int)k].stable; }

const char* keyName(Key k) {
  switch (k) {
    case Key::Up: return "UP";
    case Key::Down: return "DOWN";
    case Key::Left: return "LEFT";
    case Key::Right: return "RIGHT";
    case Key::Center: return "CENTER";
    default: return "?";
  }
}

const char* typeName(EventType t) {
  switch (t) {
    case EventType::Press: return "PRESS";
    case EventType::ShortPress: return "SHORT";
    case EventType::LongPress: return "LONG";
    default: return "?";
  }
}

}  // namespace joystick
