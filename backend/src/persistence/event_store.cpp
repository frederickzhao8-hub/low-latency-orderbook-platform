#include "persistence/event_store.hpp"

#include <algorithm>

namespace llob::persistence {

EventStore::EventStore(std::size_t capacity) : capacity_(capacity == 0 ? 1 : capacity), buffer_(capacity_) {}

void EventStore::append(const model::Event& event) {
  std::scoped_lock lock(mutex_);
  buffer_[head_] = event;
  head_ = (head_ + 1) % capacity_;
  if (head_ == 0) {
    filled_ = true;
  }
}

std::vector<model::Event> EventStore::recent(std::size_t limit) const {
  std::scoped_lock lock(mutex_);

  const auto available = filled_ ? capacity_ : head_;
  const auto count = std::min(limit, available);

  std::vector<model::Event> events;
  events.reserve(count);

  for (std::size_t offset = 0; offset < count; ++offset) {
    const auto index = (head_ + capacity_ - count + offset) % capacity_;
    events.push_back(buffer_[index]);
  }

  return events;
}

}  // namespace llob::persistence
