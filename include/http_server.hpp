#pragma once

#include <asio.hpp>

#include "models/http_request.hpp"

#define SERVER_PORT 8080
#define BUFFER_SIZE 1024

asio::awaitable<void> http_server();

asio::awaitable<void> request_handler(asio::ip::tcp::socket socket);

asio::awaitable<void> response_handler(asio::ip::tcp::socket socket, HttpRequest request);
