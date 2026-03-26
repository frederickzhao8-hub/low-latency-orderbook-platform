#pragma once

#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

#include "model/side.hpp"

namespace llob::model {

using Price = std::int64_t;
using Quantity = std::uint64_t;

constexpr Price kPriceScale = 100;

inline std::uint64_t epoch_millis_now() {
  return static_cast<std::uint64_t>(
    std::chrono::duration_cast<std::chrono::milliseconds>(
      std::chrono::system_clock::now().time_since_epoch())
      .count());
}

inline Price price_to_ticks(double price) {
  return static_cast<Price>(price * static_cast<double>(kPriceScale) + 0.5);
}

inline double ticks_to_price(Price ticks) {
  return static_cast<double>(ticks) / static_cast<double>(kPriceScale);
}

struct OrderRequest {
  std::string symbol{"DEMO"};
  Side side{Side::Buy};
  double price{0.0};
  Quantity quantity{0};
};

struct CancelOrderRequest {
  std::string symbol{"DEMO"};
  std::string order_id;
};

struct Order {
  std::string order_id;
  std::string symbol;
  Side side{Side::Buy};
  Price price_ticks{0};
  Quantity quantity{0};
  Quantity remaining{0};
  std::uint64_t sequence{0};
  std::uint64_t accepted_at_ms{0};
};

struct OrderValidationResult {
  bool valid{false};
  std::string reason;
};

struct CancelValidationResult {
  bool valid{false};
  std::string reason;
};

struct OrderSummary {
  std::string order_id;
  std::string symbol;
  std::string side;
  double price{0.0};
  Quantity quantity{0};
  Quantity remaining{0};
  std::uint64_t sequence{0};
  std::uint64_t accepted_at_ms{0};
};

}  // namespace llob::model
