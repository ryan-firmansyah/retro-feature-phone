// =============================================================================
//  Tahap 4 — MicroSD test
//    T04  Mount kartu, tampilkan tipe & kapasitas
//    T05  Buat file -> tulis -> tutup -> baca ulang -> bandingkan isi
//    T07  Penghitung boot di /RETROPHONE/TEST/boot.txt bertambah setiap reboot
//    T08  Pesan jelas saat kartu tidak ada / file tidak ditemukan;
//         firmware mencoba mount ulang tiap 3 detik.
//  Perintah Serial: 't' = ulangi T05, 'm' = mount ulang, 'l' = daftar file.
// =============================================================================
#include <Arduino.h>
#include "config.h"
#include "hardware/microsd.h"

static const char* kDir = "/RETROPHONE/TEST";
static const char* kFileRW = "/RETROPHONE/TEST/t05.txt";
static const char* kFileBoot = "/RETROPHONE/TEST/boot.txt";

static bool ensureDir(fs::FS& fs, const char* path) {
  // Membuat setiap tingkat folder.
  String p;
  String full(path);
  int start = 1;
  while (true) {
    int slash = full.indexOf('/', start);
    p = slash < 0 ? full : full.substring(0, slash);
    if (!fs.exists(p) && !fs.mkdir(p)) {
      Serial.printf("  [ERR] mkdir %s gagal\n", p.c_str());
      return false;
    }
    if (slash < 0) break;
    start = slash + 1;
  }
  return true;
}

static void testMount() {
  Serial.println(F("--- T04: Mount MicroSD ---"));
  uint32_t t0 = millis();
  bool ok = microsd::isMounted() ? true : microsd::begin();
  Serial.printf("  Mount     : %s (%lu ms)\n", ok ? "OK" : "GAGAL", (unsigned long)(millis() - t0));
  Serial.printf("  Status    : %s\n", microsd::statusText());
  if (!ok) return;
  Serial.printf("  Tipe      : %s\n", microsd::cardTypeText());
  Serial.printf("  Kapasitas : %.2f GB (kartu)\n", microsd::cardSizeBytes() / 1e9);
  Serial.printf("  FS total  : %.2f GB, terpakai %.2f MB\n", microsd::totalBytes() / 1e9,
                microsd::usedBytes() / 1e6);
}

static bool testReadWrite() {
  Serial.println(F("--- T05: Baca-tulis file ---"));
  if (!microsd::isMounted()) { Serial.println(F("  Lewati: kartu tidak siap")); return false; }
  fs::FS& fs = microsd::fs();
  if (!ensureDir(fs, kDir)) return false;

  // Buat isi uji: 4 KB pola yang bisa diverifikasi.
  const size_t N = 4096;
  static uint8_t wbuf[N], rbuf[N];
  uint32_t seed = esp_random();
  for (size_t i = 0; i < N; i++) wbuf[i] = (uint8_t)((seed >> (i % 24)) + i * 31);

  uint32_t t0 = millis();
  File f = fs.open(kFileRW, FILE_WRITE);
  if (!f) { Serial.println(F("  [ERR] open untuk tulis gagal")); return false; }
  size_t w = f.write(wbuf, N);
  f.close();
  uint32_t tw = millis() - t0;
  if (w != N) { Serial.printf("  [ERR] tulis %u/%u byte\n", (unsigned)w, (unsigned)N); return false; }

  t0 = millis();
  f = fs.open(kFileRW, FILE_READ);
  if (!f) { Serial.println(F("  [ERR] open untuk baca gagal")); return false; }
  size_t sz = f.size();
  size_t r = f.read(rbuf, N);
  f.close();
  uint32_t tr = millis() - t0;

  bool match = (sz == N) && (r == N) && memcmp(wbuf, rbuf, N) == 0;
  Serial.printf("  Tulis %u B: %lu ms | Baca %u B: %lu ms | ukuran file %u\n", (unsigned)w,
                (unsigned long)tw, (unsigned)r, (unsigned long)tr, (unsigned)sz);
  Serial.printf("  Isi cocok : %s\n", match ? "LULUS" : "GAGAL");
  return match;
}

