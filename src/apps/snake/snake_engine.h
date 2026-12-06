// Mesin game Snake (tanpa UI/LVGL/Arduino) agar bisa diuji sendiri.
// Aturan klasik: dinding dan tubuh sendiri mematikan; makan = tumbuh 1 sel + 1 poin.
#pragma once
#include <cstdint>
#include <deque>

namespace snake {

struct Cell {
  int x = 0, y = 0;
  bool operator==(const Cell& o) const { return x == o.x && y == o.y; }
};

enum class Dir : uint8_t { Up, Right, Down, Left };
enum class Step : uint8_t { Moved, Ate, Died, Won };

inline Dir opposite(Dir d) {
  switch (d) {
    case Dir::Up: return Dir::Down;
    case Dir::Down: return Dir::Up;
    case Dir::Left: return Dir::Right;
    default: return Dir::Left;
  }
}

class Engine {
 public:
  Engine(int w, int h) : w_(w), h_(h) {}

  void reset(uint32_t seed) {
    body_.clear();
    int cx = w_ / 2, cy = h_ / 2;
    body_.push_back({cx, cy});       // kepala di depan
    body_.push_back({cx - 1, cy});
    body_.push_back({cx - 2, cy});
    dir_ = Dir::Right;
    qn_ = 0;
    score_ = 0;
    alive_ = true;
    hasRemoved_ = false;
    rng_ = seed ? seed : 1;
    placeFood();
  }

  // Antrekan belokan (maks 2). Putar balik 180 derajat dan arah yang sama diabaikan.
  bool turn(Dir d) {
    Dir last = qn_ ? q_[qn_ - 1] : dir_;
    if (d == last || d == opposite(last)) return false;
    if (qn_ >= 2) return false;
    q_[qn_++] = d;
    return true;
  }

  Step step() {
    if (!alive_) return Step::Died;
    if (qn_) {
      dir_ = q_[0];
      q_[0] = q_[1];
      qn_--;
    }
    Cell n = body_.front();
    switch (dir_) {
      case Dir::Up: n.y--; break;
      case Dir::Down: n.y++; break;
      case Dir::Left: n.x--; break;
      default: n.x++; break;
    }
    if (n.x < 0 || n.y < 0 || n.x >= w_ || n.y >= h_) { alive_ = false; return Step::Died; }
    bool grow = (n == food_);
    // Ekor bergeser pergi bila tidak tumbuh, jadi sel ekor boleh ditempati.
    size_t limit = grow ? body_.size() : body_.size() - 1;
    for (size_t i = 0; i < limit; i++) {
      if (body_[i] == n) { alive_ = false; return Step::Died; }
    }
    body_.push_front(n);
    if (!grow) {
      removed_ = body_.back();
      body_.pop_back();
      hasRemoved_ = true;
      return Step::Moved;
    }
    hasRemoved_ = false;
    score_++;
    if ((int)body_.size() >= w_ * h_) { alive_ = false; return Step::Won; }
    placeFood();
    return Step::Ate;
  }

  // Memaksa posisi makanan (untuk pengujian).
  void setFood(Cell c) { food_ = c; }

  int width() const { return w_; }
  int height() const { return h_; }
  int score() const { return score_; }
  bool alive() const { return alive_; }
  Dir direction() const { return dir_; }
  const std::deque<Cell>& body() const { return body_; }
  const Cell& head() const { return body_.front(); }
  const Cell& food() const { return food_; }
  bool hasRemovedTail() const { return hasRemoved_; }
  const Cell& removedTail() const { return removed_; }

  // Selang waktu antar langkah (ms): makin banyak makan makin cepat, minimum 80.
  int intervalMs() const {
    int v = 200 - 6 * score_;
    return v < 80 ? 80 : v;
  }

 private:
  uint32_t next() {   // xorshift32: deterministik, tanpa ketergantungan platform
    rng_ ^= rng_ << 13;
    rng_ ^= rng_ >> 17;
    rng_ ^= rng_ << 5;
    return rng_;
  }

  void placeFood() {
    int freeCells = w_ * h_ - (int)body_.size();
    if (freeCells <= 0) return;
    int k = (int)(next() % (uint32_t)freeCells);
    for (int y = 0; y < h_; y++) {
      for (int x = 0; x < w_; x++) {
        bool occupied = false;
        for (const Cell& c : body_) if (c.x == x && c.y == y) { occupied = true; break; }
        if (occupied) continue;
        if (k-- == 0) { food_ = {x, y}; return; }
      }
    }
  }

  int w_, h_;
  std::deque<Cell> body_;
  Cell food_, removed_;
  Dir dir_ = Dir::Right;
  Dir q_[2] = {Dir::Right, Dir::Right};
  int qn_ = 0;
  int score_ = 0;
  bool alive_ = true;
  bool hasRemoved_ = false;
  uint32_t rng_ = 1;
};

}  // namespace snake
