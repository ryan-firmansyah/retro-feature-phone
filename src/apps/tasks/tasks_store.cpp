#include "tasks_store.h"
#include <algorithm>

namespace tasks {

static Store s_store;
Store& store() { return s_store; }

int priorityRank(const String& p) {
  if (p == "HIGH") return 0;
  if (p == "LOW") return 2;
  return 1;
}

const char* filterName(Filter f) {
  switch (f) {
    case Filter::Pending: return "Pending";
    case Filter::Completed: return "Completed";
    default: return "All";
  }
}

void Store::loadCategories() {
  categories_.clear();
  JsonDocument doc;
  storage::Result r = storage::readJson(storage::path::CATEGORIES, doc);
  if (r == storage::Result::Ok) {
    for (JsonVariant v : doc["categories"].as<JsonArray>()) {
      const char* c = v | "";
      if (*c) categories_.push_back(c);
    }
  }
  if (categories_.empty()) {
    categories_ = {"PERSONAL", "WORK", "PROJECT", "STUDY"};
    if (r == storage::Result::NotFound) {
      JsonDocument def;
      JsonArray arr = def["categories"].to<JsonArray>();
      for (auto& c : categories_) arr.add(c);
      storage::writeJson(storage::path::CATEGORIES, def);
    }
  }
}

storage::Result Store::load() {
  items_.clear();
  nextId_ = 1;
  loaded_ = true;
  loadCategories();

  JsonDocument doc;
  loadResult_ = storage::readJson(storage::path::TASKS, doc);
  if (loadResult_ == storage::Result::NotFound) {
    writable_ = true;   // file akan dibuat saat simpan pertama
    return loadResult_;
  }
  if (loadResult_ != storage::Result::Ok) {
    writable_ = false;
    Serial.printf("[tasks] load: %s\n", storage::resultText(loadResult_));
    return loadResult_;
  }
  for (JsonObject o : doc["tasks"].as<JsonArray>()) {
    Task t;
    t.id = o["id"] | 0;
    t.title = o["title"] | "";
    t.description = o["description"] | "";
    t.priority = o["priority"] | "MEDIUM";
    t.category = o["category"] | "";
    t.deadline = o["deadline"] | "";
    t.status = o["status"] | "PENDING";
    if (t.id == 0) t.id = nextId_;
    nextId_ = std::max(nextId_, t.id + 1);
    items_.push_back(t);
  }
  writable_ = true;
  Serial.printf("[tasks] %u tugas dimuat\n", (unsigned)items_.size());
  return loadResult_;
}

storage::Result Store::save() {
  if (!storage::available()) return storage::Result::NotMounted;
  if (!writable_) return loadResult_;  // jangan timpa file yang gagal dibaca
  JsonDocument doc;
  JsonArray arr = doc["tasks"].to<JsonArray>();
  for (const Task& t : items_) {
    JsonObject o = arr.add<JsonObject>();
    o["id"] = t.id;
    o["title"] = t.title;
    o["description"] = t.description;
    o["priority"] = t.priority;
    o["category"] = t.category;
    o["deadline"] = t.deadline;
    o["status"] = t.status;
  }
  storage::Result r = storage::writeJson(storage::path::TASKS, doc);
  Serial.printf("[tasks] simpan %u tugas: %s\n", (unsigned)items_.size(), storage::resultText(r));
  return r;
}

Task* Store::find(uint32_t id) {
  for (Task& t : items_) if (t.id == id) return &t;
  return nullptr;
}

Task& Store::add(const String& title) {
  Task t;
  t.id = nextId_++;
  t.title = title;
  t.category = categories_.empty() ? "" : categories_[0];
  items_.push_back(t);
  return items_.back();
}

bool Store::remove(uint32_t id) {
  for (size_t i = 0; i < items_.size(); i++) {
    if (items_[i].id == id) { items_.erase(items_.begin() + i); return true; }
  }
  return false;
}

std::vector<size_t> Store::view(Filter f) const {
  std::vector<size_t> idx;
  for (size_t i = 0; i < items_.size(); i++) {
    const Task& t = items_[i];
    if (f == Filter::Pending && t.done()) continue;
    if (f == Filter::Completed && !t.done()) continue;
    idx.push_back(i);
  }
  std::stable_sort(idx.begin(), idx.end(), [this](size_t a, size_t b) {
    const Task& x = items_[a];
    const Task& y = items_[b];
    if (x.done() != y.done()) return !x.done();
    int px = priorityRank(x.priority), py = priorityRank(y.priority);
    if (px != py) return px < py;
    // Deadline kosong diletakkan di belakang; format ISO bisa dibandingkan sebagai teks.
    if (x.deadline.isEmpty() != y.deadline.isEmpty()) return !x.deadline.isEmpty();
    return x.deadline < y.deadline;
  });
  return idx;
}

size_t Store::pendingCount() const {
  size_t n = 0;
  for (const Task& t : items_) if (!t.done()) n++;
  return n;
}

const Task* Store::nextPending() const {
  // Tugas belum selesai dengan deadline terdekat; bila tidak ada deadline,
  // ambil prioritas tertinggi.
  std::vector<size_t> v = view(Filter::Pending);
  const Task* best = nullptr;
  for (size_t i : v) {
    const Task& t = items_[i];
    if (t.deadline.isEmpty()) continue;
    if (!best || t.deadline < best->deadline) best = &t;
  }
  if (!best && !v.empty()) best = &items_[v[0]];
  return best;
}

}  // namespace tasks
