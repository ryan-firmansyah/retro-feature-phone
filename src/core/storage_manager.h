// Storage Manager (Bab 4.1 & 6): satu-satunya jalur aplikasi ke MicroSD.
// - Memastikan struktur folder /RETROPHONE (Bab 6.2)
// - Baca/tulis JSON dengan penulisan aman: tulis .tmp -> verifikasi -> ganti
//   file utama (cadangan .bak dipakai untuk pemulihan bila proses terputus).
#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include <vector>

namespace storage {

enum class Result : uint8_t {
  Ok,
  NotMounted,   // kartu tidak tersedia
  NotFound,     // file belum ada
  ReadError,
  ParseError,   // isi file bukan JSON yang valid
  WriteError,
  VerifyError,  // isi hasil tulis tidak cocok saat dibaca ulang
};

namespace path {
constexpr const char* ROOT        = "/RETROPHONE";
constexpr const char* SYSTEM      = "/RETROPHONE/SYSTEM";
constexpr const char* CONFIG      = "/RETROPHONE/SYSTEM/config.json";
constexpr const char* SETTINGS    = "/RETROPHONE/SYSTEM/settings.json";
constexpr const char* APPS        = "/RETROPHONE/APPS";
constexpr const char* TASKS_DIR   = "/RETROPHONE/APPS/TASKS";
constexpr const char* TASKS       = "/RETROPHONE/APPS/TASKS/tasks.json";
constexpr const char* CATEGORIES  = "/RETROPHONE/APPS/TASKS/categories.json";
constexpr const char* NOTES_DIR   = "/RETROPHONE/APPS/NOTES";
constexpr const char* NOTES       = "/RETROPHONE/APPS/NOTES/notes.json";
constexpr const char* CALENDAR_DIR= "/RETROPHONE/APPS/CALENDAR";
constexpr const char* EVENTS      = "/RETROPHONE/APPS/CALENDAR/events.json";
constexpr const char* ALARM_DIR   = "/RETROPHONE/APPS/ALARM";
constexpr const char* GAMES_DIR   = "/RETROPHONE/APPS/GAMES";
constexpr const char* SNAKE       = "/RETROPHONE/APPS/GAMES/snake.json";
constexpr const char* BACKUP      = "/RETROPHONE/BACKUP";
}  // namespace path

// Mount kartu dan membuat struktur folder bila belum ada.
bool begin();
bool remount();
bool available();

// Pantau keberadaan kartu (panggil dari loop). Inserted: kartu sudah di-mount
// ulang dan folder dipastikan ada; pemanggil memuat ulang data aplikasi.
enum class CardEvent : uint8_t { None, Removed, Inserted };
CardEvent poll();

const char* statusText();   // untuk ditampilkan di UI

Result readJson(const char* file, JsonDocument& doc);
Result writeJson(const char* file, const JsonDocument& doc);
bool exists(const char* file);

const char* resultText(Result r);

// ---- File Manager: operasi berkas umum (semua lewat jalur ini) --------------
enum class FsResult : uint8_t {
  Ok, NotMounted, NotFound, Protected, Exists, NotEmpty, InvalidName, Failed,
};
const char* fsResultText(FsResult r);

struct DirEntry {
  String name;
  bool isDir = false;
  uint32_t size = 0;   // byte (file)
};

// Folder inti dan seluruh isi APPS/SYSTEM dilindungi (hanya boleh dilihat).
bool isProtected(const String& path);
// Daftar isi folder: folder dulu, lalu file, urut nama. Maksimal `maxEntries`;
// `truncated` true bila masih ada entri lain.
FsResult listDir(const String& dir, std::vector<DirEntry>& out, size_t maxEntries, bool& truncated);
// Info satu entri.
FsResult statEntry(const String& path, bool& isDir, uint32_t& size);
// Pratinjau teks: baca sampai `maxBytes` pertama, sudah dibersihkan untuk label.
// `binary` true bila tampak biner (teks diabaikan).
FsResult preview(const String& path, String& text, size_t maxBytes, uint32_t& totalSize, bool& binary);
// Hapus file atau folder KOSONG (data aplikasi ditolak: Protected).
FsResult removeEntry(const String& path);
// Ganti nama di folder yang sama (data aplikasi ditolak: Protected).
FsResult renameEntry(const String& path, const String& newName);


// Info kartu (0 bila tidak tersedia)
const char* cardType();
uint64_t totalBytes();
uint64_t usedBytes();

}  // namespace storage
