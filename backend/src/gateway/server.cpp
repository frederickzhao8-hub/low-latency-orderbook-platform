#include "gateway/server.hpp"

#include <boost/asio/dispatch.hpp>
#include <boost/beast/core/bind_handler.hpp>
#include <boost/beast/http/string_body.hpp>
#include <boost/beast/websocket.hpp>
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>

#include <charconv>
#include <cstdlib>
#include <optional>
#include <string_view>
#include <unordered_map>

#include "transport/json.hpp"

namespace llob::gateway {

namespace beast = boost::beast;
namespace http = beast::http;
namespace websocket = beast::websocket;
namespace net = boost::asio;
using tcp = boost::asio::ip::tcp;

namespace {

struct ParsedTarget {
  std::string path;
  std::unordered_map<std::string, std::string> query;
};

ParsedTarget parse_target(std::string_view target) {
  ParsedTarget parsed;
  const auto separator = target.find('?');
  parsed.path = std::string(target.substr(0, separator));

  if (separator == std::string_view::npos) {
    return parsed;
  }

  auto query = target.substr(separator + 1);
  while (!query.empty()) {
    const auto amp = query.find('&');
    const auto pair = query.substr(0, amp);
    const auto eq = pair.find('=');
    if (eq != std::string_view::npos) {
      parsed.query.emplace(std::string(pair.substr(0, eq)), std::string(pair.substr(eq + 1)));
    }

    if (amp == std::string_view::npos) {
      break;
    }
    query.remove_prefix(amp + 1);
  }

  return parsed;
}

std::size_t parse_limit(const std::unordered_map<std::string, std::string>& query, std::size_t fallback) {
  if (const auto it = query.find("limit"); it != query.end()) {
    return static_cast<std::size_t>(std::stoull(it->second));
  }
  return fallback;
}

std::string parse_symbol(const std::unordered_map<std::string, std::string>& query) {
  if (const auto it = query.find("symbol"); it != query.end() && !it->second.empty()) {
    return it->second;
  }
  return "DEMO";
}

http::response<http::string_body> json_response(http::status status,
                                                unsigned version,
                                                const nlohmann::json& payload) {
  http::response<http::string_body> response{status, version};
  response.set(http::field::content_type, "application/json");
  response.set(http::field::access_control_allow_origin, "*");
  response.set(http::field::access_control_allow_headers, "content-type");
  response.set(http::field::access_control_allow_methods, "GET,POST,OPTIONS");
  response.keep_alive(true);
  response.body() = payload.dump();
  response.prepare_payload();
  return response;
}

http::response<http::string_body> empty_response(http::status status, unsigned version) {
  http::response<http::string_body> response{status, version};
  response.set(http::field::access_control_allow_origin, "*");
  response.set(http::field::access_control_allow_headers, "content-type");
  response.set(http::field::access_control_allow_methods, "GET,POST,OPTIONS");
  response.keep_alive(true);
  response.prepare_payload();
  return response;
}

}  // namespace

HttpSession::HttpSession(tcp::socket socket, AppContext context)
    : socket_(std::move(socket)), context_(std::move(context)) {}

void HttpSession::run() {
  net::dispatch(socket_.get_executor(),
                beast::bind_front_handler(&HttpSession::do_read, shared_from_this()));
}

void HttpSession::do_read() {
  request_ = {};
  http::async_read(socket_,
                   buffer_,
                   request_,
                   beast::bind_front_handler(&HttpSession::on_read, shared_from_this()));
}

void HttpSession::on_read(beast::error_code ec, std::size_t) {
  if (ec == http::error::end_of_stream) {
    do_close();
    return;
  }

  if (ec) {
    spdlog::warn("HTTP read failed: {}", ec.message());
    return;
  }

  if (websocket::is_upgrade(request_) && std::string_view(request_.target()).starts_with("/ws")) {
    std::make_shared<WebSocketSession>(
      websocket::stream<beast::tcp_stream>(std::move(socket_)),
      context_.websocket_hub)
      ->run(std::move(request_));
    return;
  }

  auto response = std::make_shared<http::response<http::string_body>>(handle_request(std::move(request_)));
  const auto close = response->need_eof();
  response_ = response;

  http::async_write(socket_,
                    *response,
                    beast::bind_front_handler(&HttpSession::on_write, shared_from_this(), close));
}

void HttpSession::on_write(bool close, beast::error_code ec, std::size_t) {
  if (ec) {
    spdlog::warn("HTTP write failed: {}", ec.message());
    return;
  }

  if (close) {
    do_close();
    return;
  }

  response_.reset();
  do_read();
}

void HttpSession::do_close() {
  beast::error_code ec;
  socket_.shutdown(tcp::socket::shutdown_send, ec);
}

http::response<http::string_body> HttpSession::handle_request(
  http::request<http::string_body>&& request) {
  try {
    if (request.method() == http::verb::options) {
      return empty_response(http::status::no_content, request.version());
    }

    const auto parsed = parse_target(request.target());

    if (request.method() == http::verb::get && parsed.path == "/health") {
      return json_response(http::status::ok,
                           request.version(),
                           {
                             {"status", "ok"},
                             {"service", "low-latency-orderbook-platform"},
                             {"timestamp_ms", model::epoch_millis_now()},
                           });
    }

    if (request.method() == http::verb::get && parsed.path == "/api/orderbook") {
      return json_response(http::status::ok,
                           request.version(),
                           {
                             {"orderbook", context_.engine->orderbook(parse_symbol(parsed.query))},
                           });
    }

    if (request.method() == http::verb::get && parsed.path == "/api/trades") {
      return json_response(http::status::ok,
                           request.version(),
                           {
                             {"trades", context_.engine->trades(parse_symbol(parsed.query), parse_limit(parsed.query, 50))},
                           });
    }

    if (request.method() == http::verb::get && parsed.path == "/api/metrics") {
      return json_response(http::status::ok,
                           request.version(),
                           {
                             {"metrics", context_.engine->metrics()},
                           });
    }

    if (request.method() == http::verb::get && parsed.path == "/api/events/recent") {
      return json_response(http::status::ok,
                           request.version(),
                           {
                             {"events", context_.engine->recent_events(parse_limit(parsed.query, 100))},
                           });
    }

    if (request.method() == http::verb::get && parsed.path == "/api/events/replay") {
      return json_response(http::status::ok,
                           request.version(),
                           {
                             {"events", context_.engine->replay_events(parse_limit(parsed.query, 100))},
                           });
    }

    if (request.method() == http::verb::post && parsed.path == "/api/orders") {
      const auto payload = nlohmann::json::parse(request.body());
      model::OrderRequest order_request;
      transport::from_json(payload, order_request);
      const auto result = context_.engine->submit_order(order_request);
      const auto status = result.accepted ? http::status::accepted : http::status::bad_request;
      return json_response(status, request.version(), {{"result", result}});
    }

    if (request.method() == http::verb::post && parsed.path == "/api/orders/cancel") {
      const auto payload = nlohmann::json::parse(request.body());
      model::CancelOrderRequest cancel_request;
      transport::from_json(payload, cancel_request);
      const auto result = context_.engine->cancel_order(cancel_request);
      const auto status =
        result.cancelled
          ? http::status::ok
          : (result.reason.find("required") != std::string::npos ? http::status::bad_request
                                                                  : http::status::not_found);
      return json_response(status, request.version(), {{"result", result}});
    }

    return json_response(http::status::not_found,
                         request.version(),
                         {
                           {"error", "route not found"},
                           {"target", std::string(request.target())},
                         });
  } catch (const std::exception& ex) {
    spdlog::warn("Request handling failed: {}", ex.what());
    return json_response(http::status::bad_request,
                         request.version(),
                         {
                           {"error", ex.what()},
                         });
  }
}

Listener::Listener(net::io_context& ioc, const tcp::endpoint& endpoint, AppContext context)
    : ioc_(ioc), acceptor_(net::make_strand(ioc)), context_(std::move(context)) {
  beast::error_code ec;
  acceptor_.open(endpoint.protocol(), ec);
  if (ec) {
    throw beast::system_error(ec);
  }

  acceptor_.set_option(net::socket_base::reuse_address(true), ec);
  if (ec) {
    throw beast::system_error(ec);
  }

  acceptor_.bind(endpoint, ec);
  if (ec) {
    throw beast::system_error(ec);
  }

  acceptor_.listen(net::socket_base::max_listen_connections, ec);
  if (ec) {
    throw beast::system_error(ec);
  }
}

void Listener::run() {
  do_accept();
}

void Listener::do_accept() {
  acceptor_.async_accept(net::make_strand(ioc_),
                         beast::bind_front_handler(&Listener::on_accept, shared_from_this()));
}

void Listener::on_accept(beast::error_code ec, tcp::socket socket) {
  if (ec) {
    spdlog::error("Accept failed: {}", ec.message());
  } else {
    std::make_shared<HttpSession>(std::move(socket), context_)->run();
  }

  do_accept();
}

}  // namespace llob::gateway
