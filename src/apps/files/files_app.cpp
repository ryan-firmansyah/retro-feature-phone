// File Manager V1.1: jelajah folder MicroSD, lihat file teks, info, ganti nama, hapus.
// Data aplikasi (/RETROPHONE/APPS, /RETROPHONE/SYSTEM, folder inti) hanya bisa dilihat.
// Kontrol daftar: UP/DOWN = pilih, SELECT = buka, RIGHT = opsi, LEFT/tahan CENTER = kembali.
#include "files_app.h"
#include <lvgl.h>
#include <vector>
#include "core/file_utils.h"
#include "core/screen_manager.h"
#include "core/storage_manager.h"
#include "ui/components/widgets.h"
#include "ui/screens/common_screens.h"
#include "ui/theme/theme.h"

namespace files {

static constexpr size_t kMaxEntries = 100;
static constexpr size_t kPreviewBytes = 4096;
static constexpr size_t kNameMax = 40;

static String joinPath(const String& dir, const String& name) {
  return String(fileutil::join(dir.c_str(), name.c_str()).c_str());
}
static String baseName(const String& path) { return String(fileutil::baseName(path.c_str()).c_str()); }
static String sizeText(uint64_t b) { return String(fileutil::formatSize(b).c_str()); }

static void mutedRow(lv_obj_t* list, const char* text, uint32_t color) {
  lv_obj_t* row = lv_list_add_text(list, text);
  lv_label_set_long_mode(row, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_bg_color(row, lv_color_hex(theme::BG), 0);
  lv_obj_set_style_text_color(row, lv_color_hex(color), 0);
}

// ---------------------------------------------------------------- Opsi
class ActionsScreen : public Screen {
 public:
  ActionsScreen(const String& path, bool isDir) : path_(path), isDir_(isDir) {}
  const char* name() const override { return "FileActions"; }

  void build(lv_obj_t* root) override {
    layout_ = ui::makeLayout(root, baseName(path_).c_str(), ui::HINT_LIST);
  }

  void onResume() override {
    bool d;
    uint32_t sz;
    if (storage::statEntry(path_, d, sz) != storage::FsResult::Ok) { screens::pop(); return; }  // sudah dihapus/diganti nama
    int keep = list_ ? ui::focusedIndex(list_, group()) : 0;
    if (list_) lv_obj_delete(list_);
    list_ = ui::makeList(layout_.content);
    ui::addItem(list_, group(), LV_SYMBOL_FILE, "Info", onInfo, this);
    if (storage::isProtected(path_)) {
      mutedRow(list_, "Protected app data:\nview only.", theme::MUTED);
    } else {
      ui::addItem(list_, group(), LV_SYMBOL_EDIT, "Rename", onRename, this);
      ui::addItem(list_, group(), LV_SYMBOL_TRASH, isDir_ ? "Delete empty folder" : "Delete file", onDelete, this);
    }
    ui::focusIndex(list_, group(), keep < 0 ? 0 : keep);
  }

 private:
  static ActionsScreen* self(lv_event_t* e) { return static_cast<ActionsScreen*>(lv_event_get_user_data(e)); }

  static void onInfo(lv_event_t* e) {
    ActionsScreen* s = self(e);
    bool d;
    uint32_t sz;
    if (storage::statEntry(s->path_, d, sz) != storage::FsResult::Ok) return;
    String t = "Name: " + baseName(s->path_) + "\nType: " + (d ? "Folder" : "File");
    if (!d) t += "\nSize: " + sizeText(sz) + " (" + String(sz) + " B)";
    t += "\nPath: " + s->path_;
    t += storage::isProtected(s->path_) ? "\nProtected: yes (view only)" : "\nProtected: no";
    ui::showMessage("INFO", t);
  }

  static void onRename(lv_event_t* e) {
    String path = self(e)->path_;
    String cur = baseName(path);
    ui::editText("RENAME", cur, kNameMax, ui::TextKind::SingleLine, [path, cur](const String& v) {
      if (v.isEmpty() || v == cur) return;
      storage::FsResult r = storage::renameEntry(path, v);
      if (r != storage::FsResult::Ok) ui::showMessage("RENAME FAILED", storage::fsResultText(r));
    });
  }

  static void onDelete(lv_event_t* e) {
    String path = self(e)->path_;
    String q = "Delete \"" + baseName(path) + "\"?\nThis cannot be undone.";
    ui::confirm("DELETE", q, "Delete", [path]() {
      storage::FsResult r = storage::removeEntry(path);
      if (r != storage::FsResult::Ok) ui::showMessage("DELETE FAILED", storage::fsResultText(r));
    });
  }

  String path_;
  bool isDir_;
  ui::Layout layout_{};
  lv_obj_t* list_ = nullptr;
};

// ---------------------------------------------------------------- Lihat file
class FileViewScreen : public Screen {
 public:
  explicit FileViewScreen(const String& path) : path_(path) {}
  const char* name() const override { return "FileView"; }

  void build(lv_obj_t* root) override {
    layout_ = ui::makeLayout(root, baseName(path_).c_str(), "UP/DOWN scroll   SELECT options");
    box_ = layout_.content;
    lv_obj_set_style_pad_all(box_, 8, 0);
    lv_obj_set_scroll_dir(box_, LV_DIR_VER);
    meta_ = lv_label_create(box_);
    lv_obj_set_style_text_font(meta_, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(meta_, lv_color_hex(theme::MUTED), 0);
    body_ = lv_label_create(box_);
    lv_obj_set_width(body_, 218);
    lv_label_set_long_mode(body_, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(body_, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(body_, lv_color_hex(theme::TEXT), 0);
    lv_obj_set_pos(body_, 0, 18);
  }

  void onResume() override {
    String text;
    uint32_t total = 0;
    bool binary = false;
    if (storage::preview(path_, text, kPreviewBytes, total, binary) != storage::FsResult::Ok) {
      screens::pop();   // dihapus / kartu hilang
      return;
    }
    lv_label_set_text(meta_, sizeText(total).c_str());
    String body;
    if (binary) body = "Binary file - preview not available.";
    else if (total == 0) body = "(empty file)";
    else {
      body = text;
      if (total > kPreviewBytes) body += "\n\n... showing first " + sizeText(kPreviewBytes) + " of " + sizeText(total);
    }
    lv_label_set_text(body_, body.c_str());
    lv_obj_scroll_to_y(box_, 0, LV_ANIM_OFF);
  }

  bool onEvent(UiEvent e) override {
    switch (e) {
      case UiEvent::Up: lv_obj_scroll_by_bounded(box_, 0, 40, LV_ANIM_ON); return true;
      case UiEvent::Down: lv_obj_scroll_by_bounded(box_, 0, -40, LV_ANIM_ON); return true;
      case UiEvent::Select:
      case UiEvent::Right: screens::open<ActionsScreen>(path_, false); return true;
      default: return false;
    }
  }

 private:
  String path_;
  ui::Layout layout_{};
  lv_obj_t *box_ = nullptr, *meta_ = nullptr, *body_ = nullptr;
};

// ---------------------------------------------------------------- Daftar folder
class FilesScreen : public Screen {
 public:
  explicit FilesScreen(const String& path) : path_(path) {}
  const char* name() const override { return "Files"; }

  void build(lv_obj_t* root) override {
    String title = path_ == "/" ? String("SD CARD") : baseName(path_);
    layout_ = ui::makeLayout(root, title.c_str(), "SELECT open   RIGHT options   LEFT back");
  }

  void onResume() override {
    if (!storage::available()) { screens::popToRoot(); return; }   // kartu dicabut (pesan sudah tampil)
    int keep = list_ ? ui::focusedIndex(list_, group()) : 0;
    if (list_) lv_obj_delete(list_);
    list_ = ui::makeList(layout_.content);

    bool truncated = false;
    storage::FsResult r = storage::listDir(path_, entries_, kMaxEntries, truncated);
    if (r != storage::FsResult::Ok) {
      mutedRow(list_, storage::fsResultText(r), theme::DANGER);
      return;
    }
    if (entries_.empty()) mutedRow(list_, "(empty)", theme::MUTED);
    for (size_t i = 0; i < entries_.size(); i++) {
      const storage::DirEntry& e = entries_[i];
      String label = e.isDir ? e.name : e.name + "  " + sizeText(e.size);
      ui::addItem(list_, group(), e.isDir ? LV_SYMBOL_DIRECTORY : LV_SYMBOL_FILE, label.c_str(), onOpen,
                  (void*)(uintptr_t)i);
    }
    if (truncated) mutedRow(list_, "Showing first 100 entries only.", theme::WARNING);
    ui::focusIndex(list_, group(), keep < 0 ? 0 : keep);
  }

  bool onEvent(UiEvent e) override {
    if (e != UiEvent::Right || !list_) return false;
    int idx = ui::focusedIndex(list_, group());
    if (idx < 0 || (size_t)idx >= entries_.size()) return false;
    const storage::DirEntry& en = entries_[idx];
    screens::open<ActionsScreen>(joinPath(path_, en.name), en.isDir);
    return true;
  }

 private:
  static void onOpen(lv_event_t* ev) {
    // userData = indeks; objek halaman dicari lewat top() agar tidak menyimpan pointer ganda.
    FilesScreen* s = static_cast<FilesScreen*>(screens::top());
    size_t i = (size_t)(uintptr_t)lv_event_get_user_data(ev);
    if (!s || i >= s->entries_.size()) return;
    const storage::DirEntry& en = s->entries_[i];
    String p = joinPath(s->path_, en.name);
    if (en.isDir) screens::open<FilesScreen>(p);
    else screens::open<FileViewScreen>(p);
  }

  String path_;
  std::vector<storage::DirEntry> entries_;
  ui::Layout layout_{};
  lv_obj_t* list_ = nullptr;
};

void open() {
  if (!storage::available()) {
    ui::showMessage("FILES", storage::statusText());
    return;
  }
  screens::open<FilesScreen>(String("/"));
}

}  // namespace files
