#include <gtest/gtest.h>

#include "engine/matching_engine.hpp"

namespace {

llob::model::Order make_order(std::uint64_t sequence,
                              llob::model::Side side,
                              double price,
                              llob::model::Quantity quantity) {
  return llob::model::Order{
    .order_id = "O-" + std::to_string(sequence),
    .symbol = "DEMO",
    .side = side,
    .price_ticks = llob::model::price_to_ticks(price),
    .quantity = quantity,
    .remaining = quantity,
    .sequence = sequence,
    .accepted_at_ms = llob::model::epoch_millis_now(),
  };
}

}  // namespace

TEST(MatchingEngineTest, ProducesPartialFillAndLeavesResidualRestingOrder) {
  llob::engine::MatchingEngine engine("DEMO", 5);

  auto initial_sell = engine.process(make_order(1, llob::model::Side::Sell, 101.0, 10));
  auto aggressive_buy = engine.process(make_order(2, llob::model::Side::Buy, 101.0, 4));

  EXPECT_TRUE(initial_sell.accepted);
  ASSERT_EQ(aggressive_buy.trades.size(), 1U);
  EXPECT_EQ(aggressive_buy.trades.front().quantity, 4U);

  const auto snapshot = engine.snapshot();
  ASSERT_EQ(snapshot.asks.size(), 1U);
  EXPECT_DOUBLE_EQ(snapshot.asks.front().price, 101.0);
  EXPECT_EQ(snapshot.asks.front().quantity, 6U);
}

TEST(MatchingEngineTest, EnforcesPriceTimePriorityAtSameLevel) {
  llob::engine::MatchingEngine engine("DEMO", 5);

  (void)engine.process(make_order(1, llob::model::Side::Sell, 100.0, 3));
  (void)engine.process(make_order(2, llob::model::Side::Sell, 100.0, 4));
  auto buy = engine.process(make_order(3, llob::model::Side::Buy, 100.0, 5));

  ASSERT_EQ(buy.trades.size(), 2U);
  EXPECT_EQ(buy.trades[0].sell_order_id, "O-1");
  EXPECT_EQ(buy.trades[0].quantity, 3U);
  EXPECT_EQ(buy.trades[1].sell_order_id, "O-2");
  EXPECT_EQ(buy.trades[1].quantity, 2U);
}

TEST(MatchingEngineTest, AggregatesLevelsInSnapshot) {
  llob::engine::MatchingEngine engine("DEMO", 5);

  (void)engine.process(make_order(1, llob::model::Side::Buy, 99.0, 2));
  (void)engine.process(make_order(2, llob::model::Side::Buy, 99.0, 7));
  (void)engine.process(make_order(3, llob::model::Side::Buy, 98.5, 1));

  const auto snapshot = engine.snapshot();
  ASSERT_EQ(snapshot.bids.size(), 2U);
  EXPECT_DOUBLE_EQ(snapshot.bids[0].price, 99.0);
  EXPECT_EQ(snapshot.bids[0].quantity, 9U);
  EXPECT_EQ(snapshot.bids[0].order_count, 2U);
  EXPECT_DOUBLE_EQ(snapshot.bids[1].price, 98.5);
}

TEST(MatchingEngineTest, CancelExistingOrderRemovesItAndLeavesRemainingFifoOrder) {
  llob::engine::MatchingEngine engine("DEMO", 5);

  (void)engine.process(make_order(1, llob::model::Side::Buy, 99.0, 2));
  (void)engine.process(make_order(2, llob::model::Side::Buy, 99.0, 3));

  auto cancelled = engine.cancel({.symbol = "DEMO", .order_id = "O-1"});

  EXPECT_TRUE(cancelled.cancelled);
  EXPECT_EQ(cancelled.order.order_id, "O-1");
  ASSERT_EQ(cancelled.orderbook.bids.size(), 1U);
  EXPECT_EQ(cancelled.orderbook.bids.front().quantity, 3U);
  EXPECT_EQ(cancelled.orderbook.bids.front().order_count, 1U);

  auto crossing_sell = engine.process(make_order(3, llob::model::Side::Sell, 99.0, 1));
  ASSERT_EQ(crossing_sell.trades.size(), 1U);
  EXPECT_EQ(crossing_sell.trades.front().buy_order_id, "O-2");
}

TEST(MatchingEngineTest, CancelNonexistentOrderReturnsNotFoundAndLeavesBookUnchanged) {
  llob::engine::MatchingEngine engine("DEMO", 5);

  (void)engine.process(make_order(1, llob::model::Side::Buy, 99.0, 2));

  auto cancelled = engine.cancel({.symbol = "DEMO", .order_id = "missing"});

  EXPECT_FALSE(cancelled.cancelled);
  EXPECT_EQ(cancelled.reason, "order not found");
  ASSERT_EQ(cancelled.orderbook.bids.size(), 1U);
  EXPECT_EQ(cancelled.orderbook.bids.front().quantity, 2U);
}

TEST(MatchingEngineTest, CancelPartiallyFilledRemainingOrderRemovesResidualLiquidity) {
  llob::engine::MatchingEngine engine("DEMO", 5);

  (void)engine.process(make_order(1, llob::model::Side::Sell, 101.0, 10));
  (void)engine.process(make_order(2, llob::model::Side::Buy, 101.0, 4));

  auto cancelled = engine.cancel({.symbol = "DEMO", .order_id = "O-1"});

  EXPECT_TRUE(cancelled.cancelled);
  EXPECT_EQ(cancelled.order.quantity, 10U);
  EXPECT_EQ(cancelled.order.remaining, 6U);
  EXPECT_TRUE(cancelled.orderbook.asks.empty());
}

TEST(MatchingEngineTest, ReaggregatesPriceLevelAfterCancel) {
  llob::engine::MatchingEngine engine("DEMO", 5);

  (void)engine.process(make_order(1, llob::model::Side::Buy, 99.0, 2));
  (void)engine.process(make_order(2, llob::model::Side::Buy, 99.0, 7));
  (void)engine.process(make_order(3, llob::model::Side::Buy, 98.5, 1));

  auto cancelled = engine.cancel({.symbol = "DEMO", .order_id = "O-2"});

  EXPECT_TRUE(cancelled.cancelled);
  ASSERT_EQ(cancelled.orderbook.bids.size(), 2U);
  EXPECT_DOUBLE_EQ(cancelled.orderbook.bids[0].price, 99.0);
  EXPECT_EQ(cancelled.orderbook.bids[0].quantity, 2U);
  EXPECT_EQ(cancelled.orderbook.bids[0].order_count, 1U);
  EXPECT_DOUBLE_EQ(cancelled.orderbook.bids[1].price, 98.5);
}
