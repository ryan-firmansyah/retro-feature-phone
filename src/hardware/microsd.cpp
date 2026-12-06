#include "microsd.h"
#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include "config.h"

namespace microsd {

#if TFT_HAS_CS
// Bus bersama dengan display (SPI2/FSPI), CS terpisah.
static SPIClass s_spi(FSPI);
#else
// Bus terpisah SPI3 (DEVLOG D-07).
static SPIClass s_spi(HSPI);
#endif

static bool s_busStarted = false;
static Status s_status = Status::NotStarted;

static bool mountInternal() {
  digitalWrite(PIN_SD_CS, HIGH);
  // Catatan: library SD tidak membedakan "tidak ada kartu" dan "filesystem
  // rusak" saat begin() gagal — keduanya dilaporkan sebagai NoCard.
  if (!SD.begin(PIN_SD_CS, s_spi, SD_SPI_FREQ_HZ, "/sd", 5, false)) {
    s_status = Status::NoCard;
    return false;
  }
  if (SD.cardType() == CARD_NONE || SD.totalBytes() == 0) {
    s_status = Status::MountFailed;
    SD.end();
    return false;
  }
  s_status = Status::Mounted;
  return true;
}

// Cek kartu hidup: baca sektor 0 (MBR/boot sector) dan periksa tanda 0x55AA.
// Membaca sektor mentah memaksa I/O nyata; MISO macet LOW/HIGH tidak lolos tanda.
static bool probeSector0() {
  static uint8_t sec[512];
  memset(sec, 0, sizeof(sec));
  return SD.readRAW(sec, 0) && sec[510] == 0x55 && sec[511] == 0xAA;
}

// Kartu belum di-mount: tanya CMD0 lewat SPI mentah. R1 = 0x01 -> ada kartu.
static bool cardAnswersCmd0() {
  digitalWrite(PIN_SD_CS, HIGH);
  s_spi.beginTransaction(SPISettings(400000, MSBFIRST, SPI_MODE0));
  for (int i = 0; i < 10; i++) s_spi.transfer(0xFF);
  digitalWrite(PIN_SD_CS, LOW);
  s_spi.transfer(0xFF);
  const uint8_t cmd0[6] = {0x40, 0, 0, 0, 0, 0x95};
  for (uint8_t b : cmd0) s_spi.transfer(b);
  uint8_t r1 = 0xFF;
  for (int i = 0; i < 8 && (r1 & 0x80); i++) r1 = s_spi.transfer(0xFF);
  digitalWrite(PIN_SD_CS, HIGH);
  s_spi.transfer(0xFF);
  s_spi.endTransaction();
  return r1 == 0x01;
}

static uint32_t s_lastPoll = 0;
static constexpr uint32_t kProbeMs = 2000;
static constexpr uint32_t kRetryMs = 3000;

Event poll() {
  uint32_t now = millis();
  if (s_status == Status::Mounted) {
    if (now - s_lastPoll < kProbeMs) return Event::None;
    s_lastPoll = now;
    if (probeSector0() || probeSector0()) return Event::None;
    SD.end();
    s_status = Status::NoCard;
    s_lastPoll = millis();
    return Event::Removed;
  }
  if (s_status != Status::NoCard) return Event::None;  // belum mulai / FS tidak valid: manual
  if (now - s_lastPoll < kRetryMs) return Event::None;
  s_lastPoll = now;
  if (!cardAnswersCmd0()) return Event::None;
  return mountInternal() ? Event::Inserted : Event::None;
}

bool begin() {
  pinMode(PIN_SD_CS, OUTPUT);
  digitalWrite(PIN_SD_CS, HIGH);
  if (!s_busStarted) {
    s_spi.begin(PIN_SD_SCK, PIN_SD_MISO, PIN_SD_MOSI, -1);
    s_busStarted = true;
  }
  return mountInternal();
}

bool remount() {
  if (s_status == Status::Mounted) SD.end();
  s_status = Status::NotStarted;
  if (!s_busStarted) return begin();
  return mountInternal();
}

void end() {
  if (s_status == Status::Mounted) SD.end();
  s_status = Status::NotStarted;
}

Status status() { return s_status; }
bool isMounted() { return s_status == Status::Mounted; }

const char* statusText() {
  switch (s_status) {
    case Status::Mounted:     return "Kartu SD siap";
    case Status::NoCard:      return "Kartu SD tidak terdeteksi / tidak terbaca";
    case Status::MountFailed: return "Filesystem SD tidak valid (format FAT32?)";
    default:                  return "Kartu SD belum diinisialisasi";
  }
}

const char* cardTypeText() {
  if (s_status != Status::Mounted) return "NONE";
  switch (SD.cardType()) {
    case CARD_MMC:  return "MMC";
    case CARD_SD:   return "SDSC";
    case CARD_SDHC: return "SDHC";
    default:        return "UNKNOWN";
  }
}

uint64_t cardSizeBytes() { return isMounted() ? SD.cardSize() : 0; }
uint64_t totalBytes() { return isMounted() ? SD.totalBytes() : 0; }
uint64_t usedBytes() { return isMounted() ? SD.usedBytes() : 0; }

fs::FS& fs() { return SD; }

}  // namespace microsd
