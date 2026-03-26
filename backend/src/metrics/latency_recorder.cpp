#include "metrics/latency_recorder.hpp"

#include <algorithm>
#include <cmath>

namespace llob::metrics {

LatencyRecorder::LatencyRecorder(std::size_t capacity)
    : capacity_(capacity == 0 ? 1 : capacity), samples_(capacity_, 0) {}

void LatencyRecorder::record(std::uint64_t latency_us) {
  std::scoped_lock lock(mutex_);
  samples_[next_index_] = latency_us;
  next_index_ = (next_index_ + 1) % capacity_;
  if (next_index_ == 0) {
    filled_ = true;
  }
}

LatencySummary LatencyRecorder::snapshot() const {
  std::vector<std::uint64_t> values;
  {
    std::scoped_lock lock(mutex_);
    const auto active_count = filled_ ? capacity_ : next_index_;
    values.assign(samples_.begin(), samples_.begin() + static_cast<std::ptrdiff_t>(active_count));
  }

  if (values.empty()) {
    return {};
  }

  return {
    .p50_us = percentile(values, 0.50),
    .p95_us = percentile(values, 0.95),
    .p99_us = percentile(std::move(values), 0.99),
  };
}

std::uint64_t LatencyRecorder::percentile(std::vector<std::uint64_t> values, double q) const {
  if (values.empty()) {
    return 0;
  }

  const auto index = static_cast<std::size_t>(
    std::clamp(std::ceil((static_cast<double>(values.size()) * q)) - 1.0,
               0.0,
               static_cast<double>(values.size() - 1)));
  std::nth_element(values.begin(), values.begin() + static_cast<std::ptrdiff_t>(index), values.end());
  return values[index];
}

}  // namespace llob::metrics
