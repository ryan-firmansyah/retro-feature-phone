// Aplikasi Notes — versi awal V1.1: daftar, baca, buat, edit, ganti judul, hapus.
#include "notes_app.h"
#include <lvgl.h>
#include "apps/notes/notes_store.h"
#include "core/screen_manager.h"
#include "core/storage_manager.h"
#include "ui/components/widgets.h"
#include "ui/screens/common_screens.h"
#include "ui/theme/theme.h"

namespace notes {

static constexpr size_t kTitleMax = 40;
static constexpr size_t kBodyMax = 1000;

static bool saveOrWarn() {
  storage::Result r = store().save();
  if (r != storage::Result::Ok) {
    ui::showMessage("SAVE FAILED", String(storage::resultText(r)) +
                                       "\n\nChanges stay in memory, but are lost when the card is re-inserted or the device restarts.");
    return false;
  }
  return true;
}

static void editBody(uint32_t id) {
  Note* n = store().find(id);
  if (!n) return;
  ui::editText("EDIT NOTE", n->body, kBodyMax, ui::TextKind::MultiLine, [id](const String& v) {
    Note* n = store().find(id);
    if (!n) return;
    n->body = v;
    store().touch(*n);
    saveOrWarn();
  });
}

// ---------------------------------------------------------------- Actions
class NoteActionsScreen : public Screen {
 public:
  explicit NoteActionsScreen(uint32_t id) : id_(id) {}
  const char* name() const override { return "NoteActions"; }
  void build(lv_obj_t* root) override {
    ui::Layout l = ui::makeLayout(root, "NOTE OPTIONS", ui::HINT_LIST);
    lv_obj_t* list = ui::makeList(l.content);
    ui::addItem(list, group(), LV_SYMBOL_EDIT, "Edit text", onEdit, this);
    ui::addItem(list, group(), LV_SYMBOL_FILE, "Rename", onRename, this);
    ui::addItem(list, group(), LV_SYMBOL_TRASH, "Delete note", onDelete, this);
  }
  void onResume() override {
    if (!store().find(id_)) screens::pop();
  }

 private:
  static uint32_t idOf(lv_event_t* e) { return static_cast<NoteActionsScreen*>(lv_event_get_user_data(e))->id_; }
  static void onEdit(lv_event_t* e) {
    uint32_t id = idOf(e);
    screens::pop();       // kembali ke halaman baca setelah edit
    editBody(id);
  }
  static void onRename(lv_event_t* e) {
    uint32_t id = idOf(e);
    Note* n = store().find(id);
    if (!n) return;
    screens::pop();
    ui::editText("NOTE TITLE", n->title, kTitleMax, ui::TextKind::SingleLine, [id](const String& v) {
      Note* n = store().find(id);
      if (!n || v.isEmpty()) return;
      n->title = v;
      store().touch(*n);
      saveOrWarn();
    });
  }
  static void onDelete(lv_event_t* e) {
    uint32_t id = idOf(e);
    Note* n = store().find(id);
    if (!n) return;
    ui::confirm("DELETE NOTE", "Delete \"" + n->title + "\"?", "Delete", [id]() {
      store().remove(id);
      saveOrWarn();
    });
  }
  uint32_t id_;
};

// ---------------------------------------------------------------- View
class NoteViewScreen : public Screen {
 public:
  explicit NoteViewScreen(uint32_t id) : id_(id) {}
  const char* name() const override { return "NoteView"; }

