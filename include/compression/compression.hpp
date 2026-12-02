//
// Created by isira.h on 11/29/26.
//

#pragma once

#include <vector>

#include "http_server.hpp"

class Compressor {
public:
    using Sink = std::function<boost::asio::awaitable<void>(const unsigned char *, std::size_t)>;

protected:
    Sink sink;
    Compressor() = default;

public:
    static std::unique_ptr<Compressor> factory(std::vector<std::string> accepted_algorithms, const Sink& sink);

    virtual ~Compressor() = default;

    static bool can_compress(std::string_view mime, size_t size);

    [[nodiscard]] virtual std::optional<std::string> get_algorithm_name() const = 0;

    virtual boost::asio::awaitable<void> compress(std::array<char, BUFFER_SIZE> input_buffer, std::size_t n) = 0;

    virtual boost::asio::awaitable<void> flush() = 0;
};
