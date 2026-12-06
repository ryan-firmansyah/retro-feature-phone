// Game Snake V1.1. Papan 23x15 sel (10 px), digambar ke canvas LVGL.
// Kontrol: arah = belok, SELECT = mulai/jeda, tahan CENTER = keluar.
// Skor tertinggi disimpan di /RETROPHONE/APPS/GAMES/snake.json (hanya saat rekor baru).
#include "snake_app.h"
#include <Arduino.h>
#include <lvgl.h>
#include "apps/snake/snake_engine.h"
#include "core/screen_manager.h"
#include "core/storage_manager.h"
#include "ui/components/widgets.h"
#include "ui/screens/common_screens.h"
#include "ui/theme/theme.h"

namespace snake {

static constexpr int kCols = 23, kRows = 15, kCell = 10;
static constexpr int kBoardW = kCols * kCell, kBoardH = kRows * kCell;

static int s_best = 0;
static bool s_bestLoaded = false;

static void loadBest() {
  if (!storage::available()) return;
  JsonDocument doc;
  if (storage::readJson(storage::path::SNAKE, doc) == storage::Result::Ok) {
    s_best = doc["highscore"] | 0;
  }
  s_bestLoaded = true;
}

static void saveBest() {
  JsonDocument doc;
  doc["highscore"] = s_best;
  storage::Result r = storage::writeJson(storage::path::SNAKE, doc);
  Serial.printf("[snake] simpan skor tertinggi %d: %s\n", s_best, storage::resultText(r));
}

class SnakeScreen : public Screen {
 public:
  SnakeScreen() : eng_(kCols, kRows) {}
  ~SnakeScreen() override {
    if (timer_) lv_timer_delete(timer_);
    if (buf_) lv_draw_buf_destroy(buf_);
  }
  const char* name() const override { return "Snake"; }

