#include <iostream>

#include "http_server.hpp"

using namespace boost;

int main() {
    asio::io_context loop;
    asio::co_spawn(loop, http_server(), asio::detached);
    loop.run();
}

asio::awaitable<void> http_server() {
    const auto executor = co_await asio::this_coro::executor;
    const auto endpoint = asio::ip::tcp::endpoint(asio::ip::tcp::v6(), SERVER_PORT);
    asio::ip::tcp::acceptor acceptor(executor);
    acceptor.open(endpoint.protocol());
    acceptor.set_option(asio::ip::v6_only(false));
    acceptor.set_option(asio::ip::tcp::acceptor::reuse_address(true));
    acceptor.bind(endpoint);
    acceptor.listen();

    std::cout << "Http server listening in port " << SERVER_PORT << std::endl;

    for (;;) {
        asio::ip::tcp::socket socket = co_await acceptor.async_accept(asio::use_awaitable);
        asio::co_spawn(executor, request_handler(std::move(socket)), asio::detached);
    }
}
