#include <iostream>

#include "http_server.hpp"

#include <CLI/CLI.hpp>

using namespace boost;

int main(const int argc, char *argv[]) {
    CLI::App app{"http-server"};
    int server_port = DEFAULT_SERVER_PORT;
    std::string path;

    app.add_option("-p,--port", server_port, "port number");
    app.add_option("path", path, "path to serve");

    CLI11_PARSE(app, argc, argv);

    if (!path.empty()) {
        cwd = std::filesystem::canonical(path);
    }

    asio::io_context loop;
    asio::co_spawn(loop, http_server(server_port), [](const std::exception_ptr &e) {
        if (e != nullptr) std::rethrow_exception(e);
    });
    loop.run();
}

asio::awaitable<void> http_server(const int server_port) {
    const auto executor = co_await asio::this_coro::executor;
    const auto endpoint = asio::ip::tcp::endpoint(asio::ip::tcp::v6(), server_port);
    asio::ip::tcp::acceptor acceptor(executor);
    acceptor.open(endpoint.protocol());
    acceptor.set_option(asio::ip::v6_only(false));
    acceptor.set_option(asio::ip::tcp::acceptor::reuse_address(true));
    acceptor.bind(endpoint);
    acceptor.listen();

    std::cout << "Http server listening in port " << server_port << " serving files under " << cwd <<
            std::endl;

    for (;;) {
        asio::ip::tcp::socket socket = co_await acceptor.async_accept(asio::use_awaitable);
        asio::co_spawn(executor, request_handler(std::move(socket)), asio::detached);
    }
}
