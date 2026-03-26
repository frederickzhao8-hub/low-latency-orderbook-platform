#pragma once

#include <cstdint>
#include <string>

#include "model/order.hpp"
#include "model/side.hpp"

namespace llob::model {

struct Trade {
  std::string trade_id;
  std::string symbol;
  std::string buy_order_id;
  std::string sell_order_id;
  double price{0.0};
  Quantity quantity{0};
  Side aggressor_side{Side::Buy};
  std::uint64_t sequence{0};
  std::uint64_t timestamp_ms{0};
};

}  // namespace llob::model
