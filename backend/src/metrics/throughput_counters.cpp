#include "metrics/throughput_counters.hpp"

namespace llob::metrics {

namespace {

constexpr auto kRollingWindow = std::chrono::seconds(5);

}  // namespace

void ThroughputCounters::record_order() {
  const auto now = std::chrono::steady_clock::now();
  orders_processed_.fetch_add(1, std::memory_order_relaxed);

  std::scoped_lock lock(mutex_);
  order_samples_.push_back(now);
  trim(order_samples_, now);
}

void ThroughputCounters::record_event_broadcast() {
  const auto now = std::chrono::steady_clock::now();
  event_broadcast_count_.fetch_add(1, std::memory_order_relaxed);

  std::scoped_lock lock(mutex_);
  event_samples_.push_back(now);
  trim(event_samples_, now);
}

void ThroughputCounters::add_trades(std::uint64_t count) {
  trades_executed_.fetch_add(count, std::memory_order_relaxed);
}

void ThroughputCounters::set_connected_clients(std::uint64_t count) {
  connected_clients_.store(count, std::memory_order_relaxed);
}

std::uint64_t ThroughputCounters::orders_processed() const {
  return orders_processed_.load(std::memory_order_relaxed);
}

std::uint64_t ThroughputCounters::trades_executed() const {
  return trades_executed_.load(std::memory_order_relaxed);
}

std::uint64_t ThroughputCounters::event_broadcast_count() const {
  return event_broadcast_count_.load(std::memory_order_relaxed);
}

std::uint64_t ThroughputCounters::connected_clients() const {
  return connected_clients_.load(std::memory_order_relaxed);
}

double ThroughputCounters::current_orders_per_second() const {
  std::scoped_lock lock(mutex_);
  return rolling_rate(order_samples_);
}

double ThroughputCounters::current_events_per_second() const {
  std::scoped_lock lock(mutex_);
  return rolling_rate(event_samples_);
}

double ThroughputCounters::rolling_rate(std::deque<std::chrono::steady_clock::time_point>& samples) const {
  const auto now = std::chrono::steady_clock::now();
  trim(samples, now);
  return static_cast<double>(samples.size()) /
         std::chrono::duration_cast<std::chrono::duration<double>>(kRollingWindow).count();
}

void ThroughputCounters::trim(std::deque<std::chrono::steady_clock::time_point>& samples,
                              const std::chrono::steady_clock::time_point& now) const {
  while (!samples.empty() && (now - samples.front()) > kRollingWindow) {
    samples.pop_front();
  }
}

}  // namespace llob::metrics
