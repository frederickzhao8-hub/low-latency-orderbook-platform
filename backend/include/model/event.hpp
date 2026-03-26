#pragma once

#include <cstdint>
#include <string>

#include <nlohmann/json.hpp>

namespace llob::model {

enum class EventType {
  OrderAccepted,
  OrderRejected,
  OrderCancelled,
  OrderBookUpdated,
  TradeExecuted,
  MetricsUpdated,
};

inline std::string_view to_string(EventType type) {
  switch (type) {
    case EventType::OrderAccepted:
      return "order_accepted";
    case EventType::OrderRejected:
      return "order_rejected";
    case EventType::OrderCancelled:
      return "order_cancelled";
    case EventType::OrderBookUpdated:
      return "order_book_updated";
    case EventType::TradeExecuted:
      return "trade_executed";
    case EventType::MetricsUpdated:
      return "metrics_updated";
  }

  return "unknown";
}

struct Event {
  std::uint64_t sequence{0};
  EventType type{EventType::OrderAccepted};
  std::string symbol{"DEMO"};
  std::uint64_t timestamp_ms{0};
  nlohmann::json payload;
};

}  // namespace llob::model
