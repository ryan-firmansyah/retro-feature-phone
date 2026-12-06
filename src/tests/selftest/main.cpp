// Self-test logika murni (mesin kalkulator + fungsi tanggal Calendar) di board.
#include <Arduino.h>
#include "apps/calculator/calc_engine.h"
#include "apps/calendar/calendar_date.h"
#include "core/file_utils.h"
#include "apps/snake/snake_engine.h"

static int s_pass = 0, s_fail = 0;

static void check(const char* name, const std::string& got, const std::string& want) {
  bool ok = got == want;
  ok ? s_pass++ : s_fail++;
  Serial.printf("%s  %-28s got=%-16s want=%s\n", ok ? "PASS" : "FAIL", name, got.c_str(), want.c_str());
}

static std::string run(const char* keys) {
  calc::Engine e;
  for (const char* p = keys; *p; p++) e.press(*p);
  return e.display();
}

static std::string num(int v) { return std::to_string(v); }

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n=== SELFTEST: kalkulator + tanggal ===");

  check("12+3=", run("12+3="), "15");
  check("12+3*2= (kiri-ke-kanan)", run("12+3*2="), "30");
  check("7/0= (bagi nol)", run("7/0="), "Error");
  check("Error lalu angka", run("7/0=5"), "5");
  check("0.1+0.2=", run("0.1+0.2="), "0.3");
  check("1/3=", run("1/3="), "0.3333333333");
  check("5N*2= (negatif)", run("5N*2="), "-10");
  check("9D (hapus)", run("9D"), "0");
  check("123D", run("123D"), "12");
  check("50%", run("50%"), "0.5");
  check("200*5%=", run("200*5%="), "10");
  check("2*3=+4=", run("2*3=+4="), "10");
  check("5+= (operan sama)", run("5+="), "10");
  check("5+*3= (ganti operator)", run("5+*3="), "15");
  check("1.5.5 (satu titik)", run("1.5.5"), "1.55");
  check("batas 12 digit", run("12345678901234567890"), "123456789012");
  check(".5+.5=", run(".5+.5="), "1");
  check("10-20=", run("10-20="), "-10");
  check("C setelah hitung", run("9+9=C"), "0");
  check("00012", run("00012"), "12");
  check("3-3= (jangan -0)", run("3-3="), "0");
  check("9999999999*9999999999=", run("9999999999*9999999999="), "9.999999998e+19");
  {
    calc::Engine e;
    for (const char* p = "12+3"; *p; p++) e.press(*p);
    check("ekspresi '12+3'", e.expression(), "12 +");
    e.press('=');
    check("ekspresi setelah =", e.expression(), "12 + 3 =");
  }

  using namespace caldate;
  check("weekday 2026-12-06 (Min)", num(weekday(2026, 12, 6)), "6");
  check("weekday 2026-12-10 (Kam)", num(weekday(2026, 12, 10)), "3");
  check("weekday 2024-02-29 (Kam)", num(weekday(2024, 2, 29)), "3");
  check("weekday 2000-01-01 (Sab)", num(weekday(2000, 1, 1)), "5");
  check("hari Feb 2024", num(daysInMonth(2024, 2)), "29");
  check("hari Feb 2100->bukan kabisat", num(daysInMonth(2100, 2)), "28");
  check("hari Feb 2000", num(daysInMonth(2000, 2)), "29");
  check("+1 dari 2026-12-31", key(addDays({2026, 12, 31}, 1)), "2027-01-01");
  check("-1 dari 2026-03-01", key(addDays({2026, 3, 1}, -1)), "2026-02-28");
  check("+7 dari 2024-02-26", key(addDays({2024, 2, 26}, 7)), "2024-03-04");
  check("-7 dari 2026-01-03", key(addDays({2026, 1, 3}, -7)), "2025-12-27");
  check("clamp bawah", key(addDays({2000, 1, 1}, -1)), "2000-01-01");
  check("clamp atas", key(addDays({2099, 12, 31}, 1)), "2099-12-31");
  {
    Date d;
    check("parse valid", parse("2026-12-10", d) ? key(d) : "gagal", "2026-12-10");
    check("parse 2026-02-30", parse("2026-02-30", d) ? "ok" : "gagal", "gagal");
    check("parse ngawur", parse("abcd-ef-gh", d) ? "ok" : "gagal", "gagal");
    Date b = fromBuildDate("Dec  6 2026");
    check("fromBuildDate", key(b), "2026-12-06");
    Date b2 = fromBuildDate("Jan 15 2027");
    check("fromBuildDate 2", key(b2), "2027-01-15");
  }

  {
    using namespace fileutil;
    auto yn = [](bool b) { return std::string(b ? "ya" : "tidak"); };
    check("join root", join("/", "a.txt"), "/a.txt");
    check("join sub", join("/RETROPHONE/", "x"), "/RETROPHONE/x");
    check("parent file", parent("/RETROPHONE/TEST/t05.txt"), "/RETROPHONE/TEST");
    check("parent top", parent("/a.txt"), "/");
    check("baseName", baseName("/RETROPHONE/TEST/t05.txt"), "t05.txt");
    check("protected /RETROPHONE", yn(isProtected("/RETROPHONE")), "ya");
    check("protected tasks.json", yn(isProtected("/RETROPHONE/APPS/TASKS/tasks.json")), "ya");
    check("protected huruf kecil", yn(isProtected("/retrophone/apps/notes/notes.json")), "ya");
    check("protected SYSTEM/", yn(isProtected("/RETROPHONE/SYSTEM/")), "ya");
    check("TEST bebas", yn(isProtected("/RETROPHONE/TEST/t05.txt")), "tidak");
    check("file luar bebas", yn(isProtected("/foto.jpg")), "tidak");
    check("APPSX bukan APPS", yn(isProtected("/RETROPHONE/APPSX/a")), "tidak");
    check("nama valid", yn(validName("catatan 1.txt")), "ya");
    check("nama kosong", yn(validName("")), "tidak");
    check("nama berslash", yn(validName("a/b")), "tidak");
    check("nama bertitik dua", yn(validName("a:b")), "tidak");
    check("nama '..'", yn(validName("..")), "tidak");
    check("nama akhir spasi", yn(validName("abc ")), "tidak");
    check("nama 41 huruf", yn(validName(std::string(41, 'a'))), "tidak");
    check("size 0", formatSize(0), "0 B");
    check("size 1023", formatSize(1023), "1023 B");
    check("size 1536", formatSize(1536), "1.5 KB");
    check("size 5 MB", formatSize(5ULL * 1024 * 1024), "5.0 MB");
    check("size 8000 MiB", formatSize(8000ULL * 1024 * 1024), "7.81 GB");
    {
      std::string o;
      bool bin = sanitizePreview("a\r\nb\tc", 6, o);
      check("preview teks", o, "a\nb  c");
      check("preview bukan biner", yn(bin), "tidak");
      const char raw[8] = {1, 2, 3, 0, 5, 6, 7, 'a'};
      check("preview biner", yn(sanitizePreview(raw, 8, o)), "ya");
      const char hi[4] = {(char)0xC3, (char)0xA9, 'a', 'b'};
      check("preview 50% tinggi (batas)", yn(sanitizePreview(hi, 4, o)), "tidak");
      const char hi2[8] = {'a', 'b', 'c', 'd', 'e', (char)0xC3, (char)0xA9, 'f'};
      check("preview UTF-8 dalam teks", yn(sanitizePreview(hi2, 8, o)), "tidak");
      const char hi3[4] = {(char)0xFF, (char)0xFE, (char)0xFD, 'a'};
      check("preview byte tinggi", yn(sanitizePreview(hi3, 4, o)), "ya");
    }
  }

  {
    using namespace snake;
    auto yn = [](bool b) { return std::string(b ? "ya" : "tidak"); };
    {
      Engine e(23, 15);
      e.reset(12345);
      check("snake awal panjang", num((int)e.body().size()), "3");
      check("snake kepala x", num(e.head().x), "11");
      check("snake kepala y", num(e.head().y), "7");
      Step s = e.step();
      check("snake maju", yn(s == Step::Moved), "ya");
      check("snake kepala x+1", num(e.head().x), "12");
      check("snake panjang tetap", num((int)e.body().size()), "3");
      check("snake ekor terhapus", yn(e.hasRemovedTail()), "ya");
      check("snake balik arah ditolak", yn(e.turn(Dir::Left)), "tidak");
      check("snake belok atas diterima", yn(e.turn(Dir::Up)), "ya");
      e.step();
      check("snake setelah belok y-1", num(e.head().y), "6");
      check("snake belok kembali bawah ditolak", yn(e.turn(Dir::Down)), "tidak");
    }
    {
      bool bad = false;
      for (uint32_t seed = 1; seed <= 200; seed++) {
        Engine e(23, 15);
        e.reset(seed);
        for (const Cell& c : e.body()) if (c == e.food()) bad = true;
        if (e.food().x < 0 || e.food().x >= 23 || e.food().y < 0 || e.food().y >= 15) bad = true;
      }
      check("snake makanan tak di tubuh (200 seed)", yn(bad), "tidak");
    }
    {
      Engine e(5, 5);   // kepala (2,2); dinding di x=5
      e.reset(7);
      e.setFood({0, 0});
      Step a = e.step(), b = e.step(), c = e.step();
      check("snake dinding langkah 1-2", yn(a == Step::Moved && b == Step::Moved), "ya");
      check("snake mati kena dinding", yn(c == Step::Died), "ya");
      check("snake tidak hidup", yn(e.alive()), "tidak");
    }
    {
      Engine e(23, 15);
      e.reset(99);
      e.setFood({12, 7});
      Step s = e.step();
      check("snake makan", yn(s == Step::Ate), "ya");
      check("snake tumbuh jadi 4", num((int)e.body().size()), "4");
      check("snake skor 1", num(e.score()), "1");
      check("snake interval skor 1", num(e.intervalMs()), "194");
    }
    {
      Engine e(23, 15);   // tubuh menabrak diri sendiri (panjang 5, putar U)
      e.reset(5);
      e.setFood({12, 7}); e.step();
      e.setFood({13, 7}); e.step();
      check("snake panjang 5", num((int)e.body().size()), "5");
      e.setFood({0, 0});
      e.turn(Dir::Up);   e.step();
      e.turn(Dir::Left); e.step();
      e.turn(Dir::Down);
      check("snake tabrak diri", yn(e.step() == Step::Died), "ya");
    }
    {
      Engine e(4, 2);   // isi seluruh papan -> menang
      e.reset(3);
      e.setFood({3, 1}); e.step();
      e.turn(Dir::Up);   e.setFood({3, 0}); e.step();
      e.turn(Dir::Left); e.setFood({2, 0}); e.step();
      e.setFood({1, 0}); e.step();
      e.setFood({0, 0});
      check("snake menang", yn(e.step() == Step::Won), "ya");
      check("snake skor menang 5", num(e.score()), "5");
    }
    {
      Engine e(23, 15);
      e.reset(1);
      check("snake interval awal", num(e.intervalMs()), "200");
    }
  }

  Serial.printf("\nHASIL: %d PASS, %d FAIL\n", s_pass, s_fail);
}

void loop() { delay(1000); }
