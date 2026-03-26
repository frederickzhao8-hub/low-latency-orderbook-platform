#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace llob::model {

struct PriceLevel {
  double price{0.0};
  std::uint64_t quantity{0};
  std::size_t order_count{0};
};

struct OrderBookSnapshot {
  std::string symbol{"DEMO"};
  std::uint64_t sequence{0};
  std::vector<PriceLevel> bids;
  std::vector<PriceLevel> asks;
  double best_bid{0.0};
  double best_ask{0.0};
  double spread{0.0};
  std::optional<double> mid_price;
  std::uint64_t updated_at_ms{0};
};

}  // namespace llob::model
