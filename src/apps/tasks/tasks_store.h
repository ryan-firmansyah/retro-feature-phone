// Model data Tasks + persistensi ke /RETROPHONE/APPS/TASKS/tasks.json (Bab 6.3).
#pragma once
#include <Arduino.h>
#include <vector>
#include "core/storage_manager.h"

namespace tasks {

struct Task {
  uint32_t id = 0;
  String title;
  String description;
  String priority = "MEDIUM";   // LOW / MEDIUM / HIGH
  String category;
  String deadline;              // "YYYY-MM-DD HH:MM" atau kosong
  String status = "PENDING";    // PENDING / COMPLETED
  bool done() const { return status == "COMPLETED"; }
};

enum class Filter : uint8_t { All, Pending, Completed };

class Store {
 public:
  // Memuat dari SD. NotFound dianggap daftar kosong (pemakaian pertama).
  storage::Result load();
  storage::Result save();

  // false bila data tidak boleh ditulis (SD tidak ada saat load, atau file rusak
  // — mencegah file rusak tertimpa data kosong).
  bool writable() const { return writable_; }
  storage::Result lastLoadResult() const { return loadResult_; }
  bool loaded() const { return loaded_; }

  std::vector<Task>& all() { return items_; }
  const std::vector<String>& categories() const { return categories_; }

  Task* find(uint32_t id);
  Task& add(const String& title);
  bool remove(uint32_t id);

  // Indeks item terurut: belum selesai dulu, prioritas tinggi dulu, deadline terdekat.
  std::vector<size_t> view(Filter f) const;
  size_t pendingCount() const;
  const Task* nextPending() const;

 private:
  void loadCategories();
  std::vector<Task> items_;
  std::vector<String> categories_;
  uint32_t nextId_ = 1;
  bool writable_ = false;
  bool loaded_ = false;
  storage::Result loadResult_ = storage::Result::NotMounted;
};

Store& store();

int priorityRank(const String& p);   // HIGH=0, MEDIUM=1, LOW=2
const char* filterName(Filter f);

}  // namespace tasks
