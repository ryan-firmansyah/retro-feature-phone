// Aplikasi Tasks (Bab 8.4) — versi awal V1.1:
//   daftar All/Pending/Completed, buat, edit judul/deskripsi/deadline,
//   ubah status/prioritas/kategori, hapus. Disimpan ke MicroSD.
//   Pencarian dan pengingat belum termasuk (lihat DEVLOG).
#include "tasks_app.h"
#include <lvgl.h>
#include "apps/tasks/tasks_store.h"
#include "core/screen_manager.h"
#include "core/storage_manager.h"
#include "core/time_service.h"
#include "ui/components/widgets.h"
#include "ui/screens/common_screens.h"
#include "ui/theme/theme.h"

namespace tasks {

static uint32_t priorityColor(const String& p) {
  if (p == "HIGH") return theme::DANGER;
  if (p == "LOW") return theme::SUCCESS;
  return theme::WARNING;
}

static String titleCase(const String& s) {
  if (s.isEmpty()) return s;
  String r = s;
  r.toLowerCase();
  r.setCharAt(0, toupper(r[0]));
  return r;
}

// Menyimpan dan menampilkan pesan bila gagal. true bila berhasil.
static bool saveOrWarn() {
  storage::Result r = store().save();
  if (r != storage::Result::Ok) {
    ui::showMessage("SAVE FAILED", String(storage::resultText(r)) +
                                       "\n\nChanges stay in memory, but are lost when the card is re-inserted or the device restarts.");
    return false;
  }
  return true;
}

// Ikon pada item list: warna mengikuti prioritas; centang bila selesai.
static void styleTaskItem(lv_obj_t* btn, const Task& t) {
  lv_obj_t* icon = lv_obj_get_child(btn, 0);
  if (icon) {
    lv_obj_set_style_text_color(icon, lv_color_hex(t.done() ? theme::MUTED : priorityColor(t.priority)), 0);
    lv_obj_set_style_text_color(icon, lv_color_hex(theme::BG), LV_STATE_FOCUSED);
  }
  if (t.done()) {
    lv_obj_set_style_text_color(btn, lv_color_hex(theme::MUTED), 0);
    lv_obj_set_style_text_color(btn, lv_color_hex(theme::BG), LV_STATE_FOCUSED);
  }
}

// ---------------------------------------------------------------- Detail
class TaskDetailScreen : public Screen {
 public:
  explicit TaskDetailScreen(uint32_t id) : id_(id) {}
  const char* name() const override { return "TaskDetail"; }

  void build(lv_obj_t* root) override {
    ui::Layout l = ui::makeLayout(root, "TASK", ui::HINT_LIST);
    title_ = l.title;
    list_ = ui::makeList(l.content);
    status_ = ui::addItem(list_, group(), LV_SYMBOL_OK, "", onStatus, this);
    priority_ = ui::addItem(list_, group(), LV_SYMBOL_WARNING, "", onPriority, this);
    category_ = ui::addItem(list_, group(), LV_SYMBOL_DIRECTORY, "", onCategory, this);
    deadline_ = ui::addItem(list_, group(), LV_SYMBOL_BELL, "", onDeadline, this);
    titleItem_ = ui::addItem(list_, group(), LV_SYMBOL_EDIT, "", onTitle, this);
    desc_ = ui::addItem(list_, group(), LV_SYMBOL_FILE, "", onDesc, this);
    ui::addItem(list_, group(), LV_SYMBOL_TRASH, "Delete task", onDelete, this);
  }

  void onResume() override {
    Task* t = store().find(id_);
    if (!t) { screens::pop(); return; }   // sudah dihapus
    lv_label_set_text(title_, t->title.c_str());
    String s;
    s = "Status: " + titleCase(t->status);
    ui::setItemText(status_, s.c_str());
    s = "Priority: " + titleCase(t->priority);
    ui::setItemText(priority_, s.c_str());
    lv_obj_set_style_text_color(lv_obj_get_child(priority_, 0), lv_color_hex(priorityColor(t->priority)), 0);
    s = "Category: " + (t->category.length() ? t->category : String("-"));
    ui::setItemText(category_, s.c_str());
    s = "Deadline: " + (t->deadline.length() ? t->deadline : String("-"));
    ui::setItemText(deadline_, s.c_str());
    s = "Title: " + t->title;
    ui::setItemText(titleItem_, s.c_str());
    s = "Note: " + (t->description.length() ? t->description : String("-"));
    s.replace("\n", " ");
    ui::setItemText(desc_, s.c_str());
  }

