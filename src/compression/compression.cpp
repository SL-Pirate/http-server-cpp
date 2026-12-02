//
// Created by isira.h on 11/30/26.
//

#include "compression/compression.hpp"

#include <unordered_set>

#include "compression/brotli_compressor.hpp"
#include "compression/gzip_compressor.hpp"

std::unique_ptr<Compressor> Compressor::factory(std::vector<std::string> accepted_algorithms, const Sink &sink) {
    if (std::ranges::contains(accepted_algorithms, std::string_view("br"))) {
        return std::make_unique<BrotliCompressor>(sink);
    }
    if (std::ranges::contains(accepted_algorithms, std::string_view("gzip"))) {
        return std::make_unique<GzipCompressor>(sink);
    }

    return nullptr;
}

bool Compressor::can_compress(std::string_view mime, const std::size_t size) {
    if (size < MIN_COMPRESSION_SIZE) return false;

    mime = mime.substr(0, mime.find(';')); // drop "; charset=utf-8" etc.
    while (!mime.empty() && std::isspace(static_cast<unsigned char>(mime.back())))
        mime.remove_suffix(1);

    std::string type(mime);
    std::ranges::transform(type, type.begin(),
                           [](unsigned char c) { return std::tolower(c); });

    if (type.starts_with("text/")) return true;
    if (type.ends_with("+json") || type.ends_with("+xml")) return true;

    static const std::unordered_set<std::string_view> types = {
        "application/json", "application/javascript", "application/x-javascript",
        "application/xml", "application/wasm", "application/vnd.ms-fontobject",
        "font/ttf", "font/otf", "image/bmp", "image/x-icon", "image/vnd.microsoft.icon",
    };
    return types.contains(type);
}
