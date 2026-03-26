#include "gateway/websocket_hub.hpp"

#include <boost/asio/post.hpp>
#include <boost/beast/core/bind_handler.hpp>
#include <spdlog/spdlog.h>

#include <vector>

namespace llob::gateway {

void WebSocketHub::register_session(const std::shared_ptr<WebSocketSession>& session) {
  std::size_t count = 0;
  {
    std::scoped_lock lock(mutex_);
    sessions_.insert(session);
    count = sessions_.size();
  }
  notify_count_change(count);
}

void WebSocketHub::unregister_session(const std::shared_ptr<WebSocketSession>& session) {
  std::size_t count = 0;
  {
    std::scoped_lock lock(mutex_);
    sessions_.erase(session);
    count = sessions_.size();
  }
  notify_count_change(count);
}

void WebSocketHub::broadcast(const std::string& message) {
  std::vector<std::shared_ptr<WebSocketSession>> sessions;
  {
    std::scoped_lock lock(mutex_);
    sessions.reserve(sessions_.size());
    for (const auto& session : sessions_) {
      sessions.push_back(session);
    }
  }

  for (const auto& session : sessions) {
    session->send(message);
  }
}

void WebSocketHub::set_session_count_callback(SessionCountCallback callback) {
  std::scoped_lock lock(mutex_);
  callback_ = std::move(callback);
}

void WebSocketHub::notify_count_change(std::size_t count) {
  SessionCountCallback callback;
  {
    std::scoped_lock lock(mutex_);
    callback = callback_;
  }

  if (callback) {
    callback(count);
  }
}

WebSocketSession::WebSocketSession(
  boost::beast::websocket::stream<boost::beast::tcp_stream> websocket,
  std::shared_ptr<WebSocketHub> hub)
    : websocket_(std::move(websocket)),
      strand_(websocket_.get_executor()),
      hub_(std::move(hub)) {}

void WebSocketSession::run(boost::beast::http::request<boost::beast::http::string_body> request) {
  websocket_.set_option(
    boost::beast::websocket::stream_base::timeout::suggested(boost::beast::role_type::server));
  websocket_.set_option(boost::beast::websocket::stream_base::decorator(
    [](boost::beast::websocket::response_type& response) {
      response.set(boost::beast::http::field::server, "llob-websocket");
    }));

  websocket_.async_accept(
    request,
    boost::beast::bind_front_handler(&WebSocketSession::on_accept, shared_from_this()));
}

void WebSocketSession::send(std::string message) {
  boost::asio::post(
    strand_,
    [self = shared_from_this(), payload = std::move(message)]() mutable {
      const auto idle = self->write_queue_.empty();
      self->write_queue_.push_back(std::move(payload));
      if (idle) {
        self->websocket_.async_write(
          boost::asio::buffer(self->write_queue_.front()),
          boost::beast::bind_front_handler(&WebSocketSession::on_write, self));
      }
    });
}

void WebSocketSession::on_accept(boost::beast::error_code ec) {
  if (ec) {
    spdlog::error("WebSocket accept failed: {}", ec.message());
    return;
  }

  hub_->register_session(shared_from_this());
  read();
}

void WebSocketSession::read() {
  websocket_.async_read(
    buffer_,
    boost::beast::bind_front_handler(&WebSocketSession::on_read, shared_from_this()));
}

void WebSocketSession::on_read(boost::beast::error_code ec, std::size_t) {
  if (ec == boost::beast::websocket::error::closed) {
    close();
    return;
  }

  if (ec) {
    spdlog::warn("WebSocket read failed: {}", ec.message());
    close();
    return;
  }

  buffer_.consume(buffer_.size());
  read();
}

void WebSocketSession::on_write(boost::beast::error_code ec, std::size_t) {
  if (ec) {
    spdlog::warn("WebSocket write failed: {}", ec.message());
    close();
    return;
  }

  write_queue_.pop_front();
  if (!write_queue_.empty()) {
    websocket_.async_write(
      boost::asio::buffer(write_queue_.front()),
      boost::beast::bind_front_handler(&WebSocketSession::on_write, shared_from_this()));
  }
}

void WebSocketSession::close() {
  hub_->unregister_session(shared_from_this());
}

}  // namespace llob::gateway
