// Fungsi murni untuk File Manager (tanpa Arduino/LVGL/SD) agar bisa diuji sendiri.
#pragma once
#include <cstdint>
#include <cstdio>
#include <string>

namespace fileutil {

inline std::string lower(std::string s) {
  for (char& c : s) if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
  return s;
}

// Hilangkan '/' di akhir kecuali root; pastikan diawali '/'.
inline std::string normalize(std::string p) {
  if (p.empty() || p[0] != '/') p = "/" + p;
  while (p.size() > 1 && p.back() == '/') p.pop_back();
  return p;
}

inline std::string join(const std::string& base, const std::string& name) {
  std::string b = normalize(base);
  return b == "/" ? "/" + name : b + "/" + name;
}

inline std::string baseName(const std::string& path) {
  std::string p = normalize(path);
  if (p == "/") return "/";
  size_t i = p.find_last_of('/');
  return p.substr(i + 1);
}

inline std::string parent(const std::string& path) {
  std::string p = normalize(path);
  size_t i = p.find_last_of('/');
  return i == 0 ? "/" : p.substr(0, i);
}

// Data aplikasi dilindungi dari hapus/ganti nama: struktur folder inti
// (Bab 6.2) dan seluruh isi APPS dan SYSTEM. Kartu FAT tidak membedakan huruf besar/kecil.
inline bool isProtected(const std::string& path) {
  std::string p = lower(normalize(path));
  static const char* kExact[] = {"/retrophone", "/retrophone/system", "/retrophone/apps", "/retrophone/backup"};
  for (const char* e : kExact) if (p == e) return true;
  static const char* kPrefix[] = {"/retrophone/system/", "/retrophone/apps/"};
  for (const char* e : kPrefix) if (p.rfind(e, 0) == 0) return true;
  return false;
}

// Nama baru yang boleh dipakai (aturan FAT, tanpa pemisah path).
inline bool validName(const std::string& n) {
  if (n.empty() || n.size() > 40) return false;
  if (n == "." || n == "..") return false;
  if (n.front() == ' ' || n.back() == ' ' || n.back() == '.') return false;
  for (char c : n) {
    if ((unsigned char)c < 0x20) return false;
    switch (c) {
      case '/': case '\\': case ':': case '*': case '?': case '"': case '<': case '>': case '|': return false;
      default: break;
    }
  }
  return true;
}

inline std::string formatSize(uint64_t b) {
  char buf[24];
  if (b < 1024) snprintf(buf, sizeof(buf), "%u B", (unsigned)b);
  else if (b < 1024ULL * 1024) snprintf(buf, sizeof(buf), "%.1f KB", b / 1024.0);
  else if (b < 1024ULL * 1024 * 1024) snprintf(buf, sizeof(buf), "%.1f MB", b / (1024.0 * 1024));
  else snprintf(buf, sizeof(buf), "%.2f GB", b / (1024.0 * 1024 * 1024));
  return buf;
}

// Ubah data mentah jadi teks aman untuk label LVGL. Mengembalikan true bila data
// tampak biner (>10% karakter kontrol atau >50% byte tinggi). '\r' dibuang, TAB jadi 2 spasi,
// byte non-ASCII jadi '?'.
inline bool sanitizePreview(const char* data, size_t n, std::string& out) {
  out.clear();
  size_t bad = 0, high = 0;
  for (size_t i = 0; i < n; i++) {
    unsigned char c = (unsigned char)data[i];
    if (c == '\n') out += '\n';
    else if (c == '\r') continue;
    else if (c == '\t') out += "  ";
    else if (c >= 0x20 && c < 0x7F) out += (char)c;
    else if (c >= 0x80) { out += '?'; high++; }   // UTF-8 / byte tinggi: font tidak memuatnya
    else { out += '.'; bad++; }
  }
  return n > 0 && (bad * 10 > n || high * 2 > n);
}

}  // namespace fileutil
