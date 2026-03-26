#include "engine/engine_service.hpp"

#include <spdlog/spdlog.h>

#include <algorithm>
#include <optional>
#include <type_traits>

namespace llob::engine {

namespace {

constexpr std::size_t kRecentTradesPerSymbol = 128;

nlohmann::json price_levels_json(const std::vector<model::PriceLevel>& levels) {
  auto json = nlohmann::json::array();
  for (const auto& level : levels) {
    json.push_back({
      {"price", level.price},
      {"quantity", level.quantity},
      {"order_count", level.order_count},
    });
  }
  return json;
}

}  // namespace

EngineService::EngineService(Config config, BroadcastFn broadcaster)
    : config_(std::move(config)),
      broadcaster_(std::move(broadcaster)),
      event_store_(config_.event_buffer_capacity),
      redis_(config_.redis),
      metrics_() {}

EngineService::~EngineService() {
  stop();
}

void EngineService::start() {
  bool expected = false;
  if (!running_.compare_exchange_strong(expected, true)) {
    return;
  }

  worker_ = std::thread([this] { run_loop(); });
}

void EngineService::stop() {
  bool expected = true;
  if (!running_.compare_exchange_strong(expected, false)) {
    return;
  }

  queue_cv_.notify_all();
  if (worker_.joinable()) {
    worker_.join();
  }
}

model::OrderSubmissionResult EngineService::submit_order(const model::OrderRequest& request) {
  std::promise<model::OrderSubmissionResult> promise;
  auto future = promise.get_future();

  {
    std::scoped_lock lock(queue_mutex_);
    queue_.push_back(SubmitTask{
      .request = request,
      .promise = std::move(promise),
      .enqueued_at = std::chrono::steady_clock::now(),
    });
  }

  queue_cv_.notify_one();
  return future.get();
}

model::OrderCancellationResult EngineService::cancel_order(const model::CancelOrderRequest& request) {
  std::promise<model::OrderCancellationResult> promise;
  auto future = promise.get_future();

  {
    std::scoped_lock lock(queue_mutex_);
    queue_.push_back(CancelTask{
      .request = request,
      .promise = std::move(promise),
      .enqueued_at = std::chrono::steady_clock::now(),
    });
  }

  queue_cv_.notify_one();
  return future.get();
}

model::OrderBookSnapshot EngineService::orderbook(const std::string& symbol) const {
  std::shared_lock lock(state_mutex_);
  if (const auto it = snapshots_.find(symbol); it != snapshots_.end()) {
    return it->second;
  }
  return model::OrderBookSnapshot{.symbol = symbol};
}

std::vector<model::Trade> EngineService::trades(const std::string& symbol, std::size_t limit) const {
  std::shared_lock lock(state_mutex_);
  if (const auto it = recent_trades_.find(symbol); it != recent_trades_.end()) {
    const auto count = std::min(limit, it->second.size());
    return std::vector<model::Trade>(it->second.end() - static_cast<std::ptrdiff_t>(count), it->second.end());
  }
  return {};
}

model::MetricsSnapshot EngineService::metrics() const {
  return metrics_.snapshot();
}

std::vector<model::Event> EngineService::recent_events(std::size_t limit) const {
  return event_store_.recent(limit);
}

std::vector<model::Event> EngineService::replay_events(std::size_t limit) const {
  return event_store_.recent(limit);
}

void EngineService::set_connected_clients(std::size_t count) {
  metrics_.set_connected_clients(count);
}

void EngineService::run_loop() {
  while (running_.load(std::memory_order_relaxed)) {
    std::optional<Task> task;

    {
      std::unique_lock lock(queue_mutex_);
      queue_cv_.wait(lock, [this] {
        return !running_.load(std::memory_order_relaxed) || !queue_.empty();
      });

      if (!running_.load(std::memory_order_relaxed) && queue_.empty()) {
        return;
      }

      task.emplace(std::move(queue_.front()));
      queue_.pop_front();
    }

    std::visit(
      [this](auto&& concrete_task) {
        using TaskType = std::decay_t<decltype(concrete_task)>;
        if constexpr (std::is_same_v<TaskType, SubmitTask>) {
          handle_submit(std::move(concrete_task));
        } else {
          handle_cancel(std::move(concrete_task));
        }
      },
      std::move(task.value()));
  }
}

void EngineService::handle_submit(SubmitTask task) {
  auto validation = ensure_book(task.request.symbol).validate(task.request);
  if (!validation.valid) {
    model::OrderSubmissionResult result;
    result.accepted = false;
    result.reason = validation.reason;
    result.processing_latency_us =
      static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
                                   std::chrono::steady_clock::now() - task.enqueued_at)
                                   .count());

