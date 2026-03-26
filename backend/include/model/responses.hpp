#pragma once

#include <string>
#include <vector>

#include "model/metrics.hpp"
#include "model/order.hpp"
#include "model/price_level.hpp"
#include "model/trade.hpp"

namespace llob::model {

struct OrderSubmissionResult {
  bool accepted{false};
  std::string reason;
  OrderSummary order;
  std::vector<Trade> trades;
  OrderBookSnapshot orderbook;
  MetricsSnapshot metrics;
  std::uint64_t processing_latency_us{0};
};

struct OrderCancellationResult {
  bool cancelled{false};
  std::string reason;
  OrderSummary order;
  OrderBookSnapshot orderbook;
  MetricsSnapshot metrics;
  std::uint64_t processing_latency_us{0};
};

}  // namespace llob::model
