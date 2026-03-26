#include <gtest/gtest.h>

#include "metrics/metrics_collector.hpp"

TEST(MetricsCollectorTest, TracksLatencyAndCounters) {
  llob::metrics::MetricsCollector collector(16);

  collector.record_order_latency(10);
  collector.record_order_latency(20);
  collector.record_order_latency(30);
  collector.add_trades(2);
  collector.record_event_broadcast();
  collector.record_event_broadcast();
  collector.set_connected_clients(3);

  const auto snapshot = collector.snapshot();

  EXPECT_EQ(snapshot.orders_processed, 3U);
  EXPECT_EQ(snapshot.trades_executed, 2U);
  EXPECT_EQ(snapshot.event_broadcast_count, 2U);
  EXPECT_EQ(snapshot.connected_websocket_clients, 3U);
  EXPECT_EQ(snapshot.p50_latency_us, 20U);
  EXPECT_EQ(snapshot.p95_latency_us, 30U);
}
