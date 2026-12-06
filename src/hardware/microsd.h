// Driver MicroSD (SPI, FAT32). Hanya mengurus mount/unmount dan info kartu.
// Aplikasi TIDAK memanggil modul ini langsung — gunakan core/storage_manager.
#pragma once
#include <stdint.h>
#include <FS.h>

namespace microsd {

enum class Status : uint8_t {
  NotStarted,
  Mounted,
  NoCard,       // kartu tidak terdeteksi / tidak menjawab
  MountFailed,  // kartu menjawab tetapi filesystem gagal dibuka
};

// Hasil poll(): perubahan keberadaan kartu sejak panggilan sebelumnya.
enum class Event : uint8_t { None, Removed, Inserted };

// Inisialisasi bus SPI (sekali) dan mencoba mount. true bila berhasil.
bool begin();
// Unmount lalu mount ulang (mis. setelah kartu dipasang kembali).
bool remount();
void end();

// Panggil rutin dari loop utama (murah bila belum waktunya).
// - Terpasang: tiap ~2 s membaca sektor 0 (I/O nyata; status mount saja tidak
//   cukup karena pencabutan tidak terlihat sampai ada I/O). Gagal 2x -> Removed.
// - Tidak ada kartu: tiap ~3 s CMD0 mentah (<1 ms); bila kartu menjawab, mount
//   ulang otomatis -> Inserted.
Event poll();

Status status();
bool isMounted();
const char* statusText();      // pesan ramah pengguna (Bahasa Indonesia)
const char* cardTypeText();    // MMC / SDSC / SDHC / UNKNOWN / NONE
uint64_t cardSizeBytes();
uint64_t totalBytes();
uint64_t usedBytes();

fs::FS& fs();

}  // namespace microsd
