#include "storage_manager.h"
#include <algorithm>
#include "core/file_utils.h"
#include "hardware/microsd.h"

namespace storage {

static const char* kDirs[] = {
  path::ROOT, path::SYSTEM, path::APPS, path::TASKS_DIR, path::NOTES_DIR,
  path::CALENDAR_DIR, path::ALARM_DIR, path::GAMES_DIR, path::BACKUP,
};

static bool ensureTree() {
  fs::FS& fs = microsd::fs();
  bool ok = true;
  for (const char* d : kDirs) {
    if (!fs.exists(d) && !fs.mkdir(d)) {
      Serial.printf("[storage] mkdir %s GAGAL\n", d);
      ok = false;
    }
  }
  return ok;
}

bool begin() {
  bool ok = microsd::begin();
  Serial.printf("[storage] mount: %s (%s)\n", ok ? "OK" : "GAGAL", microsd::statusText());
  if (ok) ensureTree();
  return ok;
}

bool remount() {
  bool ok = microsd::remount();
  Serial.printf("[storage] remount: %s\n", ok ? "OK" : "GAGAL");
  if (ok) ensureTree();
  return ok;
}

bool available() { return microsd::isMounted(); }

CardEvent poll() {
  switch (microsd::poll()) {
    case microsd::Event::Removed:
      Serial.println("[storage] kartu SD DICABUT");
      return CardEvent::Removed;
    case microsd::Event::Inserted:
      Serial.println("[storage] kartu SD terdeteksi, mount ulang OK");
      ensureTree();
      return CardEvent::Inserted;
    default:
      return CardEvent::None;
  }
}

const char* statusText() {
  switch (microsd::status()) {
    case microsd::Status::Mounted:     return "SD card ready";
    case microsd::Status::NoCard:      return "SD card not detected";
    case microsd::Status::MountFailed: return "SD filesystem invalid (FAT32?)";
    default:                           return "SD card not started";
  }
}

bool exists(const char* file) { return available() && microsd::fs().exists(file); }

static String tmpPath(const char* file) { return String(file) + ".tmp"; }
static String bakPath(const char* file) { return String(file) + ".bak"; }

// Pemulihan: bila file utama hilang tetapi .bak ada (penulisan sebelumnya
// terputus di tengah proses penggantian), kembalikan dari .bak.
static void recover(const char* file) {
  fs::FS& fs = microsd::fs();
  if (!fs.exists(file)) {
    String bak = bakPath(file);
    if (fs.exists(bak)) {
      bool ok = fs.rename(bak, file);
      Serial.printf("[storage] pulihkan %s dari .bak: %s\n", file, ok ? "OK" : "GAGAL");
    }
  }
  String tmp = tmpPath(file);
  if (fs.exists(tmp)) fs.remove(tmp);  // sisa penulisan yang tidak selesai
}

Result readJson(const char* file, JsonDocument& doc) {
  if (!available()) return Result::NotMounted;
  recover(file);
  fs::FS& fs = microsd::fs();
  if (!fs.exists(file)) return Result::NotFound;
  File f = fs.open(file, FILE_READ);
  if (!f) return Result::ReadError;
  DeserializationError err = deserializeJson(doc, f);
  f.close();
  if (err) {
    Serial.printf("[storage] parse %s: %s\n", file, err.c_str());
    return Result::ParseError;
  }
  return Result::Ok;
}

Result writeJson(const char* file, const JsonDocument& doc) {
  if (!available()) return Result::NotMounted;
  fs::FS& fs = microsd::fs();
  String content;
  serializeJsonPretty(doc, content);

  // 1) Tulis ke file sementara
  String tmp = tmpPath(file);
  File f = fs.open(tmp, FILE_WRITE);
  if (!f) return Result::WriteError;
  size_t w = f.print(content);
  f.close();
  if (w != content.length()) {
    fs.remove(tmp);
    return Result::WriteError;
  }

  // 2) Verifikasi dengan membaca ulang
  f = fs.open(tmp, FILE_READ);
  if (!f) return Result::VerifyError;
  String check = f.readString();
  f.close();
  if (check != content) {
    fs.remove(tmp);
    return Result::VerifyError;
  }

  // 3) Ganti file utama: utama -> .bak, tmp -> utama, hapus .bak
  String bak = bakPath(file);
  if (fs.exists(bak)) fs.remove(bak);
  bool hadMain = fs.exists(file);
  if (hadMain && !fs.rename(file, bak)) {
    fs.remove(tmp);
    return Result::WriteError;
  }
  if (!fs.rename(tmp, file)) {
    if (hadMain) fs.rename(bak, file);  // kembalikan versi lama
    return Result::WriteError;
  }
  if (hadMain) fs.remove(bak);
  return Result::Ok;
}

const char* resultText(Result r) {
  switch (r) {
    case Result::Ok:          return "OK";
    case Result::NotMounted:  return "SD card not available";
    case Result::NotFound:    return "File not found";
    case Result::ReadError:   return "Cannot read file";
    case Result::ParseError:  return "File is corrupted (invalid JSON)";
    case Result::WriteError:  return "Cannot write file";
    case Result::VerifyError: return "Write verification failed";
  }
  return "Unknown error";
}

// ---------------------------------------------------------------- File Manager
const char* fsResultText(FsResult r) {
  switch (r) {
    case FsResult::Ok:          return "OK";
    case FsResult::NotMounted:  return "SD card not available";
    case FsResult::NotFound:    return "Not found";
    case FsResult::Protected:   return "Protected app data";
    case FsResult::Exists:      return "Name already exists";
    case FsResult::NotEmpty:    return "Folder is not empty";
    case FsResult::InvalidName: return "Invalid name";
    case FsResult::Failed:      return "Operation failed";
  }
  return "Unknown error";
}

bool isProtected(const String& path) { return fileutil::isProtected(path.c_str()); }

static bool lessEntry(const DirEntry& a, const DirEntry& b) {
  if (a.isDir != b.isDir) return a.isDir;
  return fileutil::lower(a.name.c_str()) < fileutil::lower(b.name.c_str());
}

FsResult listDir(const String& dir, std::vector<DirEntry>& out, size_t maxEntries, bool& truncated) {
  out.clear();
  truncated = false;
  if (!available()) return FsResult::NotMounted;
  File d = microsd::fs().open(dir.c_str());
  if (!d || !d.isDirectory()) { if (d) d.close(); return FsResult::NotFound; }
  while (true) {
    File f = d.openNextFile();
    if (!f) break;
    if (out.size() >= maxEntries) { truncated = true; f.close(); break; }
    DirEntry e;
    e.name = f.name();
    e.isDir = f.isDirectory();
    e.size = e.isDir ? 0 : (uint32_t)f.size();
    out.push_back(e);
    f.close();
  }
  d.close();
  std::sort(out.begin(), out.end(), lessEntry);
  return FsResult::Ok;
}

FsResult statEntry(const String& path, bool& isDir, uint32_t& size) {
  if (!available()) return FsResult::NotMounted;
  File f = microsd::fs().open(path.c_str());
  if (!f) return FsResult::NotFound;
  isDir = f.isDirectory();
  size = isDir ? 0 : (uint32_t)f.size();
  f.close();
  return FsResult::Ok;
}

FsResult preview(const String& path, String& text, size_t maxBytes, uint32_t& totalSize, bool& binary) {
  text = "";
  binary = false;
  totalSize = 0;
  if (!available()) return FsResult::NotMounted;
  File f = microsd::fs().open(path.c_str(), FILE_READ);
  if (!f || f.isDirectory()) { if (f) f.close(); return FsResult::NotFound; }
  totalSize = (uint32_t)f.size();
  std::string raw(std::min<size_t>(maxBytes, totalSize), ' ');
  size_t n = raw.empty() ? 0 : f.read((uint8_t*)&raw[0], raw.size());
  f.close();
  std::string clean;
  binary = fileutil::sanitizePreview(raw.data(), n, clean);
  if (!binary) text = clean.c_str();
  return FsResult::Ok;
}

FsResult removeEntry(const String& path) {
  if (!available()) return FsResult::NotMounted;
  if (isProtected(path)) return FsResult::Protected;
  fs::FS& fs = microsd::fs();
  File f = fs.open(path.c_str());
  if (!f) return FsResult::NotFound;
  bool isDir = f.isDirectory();
  bool empty = true;
  if (isDir) {
    File child = f.openNextFile();
    if (child) { empty = false; child.close(); }
  }
  f.close();
  if (isDir && !empty) return FsResult::NotEmpty;
  bool ok = isDir ? fs.rmdir(path.c_str()) : fs.remove(path.c_str());
  Serial.printf("[files] hapus %s: %s\n", path.c_str(), ok ? "OK" : "GAGAL");
  return ok ? FsResult::Ok : FsResult::Failed;
}

FsResult renameEntry(const String& path, const String& newName) {
  if (!available()) return FsResult::NotMounted;
  if (isProtected(path)) return FsResult::Protected;
  if (!fileutil::validName(newName.c_str())) return FsResult::InvalidName;
  fs::FS& fs = microsd::fs();
  if (!fs.exists(path.c_str())) return FsResult::NotFound;
  String dest = String(fileutil::join(fileutil::parent(path.c_str()), newName.c_str()).c_str());
  if (isProtected(dest)) return FsResult::Protected;
  // FAT tidak membedakan huruf besar/kecil: nama yang sama selain huruf besar/kecil dianggap ada,
  // kecuali itu file/folder yang sama (hanya ganti kapitalisasi).
  if (fs.exists(dest.c_str()) && fileutil::lower(dest.c_str()) != fileutil::lower(path.c_str())) return FsResult::Exists;
  bool ok = fs.rename(path.c_str(), dest.c_str());
  Serial.printf("[files] ganti nama %s -> %s: %s\n", path.c_str(), dest.c_str(), ok ? "OK" : "GAGAL");
  return ok ? FsResult::Ok : FsResult::Failed;
}

const char* cardType() { return microsd::cardTypeText(); }
uint64_t totalBytes() { return microsd::totalBytes(); }
uint64_t usedBytes() { return microsd::usedBytes(); }

}  // namespace storage