    publish_event(model::Event{
      .sequence = next_event_sequence_.fetch_add(1, std::memory_order_relaxed),
      .type = model::EventType::OrderRejected,
      .symbol = task.request.symbol,
      .timestamp_ms = model::epoch_millis_now(),
      .payload = {
        {"reason", validation.reason},
        {"symbol", task.request.symbol},
      },
    });

    result.metrics = metrics_.snapshot();
    task.promise.set_value(std::move(result));
    return;
  }

  model::Order incoming{
    .order_id = "O-" + std::to_string(next_order_id_.fetch_add(1, std::memory_order_relaxed)),
    .symbol = task.request.symbol,
    .side = task.request.side,
    .price_ticks = model::price_to_ticks(task.request.price),
    .quantity = task.request.quantity,
    .remaining = task.request.quantity,
    .sequence = next_order_sequence_.fetch_add(1, std::memory_order_relaxed),
    .accepted_at_ms = model::epoch_millis_now(),
  };

  auto result = ensure_book(task.request.symbol).process(incoming);
  result.processing_latency_us =
    static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
                                 std::chrono::steady_clock::now() - task.enqueued_at)
                                 .count());

  metrics_.record_order_latency(result.processing_latency_us);
  metrics_.add_trades(result.trades.size());
  {
    std::unique_lock lock(state_mutex_);
    snapshots_[task.request.symbol] = result.orderbook;
    auto& trades_for_symbol = recent_trades_[task.request.symbol];
    for (const auto& trade : result.trades) {
      trades_for_symbol.push_back(trade);
    }
    while (trades_for_symbol.size() > kRecentTradesPerSymbol) {
      trades_for_symbol.pop_front();
    }
  }

  publish_event(model::Event{
    .sequence = next_event_sequence_.fetch_add(1, std::memory_order_relaxed),
    .type = model::EventType::OrderAccepted,
    .symbol = task.request.symbol,
    .timestamp_ms = model::epoch_millis_now(),
    .payload = {
      {"accepted", true},
      {"order", {
        {"order_id", result.order.order_id},
        {"symbol", result.order.symbol},
        {"side", result.order.side},
        {"price", result.order.price},
        {"quantity", result.order.quantity},
        {"remaining", result.order.remaining},
        {"sequence", result.order.sequence},
        {"accepted_at_ms", result.order.accepted_at_ms},
      }},
      {"processing_latency_us", result.processing_latency_us},
    },
  });

  for (const auto& trade : result.trades) {
    publish_event(model::Event{
      .sequence = next_event_sequence_.fetch_add(1, std::memory_order_relaxed),
      .type = model::EventType::TradeExecuted,
      .symbol = task.request.symbol,
      .timestamp_ms = trade.timestamp_ms,
      .payload = {
        {"trade_id", trade.trade_id},
        {"symbol", trade.symbol},
        {"buy_order_id", trade.buy_order_id},
        {"sell_order_id", trade.sell_order_id},
        {"price", trade.price},
        {"quantity", trade.quantity},
        {"aggressor_side", model::to_string(trade.aggressor_side)},
        {"sequence", trade.sequence},
        {"timestamp_ms", trade.timestamp_ms},
      },
    });
  }

  nlohmann::json orderbook_payload;
  orderbook_payload["symbol"] = result.orderbook.symbol;
  orderbook_payload["sequence"] = result.orderbook.sequence;
  orderbook_payload["best_bid"] = result.orderbook.best_bid;
  orderbook_payload["best_ask"] = result.orderbook.best_ask;
  orderbook_payload["spread"] = result.orderbook.spread;
  orderbook_payload["mid_price"] = result.orderbook.mid_price;
  orderbook_payload["updated_at_ms"] = result.orderbook.updated_at_ms;
  orderbook_payload["bids"] = price_levels_json(result.orderbook.bids);
  orderbook_payload["asks"] = price_levels_json(result.orderbook.asks);

  publish_event(model::Event{
    .sequence = next_event_sequence_.fetch_add(1, std::memory_order_relaxed),
    .type = model::EventType::OrderBookUpdated,
    .symbol = task.request.symbol,
    .timestamp_ms = model::epoch_millis_now(),
    .payload = std::move(orderbook_payload),
  });

  result.metrics = metrics_.snapshot();

  publish_event(model::Event{
    .sequence = next_event_sequence_.fetch_add(1, std::memory_order_relaxed),
    .type = model::EventType::MetricsUpdated,
    .symbol = task.request.symbol,
    .timestamp_ms = model::epoch_millis_now(),
    .payload = {
      {"p50_latency_us", result.metrics.p50_latency_us},
      {"p95_latency_us", result.metrics.p95_latency_us},
      {"p99_latency_us", result.metrics.p99_latency_us},
      {"orders_processed", result.metrics.orders_processed},
      {"trades_executed", result.metrics.trades_executed},
      {"event_broadcast_count", result.metrics.event_broadcast_count},
      {"connected_websocket_clients", result.metrics.connected_websocket_clients},
      {"current_orders_per_second", result.metrics.current_orders_per_second},
      {"current_events_per_second", result.metrics.current_events_per_second},
      {"last_update_ms", result.metrics.last_update_ms},
    },
  });

  result.metrics = metrics_.snapshot();
  task.promise.set_value(std::move(result));
}

