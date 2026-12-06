// =============================================================================
//  Tahap 2 — Display test / T02
//  Urutan halaman (berganti otomatis tiap 4 detik, berulang):
//    1. Warna penuh: MERAH, HIJAU, BIRU, PUTIH, HITAM  -> cek urutan RGB & inversi
//    2. Bar warna palet UI + teks                        -> cek warna & keterbacaan
//    3. Pola orientasi (panah ATAS, label sudut, bingkai) -> cek rotasi & offset
//    4. Fade backlight 0 -> 255 -> 0                     -> cek kontrol BL
//    5. Benchmark isi layar penuh                         -> FPS dicatat di Serial
//  Interpretasi hasil: lihat docs/TESTING.md bagian T02.
// =============================================================================
#include <Arduino.h>
#include "config.h"
#include "hardware/display.h"

static RetroLGFX* lcd;

static uint16_t rgb(uint32_t hex) {
  return lgfx::color565((hex >> 16) & 0xFF, (hex >> 8) & 0xFF, hex & 0xFF);
}

static void pageSolidColors() {
  struct { const char* name; uint16_t c; } colors[] = {
    {"MERAH", TFT_RED}, {"HIJAU", TFT_GREEN}, {"BIRU", TFT_BLUE},
    {"PUTIH", TFT_WHITE}, {"HITAM", TFT_BLACK},
  };
  for (auto& c : colors) {
    lcd->fillScreen(c.c);
    lcd->setTextColor(c.c == TFT_WHITE ? TFT_BLACK : TFT_WHITE);
    lcd->setTextDatum(textdatum_t::middle_center);
    lcd->setFont(&fonts::FreeSansBold12pt7b);
    lcd->drawString(c.name, TFT_WIDTH / 2, TFT_HEIGHT / 2);
    Serial.printf("[T02] Layar penuh: %s\n", c.name);
    delay(800);
  }
}

static void pagePalette() {
  struct { const char* name; uint32_t hex; } pal[] = {
    {"Background #101820", 0x101820}, {"Surface #1D2A35", 0x1D2A35},
    {"Accent #45D6C5", 0x45D6C5},     {"Text #F2F0E6", 0xF2F0E6},
    {"Warning #E6B84A", 0xE6B84A},    {"Danger #E05A5A", 0xE05A5A},
    {"Success #62C58A", 0x62C58A},
  };
  lcd->fillScreen(rgb(0x101820));
  lcd->setFont(&fonts::Font2);
  lcd->setTextDatum(textdatum_t::middle_left);
  int h = TFT_HEIGHT / 7;
  for (int i = 0; i < 7; i++) {
    int y = i * h;
    lcd->fillRect(0, y, 70, h - 2, rgb(pal[i].hex));
    lcd->setTextColor(rgb(0xF2F0E6), rgb(0x101820));
    lcd->drawString(pal[i].name, 76, y + h / 2);
  }
  Serial.println(F("[T02] Palet UI ditampilkan"));
}

static void pageOrientation() {
  lcd->fillScreen(TFT_BLACK);
  lcd->drawRect(0, 0, TFT_WIDTH, TFT_HEIGHT, TFT_WHITE);       // bingkai 1 px di tepi
  lcd->drawRect(2, 2, TFT_WIDTH - 4, TFT_HEIGHT - 4, TFT_DARKGREY);
  // Panah ke atas
  lcd->fillTriangle(120, 30, 95, 70, 145, 70, TFT_YELLOW);
  lcd->fillRect(112, 70, 16, 40, TFT_YELLOW);
  lcd->setFont(&fonts::Font2);
  lcd->setTextColor(TFT_WHITE);
  lcd->setTextDatum(textdatum_t::top_left);
  lcd->drawString("KIRI-ATAS", 6, 6);
  lcd->setTextDatum(textdatum_t::top_right);
  lcd->drawString("KANAN-ATAS", TFT_WIDTH - 6, 6);
  lcd->setTextDatum(textdatum_t::bottom_left);
  lcd->drawString("KIRI-BAWAH", 6, TFT_HEIGHT - 6);
  lcd->setTextDatum(textdatum_t::bottom_right);
  lcd->drawString("KANAN-BAWAH", TFT_WIDTH - 6, TFT_HEIGHT - 6);
  lcd->setTextDatum(textdatum_t::middle_center);
  lcd->setFont(&fonts::FreeSansBold9pt7b);
  lcd->drawString("ATAS", 120, 130);
  lcd->setFont(&fonts::Font2);
  lcd->drawString("Bingkai putih harus utuh", 120, 165);
  lcd->drawString("di keempat sisi", 120, 183);
  Serial.println(F("[T02] Pola orientasi ditampilkan"));
}

