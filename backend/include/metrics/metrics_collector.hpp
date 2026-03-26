#pragma once

#include <cstddef>
#include <cstdint>

#include "metrics/latency_recorder.hpp"
#include "metrics/throughput_counters.hpp"
#include "model/metrics.hpp"
#include "model/order.hpp"

namespace llob::metrics {

class MetricsCollector {
 public:
  explicit MetricsCollector(std::size_t latency_capacity = 4096);

  void record_order_latency(std::uint64_t latency_us);
  void add_trades(std::uint64_t count);
  void record_event_broadcast();
  void set_connected_clients(std::uint64_t count);
  [[nodiscard]] model::MetricsSnapshot snapshot() const;

 private:
  LatencyRecorder latency_recorder_;
  ThroughputCounters throughput_counters_;
};

}  // namespace llob::metrics
