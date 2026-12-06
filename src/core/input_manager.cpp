#include "input_manager.h"
#include "hardware/joystick.h"

namespace input {

static lv_indev_t* s_indev = nullptr;

// Antrean tombol untuk LVGL. Setiap tombol dikirim sebagai PRESSED lalu
// RELEASED pada pembacaan berikutnya.
static constexpr uint8_t kQ = 8;
static uint32_t s_keys[kQ];
static uint8_t s_head = 0, s_tail = 0;
static bool s_pressedSent = false;

static void readCb(lv_indev_t*, lv_indev_data_t* data) {
  static uint32_t lastKey = LV_KEY_ENTER;
  if (s_tail == s_head) {
    data->key = lastKey;
    data->state = LV_INDEV_STATE_RELEASED;
    return;
  }
  uint32_t key = s_keys[s_tail];
  data->key = key;
  lastKey = key;
  if (!s_pressedSent) {
    data->state = LV_INDEV_STATE_PRESSED;
    s_pressedSent = true;
  } else {
    data->state = LV_INDEV_STATE_RELEASED;
    s_pressedSent = false;
    s_tail = (s_tail + 1) % kQ;
  }
  data->continue_reading = (s_tail != s_head);
}

void begin() {
  joystick::begin();
  s_indev = lv_indev_create();
  lv_indev_set_type(s_indev, LV_INDEV_TYPE_KEYPAD);
  lv_indev_set_read_cb(s_indev, readCb);
}

bool poll(UiEvent& out) {
  joystick::update();
  joystick::Event ev;
  while (joystick::poll(ev)) {
    switch (ev.key) {
      case joystick::Key::Up:    out = UiEvent::Up; return true;
      case joystick::Key::Down:  out = UiEvent::Down; return true;
      case joystick::Key::Left:  out = UiEvent::Left; return true;
      case joystick::Key::Right: out = UiEvent::Right; return true;
      case joystick::Key::Center:
        if (ev.type == joystick::EventType::ShortPress) { out = UiEvent::Select; return true; }
        if (ev.type == joystick::EventType::LongPress) { out = UiEvent::Back; return true; }
        break;
      default: break;
    }
  }
  return false;
}

lv_indev_t* indev() { return s_indev; }

void feedKey(uint32_t lvKey) {
  uint8_t next = (s_head + 1) % kQ;
  if (next == s_tail) return;  // penuh: abaikan
  s_keys[s_head] = lvKey;
  s_head = next;
}

const char* eventName(UiEvent e) {
  switch (e) {
    case UiEvent::Up: return "UP";
    case UiEvent::Down: return "DOWN";
    case UiEvent::Left: return "LEFT";
    case UiEvent::Right: return "RIGHT";
    case UiEvent::Select: return "SELECT";
    case UiEvent::Back: return "BACK";
  }
  return "?";
}

}  // namespace input
