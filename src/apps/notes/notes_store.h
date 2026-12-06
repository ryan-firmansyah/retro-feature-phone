// Model data Notes + persistensi ke /RETROPHONE/APPS/NOTES/notes.json.
#pragma once
#include <Arduino.h>
#include <vector>
#include "core/storage_manager.h"

namespace notes {

struct Note {
  uint32_t id = 0;
  String title;
  String body;
  String updated;   // "YYYY-MM-DD HH:MM" bila jam valid, selain itu kosong
};

class Store {
 public:
  storage::Result load();
  storage::Result save();
  bool writable() const { return writable_; }
  bool loaded() const { return loaded_; }
  storage::Result lastLoadResult() const { return loadResult_; }

  std::vector<Note>& all() { return items_; }
  Note* find(uint32_t id);
  Note& add(const String& title);
  bool remove(uint32_t id);
  void touch(Note& n);          // perbarui waktu ubah
  std::vector<size_t> view() const;   // terbaru dulu

 private:
  std::vector<Note> items_;
  uint32_t nextId_ = 1;
  bool writable_ = false;
  bool loaded_ = false;
  storage::Result loadResult_ = storage::Result::NotMounted;
};

Store& store();

}  // namespace notes
