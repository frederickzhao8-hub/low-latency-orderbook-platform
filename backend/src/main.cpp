#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/address.hpp>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

#include <cstdlib>
#include <iostream>
#include <thread>
#include <vector>

#include "engine/engine_service.hpp"
#include "gateway/server.hpp"
#include "transport/json.hpp"

namespace {

std::uint16_t env_port() {
  if (const auto* raw = std::getenv("BACKEND_PORT")) {
    return static_cast<std::uint16_t>(std::stoi(raw));
  }
  return 8080;
}

std::size_t env_threads() {
  if (const auto* raw = std::getenv("IO_THREADS")) {
    return static_cast<std::size_t>(std::stoul(raw));
  }
  return std::max(2u, std::thread::hardware_concurrency());
}

bool env_redis_enabled() {
  if (const auto* raw = std::getenv("REDIS_ENABLED")) {
    return std::string_view(raw) == "1" || std::string_view(raw) == "true";
  }
  return false;
}

}  // namespace

int main() {
  auto logger = spdlog::stdout_color_mt("server");
  spdlog::set_default_logger(logger);
  spdlog::set_pattern("[%H:%M:%S.%e] [%^%l%$] %v");

  const auto port = env_port();
  const auto threads = env_threads();

  boost::asio::io_context io_context(static_cast<int>(threads));

  auto websocket_hub = std::make_shared<llob::gateway::WebSocketHub>();
  auto engine = std::make_shared<llob::engine::EngineService>(
    llob::engine::EngineService::Config{
      .depth = 10,
      .event_buffer_capacity = 2048,
      .redis =
        llob::persistence::RedisConfig{
          .enabled = env_redis_enabled(),
          .host = "redis",
          .port = 6379,
          .stream_name = "orderbook_events",
        },
    },
    [websocket_hub](const llob::model::Event& event) {
      nlohmann::json payload = event;
      websocket_hub->broadcast(payload.dump());
    });

  websocket_hub->set_session_count_callback([engine](std::size_t count) {
    engine->set_connected_clients(count);
  });

  engine->start();

  const auto endpoint =
    boost::asio::ip::tcp::endpoint{boost::asio::ip::make_address("0.0.0.0"), port};
  std::make_shared<llob::gateway::Listener>(
    io_context,
    endpoint,
    llob::gateway::AppContext{
      .engine = engine,
      .websocket_hub = websocket_hub,
    })
    ->run();

  spdlog::info("Server listening on 0.0.0.0:{} with {} IO thread(s)", port, threads);

  std::vector<std::thread> workers;
  workers.reserve(threads - 1);
  for (std::size_t index = 0; index + 1 < threads; ++index) {
    workers.emplace_back([&io_context] { io_context.run(); });
  }

  io_context.run();

  for (auto& worker : workers) {
    if (worker.joinable()) {
      worker.join();
    }
  }

  engine->stop();
  return 0;
}
