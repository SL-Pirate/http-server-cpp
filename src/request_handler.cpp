#include <iostream>
#include <sstream>
#include <string>
#include <asio/awaitable.hpp>
#include <asio/ip/tcp.hpp>
#include <pstl/glue_execution_defs.h>

#include "http_server.hpp"
#include "models/http_request.hpp"

asio::awaitable<void> request_handler(asio::ip::tcp::socket socket) {
    // ReSharper disable once CppTooWideScope
    std::array<char, BUFFER_SIZE> buffer{};
    const auto req_raw = std::make_shared<std::vector<char> >();
    try {
        while (true) {
            const std::size_t n = co_await socket.async_read_some(asio::buffer(buffer), asio::use_awaitable);
            req_raw->assign(buffer.begin(), buffer.begin() + n);
            buffer.fill('\0');
            if (BUFFER_SIZE > n || 0 > n) break;
        }

        const std::string req(req_raw->begin(), req_raw->end());
        co_await response_handler(std::move(socket), HttpRequest{req});
    } catch (std::exception &e) {
        std::cerr << e.what() << std::endl;
    }
}
