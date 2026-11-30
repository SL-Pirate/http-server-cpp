#pragma once

#include <boost/asio.hpp>

#include "models/http_request.hpp"

#define SERVER_PORT 8080
#define BUFFER_SIZE 4096
#define MIN_COMPRESSION_SIZE 1024

using namespace boost;

asio::awaitable<void> http_server();

asio::awaitable<void> request_handler(asio::ip::tcp::socket socket);

asio::awaitable<void> response_handler(asio::ip::tcp::socket socket, HttpRequest request);

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wc23-extensions"
constexpr char raw_directory_template[] = {
#embed "../directory.html"
};
#pragma clang diagnostic pop

struct DirectoryListing {
    bool is_directory;
    std::string directory_or_filename;
};
