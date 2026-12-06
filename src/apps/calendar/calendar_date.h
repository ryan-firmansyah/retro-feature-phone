// Fungsi tanggal murni untuk Calendar (tanpa LVGL/Arduino) agar bisa diuji sendiri.
// Kalender Gregorian, minggu dimulai Senin.
#pragma once
#include <cstdio>
#include <cstring>
#include <string>

namespace caldate {

constexpr int kMinYear = 2000;
constexpr int kMaxYear = 2099;

struct Date {
  int y = 2026, m = 1, d = 1;
  bool operator==(const Date& o) const { return y == o.y && m == o.m && d == o.d; }
};

inline bool isLeap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

inline int daysInMonth(int y, int m) {
  static const int dm[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (m < 1 || m > 12) return 30;
  return (m == 2 && isLeap(y)) ? 29 : dm[m - 1];
}

// Hari dalam seminggu: 0 = Senin ... 6 = Minggu (algoritma Sakamoto).
inline int weekday(int y, int m, int d) {
  static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  if (m < 3) y -= 1;
  int sun0 = (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;  // 0 = Minggu
  return (sun0 + 6) % 7;
}

inline bool valid(int y, int m, int d) {
  return y >= kMinYear && y <= kMaxYear && m >= 1 && m <= 12 && d >= 1 && d <= daysInMonth(y, m);
}

// Geser tanggal sebanyak `delta` hari (dibatasi ke kMinYear..kMaxYear).
inline Date addDays(Date x, int delta) {
  while (delta > 0) {
    if (x.d < daysInMonth(x.y, x.m)) x.d++;
    else {
      x.d = 1;
      if (++x.m > 12) { x.m = 1; x.y++; }
    }
    delta--;
  }
  while (delta < 0) {
    if (x.d > 1) x.d--;
    else {
      if (--x.m < 1) { x.m = 12; x.y--; }
      x.d = daysInMonth(x.y, x.m);
    }
    delta++;
  }
  if (x.y < kMinYear) { x.y = kMinYear; x.m = 1; x.d = 1; }
  if (x.y > kMaxYear) { x.y = kMaxYear; x.m = 12; x.d = 31; }
  return x;
}

// "YYYY-MM-DD"
inline std::string key(int y, int m, int d) {
  char b[16];
  snprintf(b, sizeof(b), "%04d-%02d-%02d", y, m, d);
  return b;
}
inline std::string key(const Date& x) { return key(x.y, x.m, x.d); }

// Parse "YYYY-MM-DD". true bila format dan nilai valid.
inline bool parse(const std::string& s, Date& out) {
  int y, m, d;
  if (s.size() != 10) return false;
  if (sscanf(s.c_str(), "%4d-%2d-%2d", &y, &m, &d) != 3) return false;
  if (!valid(y, m, d)) return false;
  out.y = y; out.m = m; out.d = d;
  return true;
}

inline const char* monthName(int m) {
  static const char* n[] = {"JANUARY", "FEBRUARY", "MARCH", "APRIL", "MAY", "JUNE", "JULY",
                            "AUGUST", "SEPTEMBER", "OCTOBER", "NOVEMBER", "DECEMBER"};
  return (m >= 1 && m <= 12) ? n[m - 1] : "?";
}
inline const char* monthShort(int m) {
  static const char* n[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  return (m >= 1 && m <= 12) ? n[m - 1] : "?";
}
inline const char* weekdayShort(int wd) {
  static const char* n[] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
  return (wd >= 0 && wd <= 6) ? n[wd] : "?";
}

// Tanggal build dari __DATE__ ("Dec  6 2026"); dipakai bila jam belum diatur.
inline Date fromBuildDate(const char* dateMacro) {
  static const char* mon = "JanFebMarAprMayJunJulAugSepOctNovDec";
  Date r;
  char mm[4] = {0};
  int d = 1, y = 2026;
  if (sscanf(dateMacro, "%3s %d %d", mm, &d, &y) == 3) {
    const char* p = strstr(mon, mm);
    if (p) r.m = (int)((p - mon) / 3) + 1;
    r.d = d;
    r.y = y;
  }
  if (!valid(r.y, r.m, r.d)) r = Date{};
  return r;
}

}  // namespace caldate