static void pageBacklight() {
  lcd->fillScreen(TFT_WHITE);
  lcd->setTextColor(TFT_BLACK);
  lcd->setTextDatum(textdatum_t::middle_center);
  lcd->setFont(&fonts::FreeSansBold9pt7b);
  lcd->drawString("Uji backlight", 120, 120);
  Serial.println(F("[T02] Fade backlight 255 -> 0 -> 255"));
  for (int b = 255; b >= 0; b -= 5) { display::setBrightness(b); delay(15); }
  delay(300);
  for (int b = 0; b <= 255; b += 5) { display::setBrightness(b); delay(15); }
  display::setBrightness(200);
}

static void pageBenchmark() {
  const int frames = 30;
  uint32_t t0 = millis();
  for (int i = 0; i < frames; i++) {
    lcd->fillScreen(i & 1 ? rgb(0x1D2A35) : rgb(0x45D6C5));
  }
  uint32_t dt = millis() - t0;
  float fps = dt ? frames * 1000.0f / dt : 0;
  lcd->fillScreen(rgb(0x101820));
  lcd->setTextColor(rgb(0xF2F0E6));
  lcd->setTextDatum(textdatum_t::middle_center);
  lcd->setFont(&fonts::FreeSansBold9pt7b);
  char buf[48];
  snprintf(buf, sizeof(buf), "Fill: %.1f FPS", fps);
  lcd->drawString(buf, 120, 110);
  lcd->setFont(&fonts::Font2);
  snprintf(buf, sizeof(buf), "SPI %lu MHz", (unsigned long)(TFT_SPI_FREQ_HZ / 1000000));
  lcd->drawString(buf, 120, 140);
  Serial.printf("[T02] Benchmark: %d frame penuh dalam %lu ms = %.1f FPS (SPI %lu MHz)\n",
                frames, (unsigned long)dt, fps, (unsigned long)(TFT_SPI_FREQ_HZ / 1000000));
}

void setup() {
  Serial.begin(LOG_BAUD);
  delay(1500);
  Serial.println(F("\n=========== T02: DISPLAY TEST ==========="));
  Serial.printf("ST7789 %dx%d | SCK %d MOSI %d DC %d RST %d BL %d CS %d | mode %d | %lu MHz\n",
                TFT_WIDTH, TFT_HEIGHT, PIN_TFT_SCK, PIN_TFT_MOSI, PIN_TFT_DC, PIN_TFT_RST,
                PIN_TFT_BL, PIN_TFT_CS, TFT_SPI_MODE, (unsigned long)(TFT_SPI_FREQ_HZ / 1000000));

  // MicroSD tidak dipakai di tes ini, pastikan CS-nya tidak aktif.
  pinMode(PIN_SD_CS, OUTPUT);
  digitalWrite(PIN_SD_CS, HIGH);

  uint32_t t0 = millis();
  bool ok = display::begin();
  Serial.printf("display::begin() = %s (%lu ms)\n", ok ? "OK" : "GAGAL", (unsigned long)(millis() - t0));
  lcd = &display::lcd();
}

void loop() {
  static uint8_t page = 0;
  switch (page) {
    case 0: pageSolidColors(); break;
    case 1: pagePalette(); break;
    case 2: pageOrientation(); break;
    case 3: pageBacklight(); break;
    case 4: pageBenchmark(); break;
  }
  page = (page + 1) % 5;
  delay(page == 1 ? 200 : 4000);
}
