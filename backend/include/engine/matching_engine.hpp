#pragma once

#include <cstddef>
#include <deque>
#include <functional>
#include <list>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "model/order.hpp"
#include "model/price_level.hpp"
#include "model/responses.hpp"
#include "model/trade.hpp"

namespace llob::engine {

class MatchingEngine {
 public:
  explicit MatchingEngine(std::string symbol, std::size_t depth = 10);

  [[nodiscard]] model::OrderValidationResult validate(const model::OrderRequest& request) const;
  [[nodiscard]] model::CancelValidationResult validate(const model::CancelOrderRequest& request) const;
  [[nodiscard]] model::OrderSubmissionResult process(model::Order incoming);
  [[nodiscard]] model::OrderCancellationResult cancel(const model::CancelOrderRequest& request);
  [[nodiscard]] model::OrderBookSnapshot snapshot() const;
  [[nodiscard]] std::vector<model::Trade> recent_trades(std::size_t limit) const;

 private:
  using OrderQueue = std::list<model::Order>;
  using BidBook = std::map<model::Price, OrderQueue, std::greater<>>;
  using AskBook = std::map<model::Price, OrderQueue, std::less<>>;

  struct OrderLocator {
    model::Side side{model::Side::Buy};
    model::Price price_ticks{0};
    OrderQueue::iterator iterator;
  };

  template <typename Book>
  std::vector<model::PriceLevel> top_levels(const Book& book) const;

  template <typename Book>
  void remove_price_level_if_empty(Book& book, typename Book::iterator level_it);

  OrderQueue::iterator add_resting_order(BidBook& book, model::Order order);
  OrderQueue::iterator add_resting_order(AskBook& book, model::Order order);
  void append_recent_trade(const model::Trade& trade);
  model::OrderSummary to_summary(const model::Order& order) const;
  void remove_order_index(const std::string& order_id);

  std::string symbol_;
  std::size_t depth_;
  std::uint64_t next_trade_sequence_{1};
  std::uint64_t last_book_sequence_{0};
  BidBook bids_;
  AskBook asks_;
  std::unordered_map<std::string, OrderLocator> order_index_;
  std::deque<model::Trade> recent_trades_;
  static constexpr std::size_t kRecentTradeLimit = 256;
};

}  // namespace llob::engine
