#pragma once

#include <cstdint>

namespace llob::model {

struct MetricsSnapshot {
  std::uint64_t p50_latency_us{0};
  std::uint64_t p95_latency_us{0};
  std::uint64_t p99_latency_us{0};
  std::uint64_t orders_processed{0};
  std::uint64_t trades_executed{0};
  std::uint64_t event_broadcast_count{0};
  std::uint64_t connected_websocket_clients{0};
  double current_orders_per_second{0.0};
  double current_events_per_second{0.0};
  std::uint64_t last_update_ms{0};
};

}  // namespace llob::model