  void build(lv_obj_t* root) override {
    ui::Layout l = ui::makeLayout(root, "SNAKE", "Arrows steer   SELECT pause   Hold = exit");
    lv_obj_t* box = l.content;

    score_ = lv_label_create(box);
    lv_obj_set_width(score_, 232);
    lv_obj_set_style_text_font(score_, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(score_, lv_color_hex(theme::TEXT), 0);
    lv_obj_set_style_text_align(score_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(score_, 4, 1);

    buf_ = lv_draw_buf_create(kBoardW, kBoardH, LV_COLOR_FORMAT_RGB565, 0);
    canvas_ = lv_canvas_create(box);
    if (buf_) lv_canvas_set_draw_buf(canvas_, buf_);
    lv_obj_set_pos(canvas_, 5, 22);

    overlay_ = lv_obj_create(box);
    lv_obj_remove_style_all(overlay_);
    lv_obj_set_size(overlay_, 190, 74);
    lv_obj_align(overlay_, LV_ALIGN_TOP_MID, 0, 56);
    lv_obj_set_style_bg_color(overlay_, lv_color_hex(theme::BG), 0);
    lv_obj_set_style_bg_opa(overlay_, LV_OPA_90, 0);
    lv_obj_set_style_border_width(overlay_, 2, 0);
    lv_obj_set_style_border_color(overlay_, lv_color_hex(theme::ACCENT), 0);
    lv_obj_set_style_radius(overlay_, 8, 0);
    msg_ = lv_label_create(overlay_);
    lv_obj_set_width(msg_, 180);
    lv_obj_set_style_text_align(msg_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(msg_, lv_color_hex(theme::TEXT), 0);
    lv_obj_center(msg_);

    loadBest();
    timer_ = lv_timer_create(onTimer, 200, this);
    lv_timer_pause(timer_);
    newGame();
  }

  bool onEvent(UiEvent e) override {
    switch (e) {
      case UiEvent::Up:    return steer(Dir::Up);
      case UiEvent::Down:  return steer(Dir::Down);
      case UiEvent::Left:  return steer(Dir::Left);
      case UiEvent::Right: return steer(Dir::Right);
      case UiEvent::Select: onSelect(); return true;
      default: return false;
    }
  }

  // Tahan CENTER: keluar (pop oleh ScreenManager).
  bool onBack() override { return false; }

 private:
  enum class State : uint8_t { Ready, Playing, Paused, Over };

  bool steer(Dir d) {
    if (state_ == State::Playing) eng_.turn(d);
    return true;   // arah tidak pernah menutup halaman
  }

  void onSelect() {
    switch (state_) {
      case State::Ready: start(); break;
      case State::Playing: pause(); break;
      case State::Paused: start(); break;
      case State::Over: newGame(); break;
    }
  }

  void px(int cx, int cy, uint32_t color) {
    lv_color_t c = lv_color_hex(color);
    for (int y = 0; y < kCell - 1; y++)
      for (int x = 0; x < kCell - 1; x++) lv_canvas_set_px(canvas_, cx * kCell + x, cy * kCell + y, c, LV_OPA_COVER);
  }
  void erase(int cx, int cy) { px(cx, cy, theme::SURFACE); }

  void drawAll() {
    lv_canvas_fill_bg(canvas_, lv_color_hex(theme::SURFACE), LV_OPA_COVER);
    bool first = true;
    for (const Cell& c : eng_.body()) {
      px(c.x, c.y, first ? 0xF2F0E6 : theme::ACCENT);   // kepala lebih terang
      first = false;
    }
    px(eng_.food().x, eng_.food().y, theme::DANGER);
  }

  void updateScore() {
    char b[48];
    snprintf(b, sizeof(b), "Score %d     Best %d", eng_.score(), s_best);
    lv_label_set_text(score_, b);
  }

  void showOverlay(const char* text) {
    lv_label_set_text(msg_, text);
    lv_obj_center(msg_);
    lv_obj_remove_flag(overlay_, LV_OBJ_FLAG_HIDDEN);
  }
  void hideOverlay() { lv_obj_add_flag(overlay_, LV_OBJ_FLAG_HIDDEN); }

  void newGame() {
    eng_.reset(micros() ^ (millis() << 7));
    drawAll();
    updateScore();
    state_ = State::Ready;
    lv_timer_pause(timer_);
    showOverlay("SNAKE\n\nSELECT = start");
  }

  void start() {
    hideOverlay();
    state_ = State::Playing;
    lv_timer_set_period(timer_, eng_.intervalMs());
    lv_timer_resume(timer_);
  }

  void pause() {
    state_ = State::Paused;
    lv_timer_pause(timer_);
    showOverlay("PAUSED\n\nSELECT = resume");
  }

  void gameOver(bool won) {
    state_ = State::Over;
    lv_timer_pause(timer_);
    bool record = eng_.score() > s_best;
    if (record) {
      s_best = eng_.score();
      saveBest();
    }
    updateScore();
    char b[80];
    snprintf(b, sizeof(b), "%s\nScore %d%s\nSELECT = again", won ? "YOU WIN!" : "GAME OVER", eng_.score(),
             record ? "  NEW BEST!" : "");
    showOverlay(b);
  }

  static void onTimer(lv_timer_t* t) { static_cast<SnakeScreen*>(lv_timer_get_user_data(t))->tick(); }

  void tick() {
    if (state_ != State::Playing) return;
    Step s = eng_.step();
    if (s == Step::Died) { gameOver(false); return; }
    if (eng_.hasRemovedTail()) erase(eng_.removedTail().x, eng_.removedTail().y);
    // Kepala lama menjadi badan; kepala baru digambar terang.
    const auto& body = eng_.body();
    if (body.size() > 1) px(body[1].x, body[1].y, theme::ACCENT);
    px(eng_.head().x, eng_.head().y, 0xF2F0E6);
    if (s == Step::Ate) {
      px(eng_.food().x, eng_.food().y, theme::DANGER);
      updateScore();
      lv_timer_set_period(timer_, eng_.intervalMs());
    }
    if (s == Step::Won) gameOver(true);
  }

  Engine eng_;
  State state_ = State::Ready;
  lv_draw_buf_t* buf_ = nullptr;
  lv_obj_t *canvas_ = nullptr, *score_ = nullptr, *overlay_ = nullptr, *msg_ = nullptr;
  lv_timer_t* timer_ = nullptr;
};

void open() {
  if (storage::available()) loadBest();
  screens::open<SnakeScreen>();
}

}  // namespace snake