  void build(lv_obj_t* root) override {
    layout_ = ui::makeLayout(root, "NOTE", "UP/DOWN scroll   SELECT options");
    box_ = layout_.content;
    lv_obj_set_style_pad_all(box_, 8, 0);
    lv_obj_set_scroll_dir(box_, LV_DIR_VER);
    meta_ = lv_label_create(box_);
    lv_obj_set_style_text_font(meta_, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(meta_, lv_color_hex(theme::MUTED), 0);
    body_ = lv_label_create(box_);
    lv_obj_set_width(body_, LV_PCT(100));
    lv_label_set_long_mode(body_, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_color(body_, lv_color_hex(theme::TEXT), 0);
    lv_obj_set_pos(body_, 0, 18);
  }

  void onResume() override {
    Note* n = store().find(id_);
    if (!n) { screens::pop(); return; }   // sudah dihapus
    lv_label_set_text(layout_.title, n->title.c_str());
    lv_label_set_text(meta_, n->updated.length() ? ("Updated " + n->updated).c_str() : "Updated: time not set");
    lv_label_set_text(body_, n->body.length() ? n->body.c_str() : "(empty - press SELECT to edit)");
  }

  bool onEvent(UiEvent e) override {
    switch (e) {
      case UiEvent::Up: lv_obj_scroll_by_bounded(box_, 0, 40, LV_ANIM_ON); return true;
      case UiEvent::Down: lv_obj_scroll_by_bounded(box_, 0, -40, LV_ANIM_ON); return true;
      case UiEvent::Select:
      case UiEvent::Right: screens::open<NoteActionsScreen>(id_); return true;
      default: return false;
    }
  }

 private:
  uint32_t id_;
  ui::Layout layout_{};
  lv_obj_t *box_ = nullptr, *meta_ = nullptr, *body_ = nullptr;
};

// ---------------------------------------------------------------- List
class NoteListScreen : public Screen {
 public:
  const char* name() const override { return "NoteList"; }
  void build(lv_obj_t* root) override { layout_ = ui::makeLayout(root, "NOTES", ui::HINT_LIST); }

  void onResume() override {
    int keep = list_ ? ui::focusedIndex(list_, group()) : 0;
    if (list_) lv_obj_delete(list_);
    list_ = ui::makeList(layout_.content);

    if (!store().writable()) {
      lv_obj_t* warn = lv_list_add_text(list_, "");
      lv_label_set_long_mode(warn, LV_LABEL_LONG_WRAP);
      lv_obj_set_style_bg_color(warn, lv_color_hex(theme::BG), 0);
      lv_obj_set_style_text_color(warn, lv_color_hex(theme::DANGER), 0);
      String msg = storage::resultText(store().lastLoadResult());
      msg += store().lastLoadResult() == storage::Result::ParseError
                 ? ".\nnotes.json was not changed. Fix or delete it on a PC."
                 : ".\nInsert the card, then open Notes again.";
      lv_label_set_text(warn, msg.c_str());
    }

    ui::addItem(list_, group(), LV_SYMBOL_PLUS, "New note", onNew, this);
    auto& items = store().all();
    std::vector<size_t> v = store().view();
    if (v.empty()) {
      lv_obj_t* empty = lv_list_add_text(list_, "No notes");
      lv_obj_set_style_bg_color(empty, lv_color_hex(theme::BG), 0);
      lv_obj_set_style_text_color(empty, lv_color_hex(theme::MUTED), 0);
    }
    for (size_t i : v) {
      ui::addItem(list_, group(), LV_SYMBOL_FILE, items[i].title.c_str(), onOpen,
                  (void*)(uintptr_t)items[i].id);
    }
    ui::focusIndex(list_, group(), keep < 0 ? 0 : keep);
  }

 private:
  static void onNew(lv_event_t*) {
    if (!store().writable()) {
      ui::showMessage("NOTES", "Cannot add notes:\n" + String(storage::resultText(store().lastLoadResult())));
      return;
    }
    ui::editText("NEW NOTE TITLE", "", kTitleMax, ui::TextKind::SingleLine, [](const String& v) {
      if (v.isEmpty()) return;
      Note& n = store().add(v);
      uint32_t id = n.id;
      if (!saveOrWarn()) return;
      screens::open<NoteViewScreen>(id);
      editBody(id);   // langsung isi teks; setelah selesai kembali ke halaman baca
    });
  }
  static void onOpen(lv_event_t* e) {
    screens::open<NoteViewScreen>((uint32_t)(uintptr_t)lv_event_get_user_data(e));
  }
  ui::Layout layout_{};
  lv_obj_t* list_ = nullptr;
};

void open() {
  if (!store().loaded() ||
      (store().lastLoadResult() == storage::Result::NotMounted && storage::available())) {
    store().load();
  }
  screens::open<NoteListScreen>();
}

}  // namespace notes