void EngineService::handle_cancel(CancelTask task) {
  model::OrderCancellationResult result;
  result.processing_latency_us =
    static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
                                 std::chrono::steady_clock::now() - task.enqueued_at)
                                 .count());

  if (task.request.symbol.empty()) {
    result.reason = "symbol is required";
    result.metrics = metrics_.snapshot();
    task.promise.set_value(std::move(result));
    return;
  }

  if (task.request.order_id.empty()) {
    result.reason = "orderId is required";
    result.metrics = metrics_.snapshot();
    task.promise.set_value(std::move(result));
    return;
  }

  auto* book = find_book(task.request.symbol);
  if (book == nullptr) {
    result.reason = "order not found";
    result.orderbook = model::OrderBookSnapshot{.symbol = task.request.symbol};
    result.metrics = metrics_.snapshot();
    task.promise.set_value(std::move(result));
    return;
  }

  result = book->cancel(task.request);
  result.processing_latency_us =
    static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
                                 std::chrono::steady_clock::now() - task.enqueued_at)
                                 .count());

  if (!result.cancelled) {
    result.metrics = metrics_.snapshot();
    task.promise.set_value(std::move(result));
    return;
  }

  {
    std::unique_lock lock(state_mutex_);
    snapshots_[task.request.symbol] = result.orderbook;
  }

  publish_event(model::Event{
    .sequence = next_event_sequence_.fetch_add(1, std::memory_order_relaxed),
    .type = model::EventType::OrderCancelled,
    .symbol = task.request.symbol,
    .timestamp_ms = model::epoch_millis_now(),
    .payload = {
      {"cancelled", true},
      {"order", {
        {"order_id", result.order.order_id},
        {"symbol", result.order.symbol},
        {"side", result.order.side},
        {"price", result.order.price},
        {"quantity", result.order.quantity},
        {"remaining", result.order.remaining},
        {"sequence", result.order.sequence},
        {"accepted_at_ms", result.order.accepted_at_ms},
      }},
      {"processing_latency_us", result.processing_latency_us},
    },
  });

  nlohmann::json orderbook_payload;
  orderbook_payload["symbol"] = result.orderbook.symbol;
  orderbook_payload["sequence"] = result.orderbook.sequence;
  orderbook_payload["best_bid"] = result.orderbook.best_bid;
  orderbook_payload["best_ask"] = result.orderbook.best_ask;
  orderbook_payload["spread"] = result.orderbook.spread;
  orderbook_payload["mid_price"] = result.orderbook.mid_price;
  orderbook_payload["updated_at_ms"] = result.orderbook.updated_at_ms;
  orderbook_payload["bids"] = price_levels_json(result.orderbook.bids);
  orderbook_payload["asks"] = price_levels_json(result.orderbook.asks);

  publish_event(model::Event{
    .sequence = next_event_sequence_.fetch_add(1, std::memory_order_relaxed),
    .type = model::EventType::OrderBookUpdated,
    .symbol = task.request.symbol,
    .timestamp_ms = model::epoch_millis_now(),
    .payload = std::move(orderbook_payload),
  });

  result.metrics = metrics_.snapshot();
  task.promise.set_value(std::move(result));
}

void EngineService::publish_event(model::Event event) {
  event_store_.append(event);
  redis_.append(event);
  metrics_.record_event_broadcast();

  if (broadcaster_) {
    broadcaster_(event);
  }
}

MatchingEngine& EngineService::ensure_book(const std::string& symbol) {
  std::unique_lock lock(state_mutex_);
  if (auto it = books_.find(symbol); it != books_.end()) {
    return *it->second;
  }

  auto [it, _] = books_.emplace(symbol, std::make_unique<MatchingEngine>(symbol, config_.depth));
  snapshots_[symbol] = it->second->snapshot();
  return *it->second;
}

MatchingEngine* EngineService::find_book(const std::string& symbol) {
  std::shared_lock lock(state_mutex_);
  if (auto it = books_.find(symbol); it != books_.end()) {
    return it->second.get();
  }
  return nullptr;
}

}  // namespace llob::engine
