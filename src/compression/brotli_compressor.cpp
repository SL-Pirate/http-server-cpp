//
// Created by isira.h on 12/2/26.
//

#include "compression/brotli_compressor.hpp"

BrotliCompressor::BrotliCompressor(const Sink &sink) {
    BrotliEncoderPtr _state(BrotliEncoderCreateInstance(nullptr, nullptr, nullptr));
    this->state = std::move(_state);
    BrotliEncoderSetParameter(state.get(), BROTLI_PARAM_QUALITY, 5);
    this->sink = sink;
}

std::optional<std::string> BrotliCompressor::get_algorithm_name() const {
    return "br";
}

boost::asio::awaitable<void>
BrotliCompressor::compress(std::array<char, BUFFER_SIZE> input_buffer, const std::size_t n) {
    co_await pump(BROTLI_OPERATION_PROCESS, reinterpret_cast<uint8_t *>(input_buffer.data()), n);
}

boost::asio::awaitable<void> BrotliCompressor::flush() {
    co_await pump(BROTLI_OPERATION_FINISH, nullptr, 0);
}

boost::asio::awaitable<void> BrotliCompressor::pump(BrotliEncoderOperation operation, const uint8_t *data,
                                                    std::size_t n) {
    std::size_t avail_in = n;
    const uint8_t *next_in = data;

    do {
        std::uint8_t *next_out = out_buffer.data();
        std::size_t avail_out = out_buffer.size();

        if (!BrotliEncoderCompressStream(state.get(), operation, &avail_in, &next_in, &avail_out, &next_out, nullptr)) {
            throw std::runtime_error("BrotliEncoderCompressStream failed");
        }

        if (const auto produced = out_buffer.size() - avail_out; produced > 0) {
            co_await sink(out_buffer.data(), produced);
        }
    } while (avail_in > 0 || BrotliEncoderHasMoreOutput(state.get()));
}
