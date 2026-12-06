// Model data Calendar + persistensi ke /RETROPHONE/APPS/CALENDAR/events.json.
#pragma once
#include <Arduino.h>
#include <vector>
#include "core/storage_manager.h"

namespace calendar {

struct Event {
  uint32_t id = 0;
  String date;    // "YYYY-MM-DD"
  String time;    // "HH:MM" atau kosong = sepanjang hari
  String title;
};

class Store {
 public:
  storage::Result load();
  storage::Result save();
  bool writable() const { return writable_; }
  bool loaded() const { return loaded_; }
  storage::Result lastLoadResult() const { return loadResult_; }

  std::vector<Event>& all() { return items_; }
  Event* find(uint32_t id);
  Event& add(const String& date, const String& title);
  bool remove(uint32_t id);

  // Indeks event pada tanggal itu, urut jam (sepanjang hari lebih dulu), lalu id.
  std::vector<size_t> onDate(const String& date) const;
  size_t countOn(const String& date) const;

 private:
  std::vector<Event> items_;
  uint32_t nextId_ = 1;
  bool writable_ = false;
  bool loaded_ = false;
  storage::Result loadResult_ = storage::Result::NotMounted;
};

Store& store();

}  // namespace calendar
