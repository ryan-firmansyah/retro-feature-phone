#include "calendar_store.h"
#include <algorithm>

namespace calendar {

static Store s_store;
Store& store() { return s_store; }

storage::Result Store::load() {
  items_.clear();
  nextId_ = 1;
  loaded_ = true;
  JsonDocument doc;
  loadResult_ = storage::readJson(storage::path::EVENTS, doc);
  if (loadResult_ == storage::Result::NotFound) {
    writable_ = true;   // file dibuat saat simpan pertama
    return loadResult_;
  }
  if (loadResult_ != storage::Result::Ok) {
    writable_ = false;  // jangan menimpa file yang gagal dibaca
    Serial.printf("[calendar] load: %s\n", storage::resultText(loadResult_));
    return loadResult_;
  }
  for (JsonObject o : doc["events"].as<JsonArray>()) {
    Event e;
    e.id = o["id"] | 0;
    e.date = o["date"] | "";
    e.time = o["time"] | "";
    e.title = o["title"] | "";
    if (e.id == 0) e.id = nextId_;
    nextId_ = std::max(nextId_, e.id + 1);
    items_.push_back(e);
  }
  writable_ = true;
  Serial.printf("[calendar] %u event dimuat\n", (unsigned)items_.size());
  return loadResult_;
}

storage::Result Store::save() {
  if (!storage::available()) return storage::Result::NotMounted;
  if (!writable_) return loadResult_;
  JsonDocument doc;
  JsonArray arr = doc["events"].to<JsonArray>();
  for (const Event& e : items_) {
    JsonObject o = arr.add<JsonObject>();
    o["id"] = e.id;
    o["date"] = e.date;
    o["time"] = e.time;
    o["title"] = e.title;
  }
  storage::Result r = storage::writeJson(storage::path::EVENTS, doc);
  Serial.printf("[calendar] simpan %u event: %s\n", (unsigned)items_.size(), storage::resultText(r));
  return r;
}

Event* Store::find(uint32_t id) {
  for (Event& e : items_) if (e.id == id) return &e;
  return nullptr;
}

Event& Store::add(const String& date, const String& title) {
  Event e;
  e.id = nextId_++;
  e.date = date;
  e.title = title;
  items_.push_back(e);
  return items_.back();
}

bool Store::remove(uint32_t id) {
  for (size_t i = 0; i < items_.size(); i++) {
    if (items_[i].id == id) { items_.erase(items_.begin() + i); return true; }
  }
  return false;
}

std::vector<size_t> Store::onDate(const String& date) const {
  std::vector<size_t> idx;
  for (size_t i = 0; i < items_.size(); i++) if (items_[i].date == date) idx.push_back(i);
  std::stable_sort(idx.begin(), idx.end(), [this](size_t a, size_t b) {
    const Event& x = items_[a];
    const Event& y = items_[b];
    if (x.time != y.time) return x.time < y.time;   // "" (sepanjang hari) < "HH:MM"
    return x.id < y.id;
  });
  return idx;
}

size_t Store::countOn(const String& date) const {
  size_t n = 0;
  for (const Event& e : items_) if (e.date == date) n++;
  return n;
}

}  // namespace calendar
