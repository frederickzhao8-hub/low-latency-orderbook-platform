#pragma once

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <vector>

namespace llob::metrics {

struct LatencySummary {
  std::uint64_t p50_us{0};
  std::uint64_t p95_us{0};
  std::uint64_t p99_us{0};
};

class LatencyRecorder {
 public:
  explicit LatencyRecorder(std::size_t capacity = 4096);

  void record(std::uint64_t latency_us);
  [[nodiscard]] LatencySummary snapshot() const;

 private:
  std::uint64_t percentile(std::vector<std::uint64_t> values, double q) const;

  std::size_t capacity_;
  mutable std::mutex mutex_;
  std::vector<std::uint64_t> samples_;
  std::size_t next_index_{0};
  bool filled_{false};
};

}  // namespace llob::metrics
