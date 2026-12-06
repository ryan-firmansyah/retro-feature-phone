#include "notes_store.h"
#include <algorithm>
#include "core/time_service.h"

namespace notes {

static Store s_store;
Store& store() { return s_store; }

storage::Result Store::load() {
  items_.clear();
  nextId_ = 1;
  loaded_ = true;
  JsonDocument doc;
  loadResult_ = storage::readJson(storage::path::NOTES, doc);
  if (loadResult_ == storage::Result::NotFound) {
    writable_ = true;
    return loadResult_;
  }
  if (loadResult_ != storage::Result::Ok) {
    writable_ = false;
    Serial.printf("[notes] load: %s\n", storage::resultText(loadResult_));
    return loadResult_;
  }
  for (JsonObject o : doc["notes"].as<JsonArray>()) {
    Note n;
    n.id = o["id"] | 0;
    n.title = o["title"] | "";
    n.body = o["body"] | "";
    n.updated = o["updated"] | "";
    if (n.id == 0) n.id = nextId_;
    nextId_ = std::max(nextId_, n.id + 1);
    items_.push_back(n);
  }
  writable_ = true;
  Serial.printf("[notes] %u catatan dimuat\n", (unsigned)items_.size());
  return loadResult_;
}

storage::Result Store::save() {
  if (!storage::available()) return storage::Result::NotMounted;
  if (!writable_) return loadResult_;
  JsonDocument doc;
  JsonArray arr = doc["notes"].to<JsonArray>();
  for (const Note& n : items_) {
    JsonObject o = arr.add<JsonObject>();
    o["id"] = n.id;
    o["title"] = n.title;
    o["body"] = n.body;
    o["updated"] = n.updated;
  }
  storage::Result r = storage::writeJson(storage::path::NOTES, doc);
  Serial.printf("[notes] simpan %u catatan: %s\n", (unsigned)items_.size(), storage::resultText(r));
  return r;
}

Note* Store::find(uint32_t id) {
  for (Note& n : items_) if (n.id == id) return &n;
  return nullptr;
}

Note& Store::add(const String& title) {
  Note n;
  n.id = nextId_++;
  n.title = title;
  items_.push_back(n);
  touch(items_.back());
  return items_.back();
}

bool Store::remove(uint32_t id) {
  for (size_t i = 0; i < items_.size(); i++) {
    if (items_[i].id == id) { items_.erase(items_.begin() + i); return true; }
  }
  return false;
}

void Store::touch(Note& n) { n.updated = timesvc::stamp(); }

std::vector<size_t> Store::view() const {
  std::vector<size_t> idx(items_.size());
  for (size_t i = 0; i < idx.size(); i++) idx[i] = i;
  // Terbaru dulu: urut waktu ubah, lalu id (id lebih besar = dibuat lebih akhir).
  std::stable_sort(idx.begin(), idx.end(), [this](size_t a, size_t b) {
    const Note& x = items_[a];
    const Note& y = items_[b];
    if (x.updated != y.updated) return x.updated > y.updated;
    return x.id > y.id;
  });
  return idx;
}

}  // namespace notes
