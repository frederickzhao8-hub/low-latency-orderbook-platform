#pragma once

#include <optional>
#include <string_view>

namespace llob::model {

enum class Side {
  Buy,
  Sell,
};

inline std::string_view to_string(Side side) {
  return side == Side::Buy ? "buy" : "sell";
}

inline std::optional<Side> side_from_string(std::string_view raw) {
  if (raw == "buy" || raw == "BUY") {
    return Side::Buy;
  }

  if (raw == "sell" || raw == "SELL") {
    return Side::Sell;
  }

  return std::nullopt;
}

}  // namespace llob::model
