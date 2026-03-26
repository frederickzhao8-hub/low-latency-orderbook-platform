#pragma once

#include <string>

#include <nlohmann/json.hpp>

#include "model/event.hpp"
#include "model/metrics.hpp"
#include "model/order.hpp"
#include "model/price_level.hpp"
#include "model/responses.hpp"
#include "model/trade.hpp"

namespace llob::model {

void to_json(nlohmann::json& json, const OrderSummary& order);
void to_json(nlohmann::json& json, const PriceLevel& level);
void to_json(nlohmann::json& json, const OrderBookSnapshot& snapshot);
void to_json(nlohmann::json& json, const Trade& trade);
void to_json(nlohmann::json& json, const MetricsSnapshot& metrics);
void to_json(nlohmann::json& json, const Event& event);
void to_json(nlohmann::json& json, const OrderSubmissionResult& result);
void to_json(nlohmann::json& json, const OrderCancellationResult& result);

}  // namespace llob::model

namespace llob::transport {

void from_json(const nlohmann::json& json, model::OrderRequest& request);
void from_json(const nlohmann::json& json, model::CancelOrderRequest& request);

std::string stringify(const nlohmann::json& json);

}  // namespace llob::transport
