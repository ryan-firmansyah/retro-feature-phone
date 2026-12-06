// =============================================================================
//  Tahap 5 — Integrasi / T06
//  Display, MicroSD, dan joystick berjalan bersamaan:
//    - Animasi bar bergerak terus di display (deteksi macet/gambar rusak)
//    - Siklus tulis -> baca -> verifikasi file 1 KB di SD tiap 250 ms
//    - Event joystick ditampilkan di layar
//  Kriteria: animasi tetap mulus, tidak ada piksel rusak, counter GAGAL = 0
//  selama minimal 10 menit. Statistik juga dikirim ke Serial tiap 10 detik.
// =============================================================================
#include <Arduino.h>
#include "config.h"
#include "hardware/display.h"
#include "hardware/joystick.h"
#include "hardware/microsd.h"

static RetroLGFX* lcd;
static LGFX_Sprite bar;  // sprite kecil agar animasi tanpa kedip

static uint32_t sdOk = 0, sdFail = 0, frames = 0;
static uint32_t sdWorstMs = 0;
static char lastKey[24] = "-";

static const uint16_t BG = lgfx::color565(0x10, 0x18, 0x20);
static const uint16_t SURF = lgfx::color565(0x1D, 0x2A, 0x35);
static const uint16_t ACC = lgfx::color565(0x45, 0xD6, 0xC5);
static const uint16_t TXT = lgfx::color565(0xF2, 0xF0, 0xE6);
static const uint16_t BAD = lgfx::color565(0xE0, 0x5A, 0x5A);
static const uint16_t GOOD = lgfx::color565(0x62, 0xC5, 0x8A);

static bool sdCycle() {
  if (!microsd::isMounted()) return false;
  static uint8_t wbuf[1024], rbuf[1024];
  uint32_t seed = esp_random();
  for (int i = 0; i < 1024; i++) wbuf[i] = (uint8_t)(seed + i * 7);
  uint32_t t0 = millis();
  fs::FS& fs = microsd::fs();
  File f = fs.open("/RETROPHONE/TEST/t06.bin", FILE_WRITE);
  if (!f) return false;
  size_t w = f.write(wbuf, sizeof(wbuf));
  f.close();
  f = fs.open("/RETROPHONE/TEST/t06.bin", FILE_READ);
  if (!f) return false;
  size_t r = f.read(rbuf, sizeof(rbuf));
  f.close();
  uint32_t dt = millis() - t0;
  if (dt > sdWorstMs) sdWorstMs = dt;
  return w == sizeof(wbuf) && r == sizeof(rbuf) && memcmp(wbuf, rbuf, sizeof(wbuf)) == 0;
}

static void drawStatic() {
  lcd->fillScreen(BG);
  lcd->fillRect(0, 0, TFT_WIDTH, 28, SURF);
  lcd->setFont(&fonts::FreeSansBold9pt7b);
  lcd->setTextColor(ACC, SURF);
  lcd->setTextDatum(textdatum_t::middle_center);
  lcd->drawString("T06 INTEGRASI", 120, 14);
}

static void drawStats() {
  char buf[48];
  lcd->setFont(&fonts::Font2);
  lcd->setTextDatum(textdatum_t::top_left);
  lcd->setTextColor(TXT, BG);
  snprintf(buf, sizeof(buf), "SD : %-28s", microsd::isMounted() ? microsd::cardTypeText() : "TIDAK ADA");
  lcd->drawString(buf, 10, 80);
  lcd->setTextColor(GOOD, BG);
  snprintf(buf, sizeof(buf), "OK   : %-10lu", (unsigned long)sdOk);
  lcd->drawString(buf, 10, 100);
  lcd->setTextColor(sdFail ? BAD : TXT, BG);
  snprintf(buf, sizeof(buf), "GAGAL: %-10lu", (unsigned long)sdFail);
  lcd->drawString(buf, 10, 120);
  lcd->setTextColor(TXT, BG);
  snprintf(buf, sizeof(buf), "SD terlama: %lu ms   ", (unsigned long)sdWorstMs);
  lcd->drawString(buf, 10, 140);
  snprintf(buf, sizeof(buf), "Frame: %-10lu", (unsigned long)frames);
  lcd->drawString(buf, 10, 160);
  snprintf(buf, sizeof(buf), "Joystick: %-14s", lastKey);
  lcd->drawString(buf, 10, 180);
  snprintf(buf, sizeof(buf), "Uptime: %lus     ", (unsigned long)(millis() / 1000));
  lcd->drawString(buf, 10, 200);
}

static void drawBar() {
  static int x = 0;
  bar.fillSprite(BG);
  bar.fillRoundRect(x, 4, 40, 16, 4, ACC);
  bar.pushSprite(lcd, 0, 44);  // sprite tidak punya induk: tujuan harus eksplisit
  x = (x + 4) % (TFT_WIDTH - 40);
  frames++;
}

void setup() {
  Serial.begin(LOG_BAUD);
  delay(1500);
  Serial.println(F("\n=========== T06: INTEGRASI DISPLAY + SD ==========="));
  pinMode(PIN_SD_CS, OUTPUT);
  digitalWrite(PIN_SD_CS, HIGH);  // CS SD HIGH sebelum display diinisialisasi

  bool dispOk = display::begin();
  Serial.printf("Display: %s\n", dispOk ? "OK" : "GAGAL");
  lcd = &display::lcd();
  bar.setColorDepth(16);
  bar.createSprite(TFT_WIDTH, 24);

  bool sdOkInit = microsd::begin();
  Serial.printf("MicroSD: %s (%s)\n", sdOkInit ? "OK" : "GAGAL", microsd::statusText());
  if (sdOkInit) {
    fs::FS& fs = microsd::fs();
    if (!fs.exists("/RETROPHONE")) fs.mkdir("/RETROPHONE");
    if (!fs.exists("/RETROPHONE/TEST")) fs.mkdir("/RETROPHONE/TEST");
  }
  joystick::begin();
  drawStatic();
}

void loop() {
  static uint32_t lastSd = 0, lastStats = 0, lastLog = 0, lastRetry = 0, lastFrame = 0;
  uint32_t now = millis();

  joystick::update();
  joystick::Event ev;
  while (joystick::poll(ev)) {
    snprintf(lastKey, sizeof(lastKey), "%s %s", joystick::keyName(ev.key), joystick::typeName(ev.type));
  }

  if (now - lastFrame >= 20) { lastFrame = now; drawBar(); }

  if (now - lastSd >= 250) {
    lastSd = now;
    if (microsd::isMounted()) {
      if (sdCycle()) sdOk++;
      else {
        sdFail++;
        Serial.printf("[T06] SD GAGAL pada siklus ke-%lu\n", (unsigned long)(sdOk + sdFail));
      }
    } else if (now - lastRetry > 3000) {
      lastRetry = now;
      microsd::remount();
    }
  }

  if (now - lastStats >= 200) { lastStats = now; drawStats(); }

  if (now - lastLog >= 10000) {
    lastLog = now;
    Serial.printf("[T06] uptime %lus | SD ok %lu gagal %lu | terlama %lu ms | frame %lu (%.1f fps)\n",
                  (unsigned long)(now / 1000), (unsigned long)sdOk, (unsigned long)sdFail,
                  (unsigned long)sdWorstMs, (unsigned long)frames, frames * 1000.0f / now);
  }
}
