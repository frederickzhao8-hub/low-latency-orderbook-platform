#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>
#include <deque>
#include <mutex>

namespace llob::metrics {

class ThroughputCounters {
 public:
  ThroughputCounters() = default;

  void record_order();
  void record_event_broadcast();
  void add_trades(std::uint64_t count);
  void set_connected_clients(std::uint64_t count);

  [[nodiscard]] std::uint64_t orders_processed() const;
  [[nodiscard]] std::uint64_t trades_executed() const;
  [[nodiscard]] std::uint64_t event_broadcast_count() const;
  [[nodiscard]] std::uint64_t connected_clients() const;
  [[nodiscard]] double current_orders_per_second() const;
  [[nodiscard]] double current_events_per_second() const;

 private:
  double rolling_rate(std::deque<std::chrono::steady_clock::time_point>& samples) const;
  void trim(std::deque<std::chrono::steady_clock::time_point>& samples,
            const std::chrono::steady_clock::time_point& now) const;

  mutable std::mutex mutex_;
  mutable std::deque<std::chrono::steady_clock::time_point> order_samples_;
  mutable std::deque<std::chrono::steady_clock::time_point> event_samples_;
  std::atomic<std::uint64_t> orders_processed_{0};
  std::atomic<std::uint64_t> trades_executed_{0};
  std::atomic<std::uint64_t> event_broadcast_count_{0};
  std::atomic<std::uint64_t> connected_clients_{0};
};

}  // namespace llob::metrics
