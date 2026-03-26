#include "engine/matching_engine.hpp"

#include <algorithm>
#include <utility>

namespace llob::engine {

MatchingEngine::MatchingEngine(std::string symbol, std::size_t depth)
    : symbol_(std::move(symbol)), depth_(depth == 0 ? 10 : depth) {}

model::OrderValidationResult MatchingEngine::validate(const model::OrderRequest& request) const {
  if (request.symbol.empty()) {
    return {.valid = false, .reason = "symbol is required"};
  }

  if (request.price <= 0.0) {
    return {.valid = false, .reason = "price must be positive"};
  }

  if (request.quantity == 0) {
    return {.valid = false, .reason = "quantity must be positive"};
  }

  return {.valid = true, .reason = ""};
}

model::CancelValidationResult MatchingEngine::validate(const model::CancelOrderRequest& request) const {
  if (request.symbol.empty()) {
    return {.valid = false, .reason = "symbol is required"};
  }

  if (request.order_id.empty()) {
    return {.valid = false, .reason = "orderId is required"};
  }

  return {.valid = true, .reason = ""};
}

model::OrderSubmissionResult MatchingEngine::process(model::Order incoming) {
  model::OrderSubmissionResult result;
  result.accepted = true;
  result.order = to_summary(incoming);

  const auto trade_with_resting = [&](model::Order& resting, model::Price trade_price) {
    const auto matched_quantity = std::min(incoming.remaining, resting.remaining);
    incoming.remaining -= matched_quantity;
    resting.remaining -= matched_quantity;

    model::Trade trade{
      .trade_id = "T-" + std::to_string(next_trade_sequence_),
      .symbol = incoming.symbol,
      .buy_order_id = incoming.side == model::Side::Buy ? incoming.order_id : resting.order_id,
      .sell_order_id = incoming.side == model::Side::Sell ? incoming.order_id : resting.order_id,
      .price = model::ticks_to_price(trade_price),
      .quantity = matched_quantity,
      .aggressor_side = incoming.side,
      .sequence = next_trade_sequence_++,
      .timestamp_ms = model::epoch_millis_now(),
    };

    result.trades.push_back(trade);
    append_recent_trade(trade);
  };

  if (incoming.side == model::Side::Buy) {
    while (incoming.remaining > 0 && !asks_.empty()) {
      auto best_it = asks_.begin();
      if (incoming.price_ticks < best_it->first) {
        break;
      }

      auto& queue = best_it->second;
      auto resting_it = queue.begin();
      auto& resting = *resting_it;
      trade_with_resting(resting, best_it->first);

      if (resting.remaining == 0) {
        remove_order_index(resting.order_id);
        queue.erase(resting_it);
      }

      remove_price_level_if_empty(asks_, best_it);
    }

    if (incoming.remaining > 0) {
      auto iterator = add_resting_order(bids_, incoming);
      order_index_[iterator->order_id] = {
        .side = iterator->side,
        .price_ticks = iterator->price_ticks,
        .iterator = iterator,
      };
    }
  } else {
    while (incoming.remaining > 0 && !bids_.empty()) {
      auto best_it = bids_.begin();
      if (incoming.price_ticks > best_it->first) {
        break;
      }

      auto& queue = best_it->second;
      auto resting_it = queue.begin();
      auto& resting = *resting_it;
      trade_with_resting(resting, best_it->first);

      if (resting.remaining == 0) {
        remove_order_index(resting.order_id);
        queue.erase(resting_it);
      }

      remove_price_level_if_empty(bids_, best_it);
    }

    if (incoming.remaining > 0) {
      auto iterator = add_resting_order(asks_, incoming);
      order_index_[iterator->order_id] = {
        .side = iterator->side,
        .price_ticks = iterator->price_ticks,
        .iterator = iterator,
      };
    }
  }

  result.order = to_summary(incoming);
  ++last_book_sequence_;
  result.orderbook = snapshot();
  return result;
}

model::OrderCancellationResult MatchingEngine::cancel(const model::CancelOrderRequest& request) {
  model::OrderCancellationResult result;

  const auto validation = validate(request);
  if (!validation.valid) {
    result.reason = validation.reason;
    return result;
  }

  const auto index_it = order_index_.find(request.order_id);
  if (index_it == order_index_.end()) {
    result.reason = "order not found";
    result.orderbook = snapshot();
    return result;
  }

  const auto locator = index_it->second;

  if (locator.side == model::Side::Buy) {
    auto level_it = bids_.find(locator.price_ticks);
    if (level_it == bids_.end()) {
      result.reason = "order not found";
      result.orderbook = snapshot();
      return result;
    }

    result.order = to_summary(*locator.iterator);
    level_it->second.erase(locator.iterator);
    remove_price_level_if_empty(bids_, level_it);
  } else {
    auto level_it = asks_.find(locator.price_ticks);
    if (level_it == asks_.end()) {
      result.reason = "order not found";
      result.orderbook = snapshot();
      return result;
    }

    result.order = to_summary(*locator.iterator);
    level_it->second.erase(locator.iterator);
    remove_price_level_if_empty(asks_, level_it);
  }

  remove_order_index(request.order_id);
  result.cancelled = true;
  ++last_book_sequence_;
  result.orderbook = snapshot();
  return result;
}

model::OrderBookSnapshot MatchingEngine::snapshot() const {
  model::OrderBookSnapshot snapshot;
  snapshot.symbol = symbol_;
  snapshot.sequence = last_book_sequence_;
  snapshot.bids = top_levels(bids_);
  snapshot.asks = top_levels(asks_);
  snapshot.updated_at_ms = model::epoch_millis_now();

  if (!snapshot.bids.empty()) {
    snapshot.best_bid = snapshot.bids.front().price;
  }

  if (!snapshot.asks.empty()) {
    snapshot.best_ask = snapshot.asks.front().price;
  }

  if (snapshot.best_bid > 0.0 && snapshot.best_ask > 0.0) {
    snapshot.spread = snapshot.best_ask - snapshot.best_bid;
    snapshot.mid_price = (snapshot.best_ask + snapshot.best_bid) / 2.0;
  }

  return snapshot;
}

std::vector<model::Trade> MatchingEngine::recent_trades(std::size_t limit) const {
  const auto count = std::min(limit, recent_trades_.size());
  return std::vector<model::Trade>(recent_trades_.end() - static_cast<std::ptrdiff_t>(count), recent_trades_.end());
}

template <typename Book>
std::vector<model::PriceLevel> MatchingEngine::top_levels(const Book& book) const {
  std::vector<model::PriceLevel> levels;
  levels.reserve(depth_);

  for (auto it = book.begin(); it != book.end() && levels.size() < depth_; ++it) {
    std::uint64_t quantity = 0;
    for (const auto& order : it->second) {
      quantity += order.remaining;
    }

    levels.push_back({
      .price = model::ticks_to_price(it->first),
      .quantity = quantity,
      .order_count = it->second.size(),
    });
  }

  return levels;
}

template <typename Book>
void MatchingEngine::remove_price_level_if_empty(Book& book, typename Book::iterator level_it) {
  if (level_it->second.empty()) {
    book.erase(level_it);
  }
}

MatchingEngine::OrderQueue::iterator MatchingEngine::add_resting_order(BidBook& book, model::Order order) {
  auto& queue = book[order.price_ticks];
  queue.push_back(std::move(order));
  return std::prev(queue.end());
}

MatchingEngine::OrderQueue::iterator MatchingEngine::add_resting_order(AskBook& book, model::Order order) {
  auto& queue = book[order.price_ticks];
  queue.push_back(std::move(order));
  return std::prev(queue.end());
}

void MatchingEngine::append_recent_trade(const model::Trade& trade) {
  recent_trades_.push_back(trade);
  if (recent_trades_.size() > kRecentTradeLimit) {
    recent_trades_.pop_front();
  }
}

model::OrderSummary MatchingEngine::to_summary(const model::Order& order) const {
  return {
    .order_id = order.order_id,
    .symbol = order.symbol,
    .side = std::string(model::to_string(order.side)),
    .price = model::ticks_to_price(order.price_ticks),
    .quantity = order.quantity,
    .remaining = order.remaining,
    .sequence = order.sequence,
    .accepted_at_ms = order.accepted_at_ms,
  };
}

void MatchingEngine::remove_order_index(const std::string& order_id) {
  order_index_.erase(order_id);
}

template std::vector<model::PriceLevel> MatchingEngine::top_levels(const BidBook& book) const;
template std::vector<model::PriceLevel> MatchingEngine::top_levels(const AskBook& book) const;
template void MatchingEngine::remove_price_level_if_empty(BidBook& book, BidBook::iterator level_it);
template void MatchingEngine::remove_price_level_if_empty(AskBook& book, AskBook::iterator level_it);

}  // namespace llob::engine
