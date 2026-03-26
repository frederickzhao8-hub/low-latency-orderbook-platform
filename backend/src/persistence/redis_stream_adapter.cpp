#include "persistence/redis_stream_adapter.hpp"

#include <spdlog/spdlog.h>

namespace llob::persistence {

RedisStreamAdapter::RedisStreamAdapter(RedisConfig config) : config_(std::move(config)) {}

bool RedisStreamAdapter::enabled() const {
  return config_.enabled;
}

void RedisStreamAdapter::append(const model::Event& event) {
  if (!config_.enabled) {
    return;
  }

  // This demo keeps Redis optional and non-blocking for the default local path.
  // A production adapter would batch XADD calls on a dedicated writer connection.
  spdlog::warn("Redis stream adapter is enabled but uses a placeholder implementation. Event seq={} type={}",
               event.sequence,
               static_cast<int>(event.type));
}

}  // namespace llob::persistence
