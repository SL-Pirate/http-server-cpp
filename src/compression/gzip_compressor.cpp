//
// Created by isira.h on 11/30/26.
//

#include <zlib.h>

#include "compression/gzip_compressor.hpp"

GzipCompressor::GzipCompressor(const Sink &sink) {
    if (deflateInit2(&zs, Z_DEFAULT_COMPRESSION, Z_DEFLATED, 15+16, 8, Z_DEFAULT_STRATEGY) != Z_OK) {
        throw std::runtime_error("deflateInit2 failed");
    }
    this->sink = sink;
}

GzipCompressor::~GzipCompressor() {
    deflateEnd(&zs);
}

std::optional<std::string> GzipCompressor::get_algorithm_name() const {
    return "gzip";
}

boost::asio::awaitable<void> GzipCompressor::compress(std::array<char, BUFFER_SIZE> input_buffer, std::size_t n) {
    zs.next_in = reinterpret_cast<Bytef *>(input_buffer.data());
    zs.avail_in = n;
    co_await pump(Z_NO_FLUSH);
}

boost::asio::awaitable<void> GzipCompressor::flush() {
    zs.avail_in = 0;
    co_await pump(Z_FINISH);
}

boost::asio::awaitable<void> GzipCompressor::pump(const int flush) {
    do {
        zs.next_out = this->out_buffer.data();
        zs.avail_out = this->out_buffer.size();

        if (deflate(&zs, flush) == Z_STREAM_ERROR) {
            throw std::runtime_error("deflate failed");
        }
        if (const std::size_t produced = this->out_buffer.size() - zs.avail_out; produced != 0) {
            co_await sink(out_buffer.data(), produced);
        }
    } while (zs.avail_out == 0);
}
