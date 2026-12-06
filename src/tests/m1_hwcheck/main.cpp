// =============================================================================
//  Tahap 1 — Persiapan / T01 Boot ESP32-S3
//  - Menampilkan info chip, Flash, PSRAM (verifikasi varian N16R8)
//  - Menetapkan CS perangkat SPI ke HIGH (tidak aktif)
//  - Memantau level kelima pin joystick (INPUT_PULLUP) dan mencatat perubahan
//    -> membantu memastikan joystick bertipe 5 sakelar digital (R-03)
//  Display dan MicroSD TIDAK diinisialisasi pada tahap ini.
// =============================================================================
#include <Arduino.h>
#include <esp_chip_info.h>
#include <esp_flash.h>
#include <esp_system.h>
#include "config.h"

static const struct { const char* name; int pin; } kJoy[] = {
  {"UP", PIN_JOY_UP}, {"DOWN", PIN_JOY_DOWN}, {"LEFT", PIN_JOY_LEFT},
  {"RIGHT", PIN_JOY_RIGHT}, {"CENTER", PIN_JOY_CENTER},
};
static int lastLevel[5];
static uint32_t changeCount[5];

static const char* resetReasonStr(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON:  return "POWERON";
    case ESP_RST_SW:       return "SOFTWARE";
    case ESP_RST_PANIC:    return "PANIC";
    case ESP_RST_INT_WDT:  return "INT_WDT";
    case ESP_RST_TASK_WDT: return "TASK_WDT";
    case ESP_RST_WDT:      return "WDT";
    case ESP_RST_BROWNOUT: return "BROWNOUT";
    case ESP_RST_EXT:      return "EXTERNAL";
    case ESP_RST_DEEPSLEEP:return "DEEPSLEEP";
    default:               return "OTHER";
  }
}

static void printChipInfo() {
  esp_chip_info_t info;
  esp_chip_info(&info);
  uint32_t flashSize = 0;
  esp_flash_get_size(NULL, &flashSize);

  Serial.println();
  Serial.println(F("=========== T01: BOOT / HARDWARE CHECK ==========="));
  Serial.printf("Firmware      : %s %s (m1_hwcheck)\n", FW_NAME, FW_VERSION);
  Serial.printf("Chip model    : %s rev %d.%d\n", ESP.getChipModel(),
                info.revision / 100, info.revision % 100);
  Serial.printf("CPU cores     : %d @ %lu MHz\n", info.cores, (unsigned long)ESP.getCpuFreqMHz());
  Serial.printf("Reset reason  : %s\n", resetReasonStr(esp_reset_reason()));
  Serial.printf("Flash size    : %lu MB\n", (unsigned long)(flashSize / (1024 * 1024)));
  Serial.printf("PSRAM found   : %s\n", psramFound() ? "YA" : "TIDAK");
  Serial.printf("PSRAM size    : %lu KB (free %lu KB)\n",
                (unsigned long)(ESP.getPsramSize() / 1024), (unsigned long)(ESP.getFreePsram() / 1024));
  Serial.printf("Heap internal : %lu KB free\n", (unsigned long)(ESP.getFreeHeap() / 1024));
  Serial.printf("MAC           : %012llX\n", ESP.getEfuseMac());

  bool flashOk = flashSize >= 16UL * 1024 * 1024;
  bool psramOk = ESP.getPsramSize() >= 7UL * 1024 * 1024;  // 8 MB, sebagian dipakai sistem
  Serial.println(F("--------------------------------------------------"));
  Serial.printf("Cek N16 (Flash >= 16 MB) : %s\n", flashOk ? "LULUS" : "GAGAL");
  Serial.printf("Cek R8  (PSRAM ~ 8 MB)   : %s\n", psramOk ? "LULUS" : "GAGAL");
  if (!psramOk) {
    Serial.println(F("  -> PSRAM tidak terdeteksi/kurang. Periksa label modul (N16R8) dan"));
    Serial.println(F("     setting memory_type=qio_opi di platformio.ini."));
  }
}

void setup() {
  Serial.begin(LOG_BAUD);
  delay(1500);  // beri waktu Serial Monitor tersambung

  // CS perangkat SPI ke HIGH agar tidak ada perangkat yang aktif tanpa sengaja.
  pinMode(PIN_SD_CS, OUTPUT);
  digitalWrite(PIN_SD_CS, HIGH);
#if TFT_HAS_CS
  pinMode(PIN_TFT_CS, OUTPUT);
  digitalWrite(PIN_TFT_CS, HIGH);
#endif
  // Backlight dimatikan pada tahap ini.
  pinMode(PIN_TFT_BL, OUTPUT);
  digitalWrite(PIN_TFT_BL, TFT_BL_INVERT ? HIGH : LOW);

  printChipInfo();

  Serial.println(F("--------------------------------------------------"));
  Serial.println(F("Level awal pin joystick (harus HIGH = 1 saat tidak ditekan):"));
  bool allHigh = true;
  for (int i = 0; i < 5; i++) {
    pinMode(kJoy[i].pin, INPUT_PULLUP);
  }
  delay(10);
  for (int i = 0; i < 5; i++) {
    lastLevel[i] = digitalRead(kJoy[i].pin);
    if (!lastLevel[i]) allHigh = false;
    Serial.printf("  %-6s GPIO%-2d = %d\n", kJoy[i].name, kJoy[i].pin, lastLevel[i]);
  }
  Serial.printf("Semua idle HIGH : %s\n", allHigh ? "LULUS" : "GAGAL (cek wiring / tipe joystick)");
  Serial.println(F("Tekan tiap arah joystick satu per satu. Setiap perubahan level dicatat."));
  Serial.println(F("Jika satu arah menggerakkan lebih dari satu pin, atau tidak ada pin"));
  Serial.println(F("yang berubah, kemungkinan joystick bertipe analog (resistor ladder)."));
  Serial.println(F("=================================================="));
}

void loop() {
  static uint32_t lastSummary = 0;
  for (int i = 0; i < 5; i++) {
    int lv = digitalRead(kJoy[i].pin);
    if (lv != lastLevel[i]) {
      lastLevel[i] = lv;
      changeCount[i]++;
      Serial.printf("[%8lu ms] %-6s GPIO%-2d -> %s\n", (unsigned long)millis(), kJoy[i].name,
                    kJoy[i].pin, lv ? "LEPAS (HIGH)" : "TEKAN (LOW)");
    }
  }
  if (millis() - lastSummary >= 10000) {
    lastSummary = millis();
    Serial.printf("[ringkasan] uptime %lus | perubahan U%lu D%lu L%lu R%lu C%lu | heap %lu KB\n",
                  (unsigned long)(millis() / 1000), (unsigned long)changeCount[0],
                  (unsigned long)changeCount[1], (unsigned long)changeCount[2],
                  (unsigned long)changeCount[3], (unsigned long)changeCount[4],
                  (unsigned long)(ESP.getFreeHeap() / 1024));
  }
  delay(1);
}
