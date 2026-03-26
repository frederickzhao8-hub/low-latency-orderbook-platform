#pragma once

#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/strand.hpp>
#include <boost/beast/core/flat_buffer.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/version.hpp>

#include <memory>
#include <string>

#include "engine/engine_service.hpp"
#include "gateway/websocket_hub.hpp"

namespace llob::gateway {

struct AppContext {
  std::shared_ptr<engine::EngineService> engine;
  std::shared_ptr<WebSocketHub> websocket_hub;
};

class HttpSession : public std::enable_shared_from_this<HttpSession> {
 public:
  HttpSession(boost::asio::ip::tcp::socket socket, AppContext context);

  void run();

 private:
  void do_read();
  void on_read(boost::beast::error_code ec, std::size_t bytes_transferred);
  void on_write(bool close, boost::beast::error_code ec, std::size_t bytes_transferred);
  void do_close();

  boost::beast::http::response<boost::beast::http::string_body> handle_request(
    boost::beast::http::request<boost::beast::http::string_body>&& request);

  boost::asio::ip::tcp::socket socket_;
  boost::beast::flat_buffer buffer_;
  AppContext context_;
  boost::beast::http::request<boost::beast::http::string_body> request_;
  std::shared_ptr<void> response_;
};

class Listener : public std::enable_shared_from_this<Listener> {
 public:
  Listener(boost::asio::io_context& ioc,
           const boost::asio::ip::tcp::endpoint& endpoint,
           AppContext context);

  void run();

 private:
  void do_accept();
  void on_accept(boost::beast::error_code ec, boost::asio::ip::tcp::socket socket);

  boost::asio::io_context& ioc_;
  boost::asio::ip::tcp::acceptor acceptor_;
  AppContext context_;
};

}  // namespace llob::gateway
