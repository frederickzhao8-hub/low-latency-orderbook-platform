#include "transport/json.hpp"

#include <stdexcept>

namespace llob::model {

namespace {

nlohmann::json price_levels_json(const std::vector<PriceLevel>& levels) {
  auto json = nlohmann::json::array();
  for (const auto& level : levels) {
    json.push_back(level);
  }
  return json;
}

nlohmann::json trades_json(const std::vector<Trade>& trades) {
  auto json = nlohmann::json::array();
  for (const auto& trade : trades) {
    json.push_back(trade);
  }
  return json;
}

}  // namespace

void to_json(nlohmann::json& json, const OrderSummary& order) {
  json = {
    {"order_id", order.order_id},
    {"symbol", order.symbol},
    {"side", order.side},
    {"price", order.price},
    {"quantity", order.quantity},
    {"remaining", order.remaining},
    {"sequence", order.sequence},
    {"accepted_at_ms", order.accepted_at_ms},
  };
}

void to_json(nlohmann::json& json, const PriceLevel& level) {
  json = {
    {"price", level.price},
    {"quantity", level.quantity},
    {"order_count", level.order_count},
  };
}

void to_json(nlohmann::json& json, const OrderBookSnapshot& snapshot) {
  json = {
    {"symbol", snapshot.symbol},
    {"sequence", snapshot.sequence},
    {"bids", price_levels_json(snapshot.bids)},
    {"asks", price_levels_json(snapshot.asks)},
    {"best_bid", snapshot.best_bid},
    {"best_ask", snapshot.best_ask},
    {"spread", snapshot.spread},
    {"updated_at_ms", snapshot.updated_at_ms},
  };

  if (snapshot.mid_price.has_value()) {
    json["mid_price"] = snapshot.mid_price.value();
  } else {
    json["mid_price"] = nullptr;
  }
}

void to_json(nlohmann::json& json, const Trade& trade) {
  json = {
    {"trade_id", trade.trade_id},
    {"symbol", trade.symbol},
    {"buy_order_id", trade.buy_order_id},
    {"sell_order_id", trade.sell_order_id},
    {"price", trade.price},
    {"quantity", trade.quantity},
    {"aggressor_side", model::to_string(trade.aggressor_side)},
    {"sequence", trade.sequence},
    {"timestamp_ms", trade.timestamp_ms},
  };
}

void to_json(nlohmann::json& json, const MetricsSnapshot& metrics) {
  json = {
    {"p50_latency_us", metrics.p50_latency_us},
    {"p95_latency_us", metrics.p95_latency_us},
    {"p99_latency_us", metrics.p99_latency_us},
    {"orders_processed", metrics.orders_processed},
    {"trades_executed", metrics.trades_executed},
    {"event_broadcast_count", metrics.event_broadcast_count},
    {"connected_websocket_clients", metrics.connected_websocket_clients},
    {"current_orders_per_second", metrics.current_orders_per_second},
    {"current_events_per_second", metrics.current_events_per_second},
    {"last_update_ms", metrics.last_update_ms},
  };
}

void to_json(nlohmann::json& json, const Event& event) {
  json = {
    {"sequence", event.sequence},
    {"type", model::to_string(event.type)},
    {"symbol", event.symbol},
    {"timestamp_ms", event.timestamp_ms},
    {"payload", event.payload},
  };
}

void to_json(nlohmann::json& json, const OrderSubmissionResult& result) {
  json = {
    {"accepted", result.accepted},
    {"reason", result.reason},
    {"order", result.order},
    {"trades", trades_json(result.trades)},
    {"orderbook", result.orderbook},
    {"metrics", result.metrics},
    {"processing_latency_us", result.processing_latency_us},
  };
}

void to_json(nlohmann::json& json, const OrderCancellationResult& result) {
  json = {
    {"cancelled", result.cancelled},
    {"reason", result.reason},
    {"order", result.order},
    {"orderbook", result.orderbook},
    {"metrics", result.metrics},
    {"processing_latency_us", result.processing_latency_us},
  };
}

}  // namespace llob::model

namespace llob::transport {

void from_json(const nlohmann::json& json, model::OrderRequest& request) {
  request.symbol = json.value("symbol", "DEMO");
  request.price = json.at("price").get<double>();
  request.quantity = json.at("quantity").get<model::Quantity>();

  const auto side_raw = json.at("side").get<std::string>();
  const auto parsed_side = model::side_from_string(side_raw);
  if (!parsed_side.has_value()) {
    throw std::invalid_argument("side must be buy or sell");
  }

  request.side = parsed_side.value();
}

void from_json(const nlohmann::json& json, model::CancelOrderRequest& request) {
  request.symbol = json.value("symbol", "DEMO");
  request.order_id = json.at("orderId").get<std::string>();
}

std::string stringify(const nlohmann::json& json) {
  return json.dump();
}

}  // namespace llob::transport
