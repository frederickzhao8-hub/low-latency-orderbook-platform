#pragma once

#include <boost/asio/any_io_executor.hpp>
#include <boost/asio/strand.hpp>
#include <boost/beast/core/flat_buffer.hpp>
#include <boost/beast/core/tcp_stream.hpp>
#include <boost/beast/websocket.hpp>

#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <deque>
#include <unordered_set>

namespace llob::gateway {

class WebSocketSession;

class WebSocketHub : public std::enable_shared_from_this<WebSocketHub> {
 public:
  using SessionCountCallback = std::function<void(std::size_t)>;

  void register_session(const std::shared_ptr<WebSocketSession>& session);
  void unregister_session(const std::shared_ptr<WebSocketSession>& session);
  void broadcast(const std::string& message);
  void set_session_count_callback(SessionCountCallback callback);

 private:
  void notify_count_change(std::size_t count);

  std::mutex mutex_;
  std::unordered_set<std::shared_ptr<WebSocketSession>> sessions_;
  SessionCountCallback callback_;
};

class WebSocketSession : public std::enable_shared_from_this<WebSocketSession> {
 public:
  explicit WebSocketSession(boost::beast::websocket::stream<boost::beast::tcp_stream> websocket,
                            std::shared_ptr<WebSocketHub> hub);

  void run(boost::beast::http::request<boost::beast::http::string_body> request);
  void send(std::string message);

 private:
  void on_accept(boost::beast::error_code ec);
  void read();
  void on_read(boost::beast::error_code ec, std::size_t bytes_transferred);
  void on_write(boost::beast::error_code ec, std::size_t bytes_transferred);
  void close();

  boost::beast::websocket::stream<boost::beast::tcp_stream> websocket_;
  boost::beast::flat_buffer buffer_;
  boost::asio::strand<boost::asio::any_io_executor> strand_;
  std::shared_ptr<WebSocketHub> hub_;
  std::deque<std::string> write_queue_;
};

}  // namespace llob::gateway
