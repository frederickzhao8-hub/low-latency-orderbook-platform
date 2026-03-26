#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <variant>
#include <vector>

#include "engine/matching_engine.hpp"
#include "metrics/metrics_collector.hpp"
#include "model/event.hpp"
#include "model/responses.hpp"
#include "persistence/event_store.hpp"
#include "persistence/redis_stream_adapter.hpp"

namespace llob::engine {

class EngineService {
 public:
  using BroadcastFn = std::function<void(const model::Event&)>;

  struct Config {
    std::size_t depth{10};
    std::size_t event_buffer_capacity{2048};
    persistence::RedisConfig redis;
  };

  explicit EngineService(Config config, BroadcastFn broadcaster = {});
  ~EngineService();

  void start();
  void stop();

  [[nodiscard]] model::OrderSubmissionResult submit_order(const model::OrderRequest& request);
  [[nodiscard]] model::OrderCancellationResult cancel_order(const model::CancelOrderRequest& request);
  [[nodiscard]] model::OrderBookSnapshot orderbook(const std::string& symbol) const;
  [[nodiscard]] std::vector<model::Trade> trades(const std::string& symbol, std::size_t limit) const;
  [[nodiscard]] model::MetricsSnapshot metrics() const;
  [[nodiscard]] std::vector<model::Event> recent_events(std::size_t limit) const;
  [[nodiscard]] std::vector<model::Event> replay_events(std::size_t limit) const;
  void set_connected_clients(std::size_t count);

 private:
  struct SubmitTask {
    model::OrderRequest request;
    std::promise<model::OrderSubmissionResult> promise;
    std::chrono::steady_clock::time_point enqueued_at;
  };

  struct CancelTask {
    model::CancelOrderRequest request;
    std::promise<model::OrderCancellationResult> promise;
    std::chrono::steady_clock::time_point enqueued_at;
  };

  using Task = std::variant<SubmitTask, CancelTask>;

  void run_loop();
  void handle_submit(SubmitTask task);
  void handle_cancel(CancelTask task);
  void publish_event(model::Event event);
  MatchingEngine& ensure_book(const std::string& symbol);
  MatchingEngine* find_book(const std::string& symbol);

  Config config_;
  BroadcastFn broadcaster_;
  persistence::EventStore event_store_;
  persistence::RedisStreamAdapter redis_;
  metrics::MetricsCollector metrics_;

  mutable std::shared_mutex state_mutex_;
  std::unordered_map<std::string, std::unique_ptr<MatchingEngine>> books_;
  std::unordered_map<std::string, model::OrderBookSnapshot> snapshots_;
  std::unordered_map<std::string, std::deque<model::Trade>> recent_trades_;

  mutable std::mutex queue_mutex_;
  std::condition_variable queue_cv_;
  std::deque<Task> queue_;
  std::atomic<bool> running_{false};
  std::thread worker_;

  std::atomic<std::uint64_t> next_order_id_{1};
  std::atomic<std::uint64_t> next_order_sequence_{1};
  std::atomic<std::uint64_t> next_event_sequence_{1};
};

}  // namespace llob::engine
