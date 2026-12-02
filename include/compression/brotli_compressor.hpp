//
// Created by isira.h on 12/2/26.
//

#pragma once
#include "compression.hpp"

#include <brotli/encode.h>

class BrotliCompressor : public Compressor {
    using BrotliEncoderPtr = std::unique_ptr<BrotliEncoderState, decltype([](BrotliEncoderStateStruct *s) {
        BrotliEncoderDestroyInstance(s);
    })>;
    BrotliEncoderPtr state;
    std::array<uint8_t, BUFFER_SIZE> out_buffer = std::array<uint8_t, BUFFER_SIZE>();

    boost::asio::awaitable<void> pump(BrotliEncoderOperation operation, const uint8_t *data, std::size_t n);

public:
    explicit BrotliCompressor(const Sink &sink);

    [[nodiscard]] std::optional<std::string> get_algorithm_name() const override;

    boost::asio::awaitable<void> compress(std::array<char, BUFFER_SIZE> input_buffer, std::size_t n) override;

    boost::asio::awaitable<void> flush() override;
};
