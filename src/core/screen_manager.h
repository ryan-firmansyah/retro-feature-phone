// Screen Manager: tumpukan halaman (stack) + routing input.
// Operasi push/pop ditunda sampai process() agar aman dipanggil dari callback
// event LVGL (objek tidak dihapus saat callback-nya sedang berjalan).
#pragma once
#include <lvgl.h>
#include <memory>
#include "core/input_manager.h"

// Cara event arah diteruskan ke LVGL.
enum class InputMode : uint8_t {
  Nav,   // UP/DOWN = pindah fokus, RIGHT/SELECT = pilih, LEFT = kembali
  Edit,  // Arah diteruskan apa adanya (untuk keyboard layar)
};

class Screen {
 public:
  virtual ~Screen() = default;
  virtual const char* name() const = 0;
  // Membangun objek LVGL di `root`. Dipanggil sekali.
  virtual void build(lv_obj_t* root) = 0;
  // Dipanggil setelah build dan setiap kali halaman kembali ke atas stack.
  virtual void onResume() {}
  // Kesempatan pertama menangani event. true = sudah ditangani.
  virtual bool onEvent(UiEvent) { return false; }
  // BACK. true = ditangani; false = halaman ditutup (pop).
  virtual bool onBack() { return false; }
  // Dipanggil ~1x per detik saat halaman aktif.
  virtual void onTick() {}
  virtual InputMode inputMode() const { return InputMode::Nav; }

  lv_obj_t* root() const { return root_; }
  lv_group_t* group() const { return group_; }

 private:
  friend class ScreenManagerAccess;
  lv_obj_t* root_ = nullptr;
  lv_group_t* group_ = nullptr;
};

namespace screens {

void begin();
void push(std::unique_ptr<Screen> s);
void pop();
void popToRoot();
// Terapkan operasi tertunda + tick. Panggil dari loop() setelah lv_timer_handler().
void process();
// Routing event UI ke halaman aktif / LVGL.
void handleEvent(UiEvent e);
Screen* top();
size_t depth();

template <typename T, typename... Args>
void open(Args&&... args) {
  push(std::unique_ptr<Screen>(new T(std::forward<Args>(args)...)));
}

}  // namespace screens