 private:
  static TaskDetailScreen* self(lv_event_t* e) {
    return static_cast<TaskDetailScreen*>(lv_event_get_user_data(e));
  }
  Task* task() { return store().find(id_); }
  void changed() { saveOrWarn(); onResume(); }

  static void onStatus(lv_event_t* e) {
    Task* t = self(e)->task();
    if (!t) return;
    t->status = t->done() ? "PENDING" : "COMPLETED";
    self(e)->changed();
  }
  static void onPriority(lv_event_t* e) {
    Task* t = self(e)->task();
    if (!t) return;
    t->priority = t->priority == "LOW" ? "MEDIUM" : (t->priority == "MEDIUM" ? "HIGH" : "LOW");
    self(e)->changed();
  }
  static void onCategory(lv_event_t* e) {
    Task* t = self(e)->task();
    const auto& cats = store().categories();
    if (!t || cats.empty()) return;
    size_t i = 0;
    while (i < cats.size() && cats[i] != t->category) i++;
    t->category = cats[(i + 1) % cats.size()];   // kategori tak dikenal -> kategori pertama
    self(e)->changed();
  }
  static void onDeadline(lv_event_t* e) {
    uint32_t id = self(e)->id_;
    Task* t = self(e)->task();
    if (!t) return;
    ui::editText("DEADLINE", t->deadline.length() ? t->deadline : timesvc::stamp(), 16,
                 ui::TextKind::DateTime, [id](const String& v) {
      Task* t = store().find(id);
      if (!t) return;
      int y, mo, d, h, mi;
      if (v.length() && !timesvc::parseStamp(v, y, mo, d, h, mi)) {
        ui::showMessage("DEADLINE", "Invalid value.\nUse format:\nYYYY-MM-DD HH:MM\n\nLeave empty to remove the deadline.");
        return;
      }
      t->deadline = v;
      saveOrWarn();
    });
  }
  static void onTitle(lv_event_t* e) {
    uint32_t id = self(e)->id_;
    Task* t = self(e)->task();
    if (!t) return;
    ui::editText("TASK TITLE", t->title, 60, ui::TextKind::SingleLine, [id](const String& v) {
      Task* t = store().find(id);
      if (!t || v.isEmpty()) return;
      t->title = v;
      saveOrWarn();
    });
  }
  static void onDesc(lv_event_t* e) {
    uint32_t id = self(e)->id_;
    Task* t = self(e)->task();
    if (!t) return;
    ui::editText("TASK NOTE", t->description, 300, ui::TextKind::MultiLine, [id](const String& v) {
      Task* t = store().find(id);
      if (!t) return;
      t->description = v;
      saveOrWarn();
    });
  }
  static void onDelete(lv_event_t* e) {
    uint32_t id = self(e)->id_;
    Task* t = self(e)->task();
    if (!t) return;
    ui::confirm("DELETE TASK", "Delete \"" + t->title + "\"?", "Delete", [id]() {
      store().remove(id);
      saveOrWarn();
      // TaskDetailScreen akan menutup sendiri di onResume karena tugas tidak ada.
    });
  }

  uint32_t id_;
  lv_obj_t* title_ = nullptr;
  lv_obj_t* list_ = nullptr;
  lv_obj_t *status_ = nullptr, *priority_ = nullptr, *category_ = nullptr;
  lv_obj_t *deadline_ = nullptr, *titleItem_ = nullptr, *desc_ = nullptr;
};

// ---------------------------------------------------------------- List
class TaskListScreen : public Screen {
 public:
  const char* name() const override { return "TaskList"; }

  void build(lv_obj_t* root) override {
    layout_ = ui::makeLayout(root, "TASKS", ui::HINT_LIST);
  }