static void testBootCounter() {
  Serial.println(F("--- T07: Persistensi setelah reboot ---"));
  if (!microsd::isMounted()) { Serial.println(F("  Lewati: kartu tidak siap")); return; }
  fs::FS& fs = microsd::fs();
  ensureDir(fs, kDir);
  uint32_t count = 0;
  File f = fs.open(kFileBoot, FILE_READ);
  if (f) {
    count = f.readString().toInt();
    f.close();
    Serial.printf("  boot.txt ditemukan, nilai sebelumnya = %lu\n", (unsigned long)count);
  } else {
    Serial.println(F("  boot.txt belum ada (boot pertama dengan kartu ini)"));
  }
  count++;
  f = fs.open(kFileBoot, FILE_WRITE);
  if (!f || f.print(count) == 0) {
    Serial.println(F("  [ERR] gagal menulis boot.txt"));
  } else {
    Serial.printf("  boot.txt sekarang = %lu  -> tekan RESET, nilai harus menjadi %lu\n",
                  (unsigned long)count, (unsigned long)count + 1);
  }
  if (f) f.close();
}

static void testMissingFile() {
  Serial.println(F("--- T08: Penanganan file tidak ada ---"));
  if (!microsd::isMounted()) return;
  File f = microsd::fs().open("/RETROPHONE/TEST/tidak_ada.json", FILE_READ);
  if (!f) Serial.println(F("  OK: open file yang tidak ada mengembalikan error (tidak crash)"));
  else { Serial.println(F("  ANEH: file seharusnya tidak ada")); f.close(); }
}

static void listDir(const char* path, int depth = 0) {
  File dir = microsd::fs().open(path);
  if (!dir || !dir.isDirectory()) { Serial.printf("  (tidak bisa membuka %s)\n", path); return; }
  File e;
  while ((e = dir.openNextFile())) {
    Serial.printf("  %*s%s%s  %u B\n", depth * 2, "", e.name(), e.isDirectory() ? "/" : "",
                  (unsigned)e.size());
    if (e.isDirectory() && depth < 3) {
      String sub = String(path) + (strcmp(path, "/") ? "/" : "") + e.name();
      listDir(sub.c_str(), depth + 1);
    }
    e.close();
  }
  dir.close();
}

// Hanya-baca: cetak isi file data aplikasi (verifikasi format Bab 6.3).
static void dumpFile(const char* path) {
  Serial.printf("--- %s ---\n", path);
  File f = microsd::fs().open(path, FILE_READ);
  if (!f) { Serial.println(F("(tidak ada)")); return; }
  Serial.printf("(%u byte)\n", (unsigned)f.size());
  while (f.available()) Serial.write(f.read());
  Serial.println();
  f.close();
}

static void dumpAppData() {
  dumpFile("/RETROPHONE/APPS/TASKS/tasks.json");
  dumpFile("/RETROPHONE/APPS/TASKS/categories.json");
  dumpFile("/RETROPHONE/APPS/NOTES/notes.json");
  dumpFile("/RETROPHONE/APPS/CALENDAR/events.json");
  dumpFile("/RETROPHONE/SYSTEM/settings.json");
  Serial.println(F("--- pohon /RETROPHONE ---"));
  listDir("/RETROPHONE");
}

static void runAll() {
  testMount();
  if (!microsd::isMounted()) {
    Serial.println(F("  [T08] Kartu tidak tersedia. Pasang kartu FAT32; mencoba ulang tiap 3 detik..."));
    return;
  }
  testReadWrite();
  testBootCounter();
  testMissingFile();
  dumpAppData();
}

void setup() {
  Serial.begin(LOG_BAUD);
  delay(1500);
  Serial.println(F("\n=========== T04/T05/T07/T08: MICROSD TEST ==========="));
  Serial.printf("SD SPI: SCK %d MOSI %d MISO %d CS %d @ %lu MHz (%s)\n", PIN_SD_SCK, PIN_SD_MOSI,
                PIN_SD_MISO, PIN_SD_CS, (unsigned long)(SD_SPI_FREQ_HZ / 1000000),
                TFT_HAS_CS ? "bus bersama SPI2" : "bus SPI3 terpisah");
  runAll();
  Serial.println(F("Perintah: t = ulang T05, m = mount ulang, l = daftar file"));
}

void loop() {
  static uint32_t lastRetry = 0;
  if (!microsd::isMounted() && millis() - lastRetry > 3000) {
    lastRetry = millis();
    if (microsd::remount()) {
      Serial.println(F("[T08] Kartu terdeteksi, menjalankan ulang pengujian."));
      runAll();
    } else {
      Serial.printf("[T08] %s\n", microsd::statusText());
    }
  }
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 't') testReadWrite();
    if (c == 'm') { microsd::remount(); testMount(); }
    if (c == 'l' && microsd::isMounted()) { Serial.println(F("Isi kartu:")); listDir("/"); }
  }
  delay(5);
}
