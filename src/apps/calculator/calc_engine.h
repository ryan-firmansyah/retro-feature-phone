// Mesin kalkulator 4 fungsi (tanpa UI) — kalkulator "langsung hitung" ala kalkulator saku:
// 12 + 3 * 2 = dihitung kiri-ke-kanan => 30 (bukan 18).
// Terpisah dari LVGL agar bisa diuji sendiri (env calc_selftest).
#pragma once
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace calc {

class Engine {
 public:
  static constexpr size_t kMaxDigits = 12;

  Engine() { clear(); }

  void clear() {
    cur_ = "0";
    acc_ = 0;
    op_ = 0;
    fresh_ = true;
    error_ = false;
    expr_.clear();
  }

  // Tombol: '0'-'9', '.', '+', '-', '*', '/', '=', 'C', 'D' (hapus 1 karakter),
  // 'N' (+/-), '%'.
  void press(char k) {
    if (k == 'C') { clear(); return; }
    if (error_) clear();   // tombol apa pun setelah Error memulai dari awal
    if (k >= '0' && k <= '9') digit(k);
    else if (k == '.') dot();
    else if (k == '+' || k == '-' || k == '*' || k == '/') oper(k);
    else if (k == '=') equals();
    else if (k == 'D') del();
    else if (k == 'N') negate();
    else if (k == '%') percent();
  }

  // Teks yang ditampilkan pada layar utama.
  std::string display() const { return error_ ? "Error" : cur_; }
  // Baris kecil di atas layar, mis. "12 +" atau "12 + 3 =".
  std::string expression() const { return expr_; }
  bool isError() const { return error_; }

  static std::string format(double v) {
    if (std::isnan(v) || std::isinf(v)) return "Error";
    if (v == 0) return "0";   // hindari "-0"
    char buf[32];
    snprintf(buf, sizeof(buf), "%.10g", v);
    return buf;
  }

 private:
  static size_t digitCount(const std::string& s) {
    size_t n = 0;
    for (char c : s) if (c >= '0' && c <= '9') n++;
    return n;
  }
  double value() const { return atof(cur_.c_str()); }

  void digit(char d) {
    if (fresh_) { cur_ = "0"; fresh_ = false; }
    if (cur_ == "0") cur_ = std::string(1, d);
    else if (cur_ == "-0") cur_ = std::string("-") + d;
    else if (digitCount(cur_) < kMaxDigits) cur_ += d;
  }

  void dot() {
    if (fresh_) { cur_ = "0"; fresh_ = false; }
    if (cur_.find('.') == std::string::npos && digitCount(cur_) < kMaxDigits) cur_ += '.';
  }

  void del() {
    if (fresh_) return;
    if (!cur_.empty()) cur_.pop_back();
    if (cur_.empty() || cur_ == "-") cur_ = "0";
  }

  void negate() {
    if (cur_ == "0") return;
    if (cur_[0] == '-') cur_.erase(0, 1);
    else cur_ = "-" + cur_;
  }

  void percent() {
    cur_ = format(value() / 100.0);
    if (cur_ == "Error") { setError(); return; }
    fresh_ = true;
  }

  bool apply(double a, char op, double b, double& out) const {
    switch (op) {
      case '+': out = a + b; break;
      case '-': out = a - b; break;
      case '*': out = a * b; break;
      case '/':
        if (b == 0) return false;
        out = a / b;
        break;
      default: out = b; break;
    }
    return !(std::isnan(out) || std::isinf(out));
  }

  void setError() {
    error_ = true;
    expr_.clear();
  }

  void oper(char o) {
    double v = value();
    if (op_ && !fresh_) {
      double r;
      if (!apply(acc_, op_, v, r)) { setError(); return; }
      acc_ = r;
      cur_ = format(acc_);
    } else if (!op_) {
      acc_ = v;
    }
    // op_ && fresh_: hanya mengganti operator.
    op_ = o;
    fresh_ = true;
    expr_ = format(acc_) + " " + o;
  }

  void equals() {
    if (!op_) { fresh_ = true; return; }
    double v = value(), r;
    std::string left = format(acc_);
    if (!apply(acc_, op_, v, r)) { setError(); return; }
    expr_ = left + " " + op_ + " " + format(v) + " =";
    acc_ = r;
    cur_ = format(r);
    op_ = 0;
    fresh_ = true;
  }

  std::string cur_, expr_;
  double acc_ = 0;
  char op_ = 0;
  bool fresh_ = true;
  bool error_ = false;
};

}  // namespace calc
