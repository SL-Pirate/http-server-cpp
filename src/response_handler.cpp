//
// Created by isira.h on 11/22/26.
//

#include <fstream>

#include "http_server.hpp"

asio::awaitable<void> response_handler(asio::ip::tcp::socket socket, HttpRequest request) {
    std::fstream file(request.path, std::ios::in);
    auto buffer = new char[BUFFER_SIZE + 1];

    while (file.read(buffer, BUFFER_SIZE) || file.gcount() > 0) {
        auto read = file.gcount();
        if (buffer == nullptr) break;
        co_await asio::async_write(socket, asio::buffer(buffer, read), asio::use_awaitable);
    }

    delete[] buffer;
    file.close();
}