  void onResume() override {
    int keep = list_ ? ui::focusedIndex(list_, group()) : 0;
    rebuild();
    ui::focusIndex(list_, group(), keep < 0 ? 0 : keep);
  }

 private:
  void rebuild() {
    if (list_) lv_obj_delete(list_);
    list_ = ui::makeList(layout_.content);

    char buf[48];
    snprintf(buf, sizeof(buf), "TASKS - %s", filterName(filter_));
    lv_label_set_text(layout_.title, buf);

    if (!store().writable()) {
      lv_obj_t* warn = lv_list_add_text(list_, "");
      lv_label_set_long_mode(warn, LV_LABEL_LONG_WRAP);
      lv_obj_set_style_bg_color(warn, lv_color_hex(theme::BG), 0);
      lv_obj_set_style_text_color(warn, lv_color_hex(theme::DANGER), 0);
      String msg = String(storage::resultText(store().lastLoadResult()));
      if (store().lastLoadResult() == storage::Result::ParseError) {
        msg += ".\ntasks.json was not changed. Fix or delete it on a PC.";
      } else {
        msg += ".\nInsert the card, then open Tasks again.";
      }
      lv_label_set_text(warn, msg.c_str());
    }

    ui::addItem(list_, group(), LV_SYMBOL_PLUS, "New task", onNew, this);
    snprintf(buf, sizeof(buf), "Show: %s (%u pending)", filterName(filter_), (unsigned)store().pendingCount());
    ui::addItem(list_, group(), LV_SYMBOL_SHUFFLE, buf, onFilter, this);

    auto& items = store().all();
    std::vector<size_t> v = store().view(filter_);
    if (v.empty()) {
      lv_obj_t* empty = lv_list_add_text(list_, "No tasks");
      lv_obj_set_style_bg_color(empty, lv_color_hex(theme::BG), 0);
      lv_obj_set_style_text_color(empty, lv_color_hex(theme::MUTED), 0);
    }
    for (size_t i : v) {
      const Task& t = items[i];
      String label = t.title;
      if (t.deadline.length()) label += "  " + t.deadline.substring(5, 10);  // MM-DD
      lv_obj_t* btn = ui::addItem(list_, group(), t.done() ? LV_SYMBOL_OK : LV_SYMBOL_BULLET,
                                  label.c_str(), onOpen, (void*)(uintptr_t)t.id);
      styleTaskItem(btn, t);
    }
  }

  static void onNew(lv_event_t*) {
    if (!store().writable()) {
      ui::showMessage("TASKS", "Cannot add tasks:\n" + String(storage::resultText(store().lastLoadResult())));
      return;
    }
    ui::editText("NEW TASK", "", 60, ui::TextKind::SingleLine, [](const String& v) {
      if (v.isEmpty()) return;
      Task& t = store().add(v);
      uint32_t id = t.id;
      if (saveOrWarn()) screens::open<TaskDetailScreen>(id);
    });
  }
  static void onFilter(lv_event_t* e) {
    auto* self = static_cast<TaskListScreen*>(lv_event_get_user_data(e));
    self->filter_ = (Filter)(((int)self->filter_ + 1) % 3);
    // List tidak boleh dihapus di dalam callback tombolnya sendiri: tunda.
    lv_async_call(asyncRebuild, self);
  }
  static void asyncRebuild(void* p) {
    auto* self = static_cast<TaskListScreen*>(p);
    if (screens::top() != self) return;   // halaman sudah berganti
    self->rebuild();
    ui::focusIndex(self->list_, self->group(), 1);
  }
  static void onOpen(lv_event_t* e) {
    uint32_t id = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    screens::open<TaskDetailScreen>(id);
  }

  ui::Layout layout_{};
  lv_obj_t* list_ = nullptr;
  Filter filter_ = Filter::Pending;
};

void open() {
  // Muat ulang bila belum pernah dimuat atau SD baru tersedia setelah boot.
  if (!store().loaded() ||
      (store().lastLoadResult() == storage::Result::NotMounted && storage::available())) {
    store().load();
  }
  screens::open<TaskListScreen>();
}

}  // namespace tasks
