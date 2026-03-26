#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <random>
#include <vector>

#include "engine/matching_engine.hpp"
#include "metrics/latency_recorder.hpp"

namespace {

llob::model::Order make_order(std::uint64_t sequence,
                              llob::model::Side side,
                              double price,
                              llob::model::Quantity quantity) {
  return llob::model::Order{
    .order_id = "bench-" + std::to_string(sequence),
    .symbol = "DEMO",
    .side = side,
    .price_ticks = llob::model::price_to_ticks(price),
    .quantity = quantity,
    .remaining = quantity,
    .sequence = sequence,
    .accepted_at_ms = llob::model::epoch_millis_now(),
  };
}

}  // namespace

int main(int argc, char** argv) {
  const std::size_t order_count = argc > 1 ? static_cast<std::size_t>(std::stoull(argv[1])) : 200000;
  llob::engine::MatchingEngine engine("DEMO", 10);
  llob::metrics::LatencyRecorder latency(8192);

  std::mt19937_64 rng(42);
  std::uniform_int_distribution<int> side_distribution(0, 1);
  std::uniform_int_distribution<int> spread_distribution(-8, 8);
  std::uniform_int_distribution<int> quantity_distribution(1, 5);

  const auto benchmark_start = std::chrono::steady_clock::now();

  for (std::size_t index = 0; index < order_count; ++index) {
    const auto side = side_distribution(rng) == 0 ? llob::model::Side::Buy : llob::model::Side::Sell;
    const auto price = 30000.0 + static_cast<double>(spread_distribution(rng));
    const auto quantity = static_cast<llob::model::Quantity>(quantity_distribution(rng));

    const auto start = std::chrono::steady_clock::now();
    auto result = engine.process(make_order(index + 1, side, price, quantity));
    const auto end = std::chrono::steady_clock::now();

    latency.record(static_cast<std::uint64_t>(
      std::chrono::duration_cast<std::chrono::microseconds>(end - start).count()));

    (void)result;
  }

  const auto benchmark_end = std::chrono::steady_clock::now();
  const auto seconds = std::chrono::duration_cast<std::chrono::duration<double>>(benchmark_end - benchmark_start).count();
  const auto summary = latency.snapshot();

  std::cout << "low-latency-orderbook benchmark\n";
  std::cout << "orders_processed=" << order_count << '\n';
  std::cout << "elapsed_seconds=" << std::fixed << std::setprecision(4) << seconds << '\n';
  std::cout << "throughput_orders_per_sec=" << std::fixed << std::setprecision(2)
            << (static_cast<double>(order_count) / seconds) << '\n';
  std::cout << "latency_p50_us=" << summary.p50_us << '\n';
  std::cout << "latency_p95_us=" << summary.p95_us << '\n';
  std::cout << "latency_p99_us=" << summary.p99_us << '\n';

  return 0;
}
