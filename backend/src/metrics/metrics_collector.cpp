#include "metrics/metrics_collector.hpp"

namespace llob::metrics {

MetricsCollector::MetricsCollector(std::size_t latency_capacity) : latency_recorder_(latency_capacity) {}

void MetricsCollector::record_order_latency(std::uint64_t latency_us) {
  latency_recorder_.record(latency_us);
  throughput_counters_.record_order();
}

void MetricsCollector::add_trades(std::uint64_t count) {
  throughput_counters_.add_trades(count);
}

void MetricsCollector::record_event_broadcast() {
  throughput_counters_.record_event_broadcast();
}

void MetricsCollector::set_connected_clients(std::uint64_t count) {
  throughput_counters_.set_connected_clients(count);
}

model::MetricsSnapshot MetricsCollector::snapshot() const {
  const auto latency = latency_recorder_.snapshot();

  return {
    .p50_latency_us = latency.p50_us,
    .p95_latency_us = latency.p95_us,
    .p99_latency_us = latency.p99_us,
    .orders_processed = throughput_counters_.orders_processed(),
    .trades_executed = throughput_counters_.trades_executed(),
    .event_broadcast_count = throughput_counters_.event_broadcast_count(),
    .connected_websocket_clients = throughput_counters_.connected_clients(),
    .current_orders_per_second = throughput_counters_.current_orders_per_second(),
    .current_events_per_second = throughput_counters_.current_events_per_second(),
    .last_update_ms = model::epoch_millis_now(),
  };
}

}  // namespace llob::metrics
