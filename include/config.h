// =============================================================================
//  Retro Feature Phone — Prototype V1.1
//  Konfigurasi pin & parameter hardware (sumber: Laporan V1.1, Bab 5 & Lampiran A)
//
//  Perubahan dari dokumen (disetujui 2026-12-06, lihat docs/DEVLOG.md D-07):
//    Modul ST7789 yang dipakai TIDAK punya pin CS (modul 7 pin). Display tanpa
//    CS tidak dapat berbagi bus SPI dengan MicroSD, sehingga:
//      - Display tetap di SPI2/FSPI : SCK 12, MOSI 11 (tanpa CS, SPI mode 3)
//      - MicroSD pindah ke SPI3     : SCK 17, MOSI 18, MISO 13, CS 14
//    GPIO 10 menjadi tidak terpakai.
//
//  Set TFT_HAS_CS = 1 bila kelak memakai modul ST7789 dengan pin CS; seluruh
//  pin kembali ke rancangan dokumen (SPI bersama, CS display GPIO 10).
// =============================================================================
#pragma once

#define TFT_HAS_CS  0

// ---- ST7789 240x240 (SPI2 / FSPI, pin IO_MUX native) -------------------------
#define PIN_TFT_SCK     12   // FSPICLK
#define PIN_TFT_MOSI    11   // FSPID
#define PIN_TFT_DC       9
#define PIN_TFT_RST      8
#define PIN_TFT_BL       7   // Backlight PWM. Verifikasi rangkaian BL modul (R-04)
#if TFT_HAS_CS
  #define PIN_TFT_CS    10
  #define TFT_SPI_MODE   0
#else
  #define PIN_TFT_CS    -1   // CS modul terikat ke GND di dalam modul
  #define TFT_SPI_MODE   3   // Modul tanpa CS umumnya butuh SPI mode 3
#endif

#define TFT_WIDTH       240
#define TFT_HEIGHT      240
#define TFT_SPI_FREQ_HZ 40000000UL  // Turunkan ke 20 MHz bila kabel panjang/gambar rusak
#define TFT_INVERT      true        // Panel IPS ST7789 umumnya butuh inversi warna
#define TFT_ROTATION    0
#define TFT_BL_INVERT   false       // true bila backlight aktif-LOW

// ---- MicroSD ----------------------------------------------------------------
#if TFT_HAS_CS
  #define PIN_SD_SCK    12   // Bus bersama dengan display
  #define PIN_SD_MOSI   11
#else
  #define PIN_SD_SCK    17   // SPI3 terpisah (D-07)
  #define PIN_SD_MOSI   18
#endif
#define PIN_SD_MISO     13
#define PIN_SD_CS       14
#define SD_SPI_FREQ_HZ  10000000UL   // 10 MHz untuk uji awal (Bab 5.1)

// ---- Joystick 5-way (aktif-LOW, INPUT_PULLUP) -------------------------------
#define PIN_JOY_UP       4
#define PIN_JOY_DOWN     5
#define PIN_JOY_LEFT     6
#define PIN_JOY_RIGHT   15
#define PIN_JOY_CENTER  16

#define JOY_DEBOUNCE_MS     25
#define JOY_LONGPRESS_MS   700   // Tekan lama CENTER = BACK
#define JOY_REPEAT_DELAY_MS 450  // Auto-repeat arah setelah ditahan
#define JOY_REPEAT_RATE_MS  130

// ---- Serial log ---------------------------------------------------------------
#define LOG_BAUD    115200

// ---- Versi firmware -------------------------------------------------------------
#define FW_NAME     "RetroPhone"
#define FW_VERSION  "1.1.0-dev"
