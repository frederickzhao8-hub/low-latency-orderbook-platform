#pragma once

#include <memory>
#include <string>

#include "model/event.hpp"

namespace llob::persistence {

struct RedisConfig {
  bool enabled{false};
  std::string host{"redis"};
  std::uint16_t port{6379};
  std::string stream_name{"orderbook_events"};
};

class RedisStreamAdapter {
 public:
  explicit RedisStreamAdapter(RedisConfig config);

  [[nodiscard]] bool enabled() const;
  void append(const model::Event& event);

 private:
  RedisConfig config_;
};

}  // namespace llob::persistence
