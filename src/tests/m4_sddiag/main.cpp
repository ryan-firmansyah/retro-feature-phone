// Diagnostik MicroSD level rendah (tanpa library SD): cek level MISO dan respons CMD0/CMD8 mentah.
#include <Arduino.h>
#include <SPI.h>
#include "config.h"

static SPIClass spi(HSPI);

static void probeMiso(const char* label, bool csLow) {
  digitalWrite(PIN_SD_CS, csLow ? LOW : HIGH);
  delay(5);
  pinMode(PIN_SD_MISO, INPUT_PULLUP);   delay(5); int up = digitalRead(PIN_SD_MISO);
  pinMode(PIN_SD_MISO, INPUT_PULLDOWN); delay(5); int dn = digitalRead(PIN_SD_MISO);
  pinMode(PIN_SD_MISO, INPUT);
  Serial.printf("  MISO %-8s: pullup->%d pulldown->%d  %s\n", label, up, dn,
                (up == dn) ? (up ? "(DIPAKSA HIGH oleh perangkat)" : "(DIPAKSA LOW oleh perangkat)")
                           : "(mengambang / tidak ada yang menggerakkan)");
}

static uint8_t sendCmd(uint8_t cmd, uint32_t arg, uint8_t crc, uint8_t* tail = nullptr) {
  spi.transfer(0xFF);
  spi.transfer(0x40 | cmd);
  spi.transfer(arg >> 24); spi.transfer(arg >> 16); spi.transfer(arg >> 8); spi.transfer(arg);
  spi.transfer(crc);
  uint8_t r = 0xFF;
  for (int i = 0; i < 16; i++) { r = spi.transfer(0xFF); if (!(r & 0x80)) break; }
  if (tail) for (int i = 0; i < 4; i++) tail[i] = spi.transfer(0xFF);
  return r;
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n=== DIAG MICROSD LEVEL RENDAH ===");
  pinMode(PIN_SD_CS, OUTPUT);
  Serial.println("[1] Level MISO dengan pull-up/pull-down internal");
  probeMiso("CS=HIGH", false);
  probeMiso("CS=LOW", true);
  digitalWrite(PIN_SD_CS, HIGH);

  spi.begin(PIN_SD_SCK, PIN_SD_MISO, PIN_SD_MOSI, PIN_SD_CS);
}

void loop() {
  static const uint32_t freqs[] = {100000, 400000};
  for (uint32_t f : freqs) {
    Serial.printf("[2] CMD0/CMD8 mentah @ %u Hz\n", (unsigned)f);
    spi.beginTransaction(SPISettings(f, MSBFIRST, SPI_MODE0));
    digitalWrite(PIN_SD_CS, HIGH);
    for (int i = 0; i < 20; i++) spi.transfer(0xFF);   // >=74 clock
    digitalWrite(PIN_SD_CS, LOW);
    delay(1);
    uint8_t idle[8];
    for (int i = 0; i < 8; i++) idle[i] = spi.transfer(0xFF);
    Serial.printf("  byte MISO saat idle (CS=LOW): %02X %02X %02X %02X %02X %02X %02X %02X\n",
                  idle[0], idle[1], idle[2], idle[3], idle[4], idle[5], idle[6], idle[7]);
    uint8_t r0 = sendCmd(0, 0, 0x95);
    Serial.printf("  CMD0 -> R1 = 0x%02X %s\n", r0, r0 == 0x01 ? "(OK: kartu masuk idle)" :
                  r0 == 0xFF ? "(tidak ada respons: MISO tetap HIGH)" :
                  r0 == 0x00 ? "(MISO tetap LOW)" : "");
    uint8_t t[4] = {0};
    uint8_t r8 = sendCmd(8, 0x1AA, 0x87, t);
    Serial.printf("  CMD8 -> R1 = 0x%02X, echo = %02X %02X %02X %02X\n", r8, t[0], t[1], t[2], t[3]);
    // ACMD41 (HCS) sampai 5 detik
    uint32_t t0 = millis(); uint8_t r41 = 0xFF; int tries = 0;
    while (millis() - t0 < 5000) {
      sendCmd(55, 0, 0x65);
      r41 = sendCmd(41, 0x40000000, 0x77);
      tries++;
      if (r41 == 0x00) break;
      delay(10);
    }
    Serial.printf("  ACMD41 -> R1 = 0x%02X setelah %d percobaan, %lu ms %s\n", r41, tries,
                  (unsigned long)(millis() - t0), r41 == 0 ? "(KARTU SIAP)" : "(masih busy / gagal)");
    if (r41 == 0) {
      uint8_t o[4] = {0};
      uint8_t r58 = sendCmd(58, 0, 0xFD, o);
      Serial.printf("  CMD58 OCR: R1=0x%02X OCR=%02X%02X%02X%02X\n", r58, o[0], o[1], o[2], o[3]);
    }
    digitalWrite(PIN_SD_CS, HIGH);
    spi.transfer(0xFF);
    spi.endTransaction();
  }
  Serial.println("--");
  delay(4000);
}
