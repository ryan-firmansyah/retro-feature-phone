#include "screen_manager.h"
#include <Arduino.h>
#include <vector>
#include "ui/theme/theme.h"

class ScreenManagerAccess {
 public:
  static void setRoot(Screen& s, lv_obj_t* r) { s.root_ = r; }
  static void setGroup(Screen& s, lv_group_t* g) { s.group_ = g; }
};

namespace screens {

enum class OpType : uint8_t { Push, Pop, PopToRoot };
struct Op {
  OpType type;
  std::unique_ptr<Screen> screen;
};

static std::vector<std::unique_ptr<Screen>> s_stack;
static std::vector<Op> s_ops;
static uint32_t s_lastTick = 0;

static void activate(Screen& s) {
  lv_indev_set_group(input::indev(), s.group());
  lv_screen_load(s.root());
  s.onResume();
}

static void doPush(std::unique_ptr<Screen> s) {
  lv_obj_t* root = lv_obj_create(nullptr);
  theme::applyScreen(root);
  lv_group_t* g = lv_group_create();
  lv_group_set_wrap(g, true);
  ScreenManagerAccess::setRoot(*s, root);
  ScreenManagerAccess::setGroup(*s, g);
  s->build(root);
  Serial.printf("[screen] push %s (depth %u)\n", s->name(), (unsigned)(s_stack.size() + 1));
  s_stack.push_back(std::move(s));
  activate(*s_stack.back());
}

static void doPop() {
  if (s_stack.size() <= 1) return;  // halaman root tidak bisa ditutup
  std::unique_ptr<Screen> old = std::move(s_stack.back());
  s_stack.pop_back();
  Serial.printf("[screen] pop %s (depth %u)\n", old->name(), (unsigned)s_stack.size());
  activate(*s_stack.back());
  lv_obj_delete(old->root());
  lv_group_delete(old->group());
}

void begin() {
  s_stack.reserve(8);
  s_ops.reserve(8);
}

void push(std::unique_ptr<Screen> s) { s_ops.push_back({OpType::Push, std::move(s)}); }
void pop() { s_ops.push_back({OpType::Pop, nullptr}); }
void popToRoot() { s_ops.push_back({OpType::PopToRoot, nullptr}); }

void process() {
  // Operasi dapat menambah operasi baru (mis. onResume membuka halaman lain),
  // jadi proses sampai antrean kosong.
  while (!s_ops.empty()) {
    std::vector<Op> ops;
    ops.swap(s_ops);
    for (auto& op : ops) {
      switch (op.type) {
        case OpType::Push: doPush(std::move(op.screen)); break;
        case OpType::Pop: doPop(); break;
        case OpType::PopToRoot: while (s_stack.size() > 1) doPop(); break;
      }
    }
  }
  if (!s_stack.empty() && millis() - s_lastTick >= 1000) {
    s_lastTick = millis();
    s_stack.back()->onTick();
  }
}

void handleEvent(UiEvent e) {
  if (s_stack.empty()) return;
  Screen* s = s_stack.back().get();
  if (s->onEvent(e)) return;

  if (e == UiEvent::Back) {
    if (!s->onBack()) pop();
    return;
  }

  if (s->inputMode() == InputMode::Nav) {
    switch (e) {
      case UiEvent::Up:     input::feedKey(LV_KEY_PREV); break;
      case UiEvent::Down:   input::feedKey(LV_KEY_NEXT); break;
      case UiEvent::Right:
      case UiEvent::Select: input::feedKey(LV_KEY_ENTER); break;
      case UiEvent::Left:   if (!s->onBack()) pop(); break;
      default: break;
    }
  } else {
    switch (e) {
      case UiEvent::Up:     input::feedKey(LV_KEY_UP); break;
      case UiEvent::Down:   input::feedKey(LV_KEY_DOWN); break;
      case UiEvent::Left:   input::feedKey(LV_KEY_LEFT); break;
      case UiEvent::Right:  input::feedKey(LV_KEY_RIGHT); break;
      case UiEvent::Select: input::feedKey(LV_KEY_ENTER); break;
      default: break;
    }
  }
}

Screen* top() { return s_stack.empty() ? nullptr : s_stack.back().get(); }
size_t depth() { return s_stack.size(); }

}  // namespace screens
