#pragma once

#include <cstddef>
#include <mutex>
#include <vector>

#include "model/event.hpp"

namespace llob::persistence {

class EventStore {
 public:
  explicit EventStore(std::size_t capacity = 2048);

  void append(const model::Event& event);
  [[nodiscard]] std::vector<model::Event> recent(std::size_t limit) const;

 private:
  std::size_t capacity_;
  mutable std::mutex mutex_;
  std::vector<model::Event> buffer_;
  std::size_t head_{0};
  bool filled_{false};
};

}  // namespace llob::persistence
