#pragma once

#include <filesystem>
#include <boost/asio.hpp>

#include "models/http_request.hpp"

#define DEFAULT_SERVER_PORT 8080
#define BUFFER_SIZE 4096
#define MIN_COMPRESSION_SIZE 1024

boost::asio::awaitable<void> http_server(int server_port);

boost::asio::awaitable<void> request_handler(boost::asio::ip::tcp::socket socket);

boost::asio::awaitable<void> response_handler(boost::asio::ip::tcp::socket socket, HttpRequest request);

inline std::string cwd = std::filesystem::current_path().string();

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
