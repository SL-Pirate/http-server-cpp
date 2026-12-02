//
// Created by isira.h on 11/30/26.
//

#pragma once

#include <zlib.h>
#include <boost/asio.hpp>

#include "compression.hpp"

class GzipCompressor : public Compressor {
    z_stream zs{};
    std::array<unsigned char, BUFFER_SIZE> out_buffer{};
    Sink sink;

    boost::asio::awaitable<void> pump(int flush);

public:
    explicit GzipCompressor(const Sink &sink);

    GzipCompressor(const GzipCompressor &) = delete;

    ~GzipCompressor() override;

    GzipCompressor &operator=(const GzipCompressor &) = delete;

    boost::asio::awaitable<void> compress(std::array<char, BUFFER_SIZE> input_buffer, std::size_t n) override;

    boost::asio::awaitable<void> flush() override;

    [[nodiscard]] std::optional<std::string> get_algorithm_name() const override;
};
