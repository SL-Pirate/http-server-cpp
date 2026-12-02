//
// Created by isira.h on 11/22/26.
//

#include <filesystem>
#include <fstream>
#include <iostream>
#include <boost/algorithm/string/classification.hpp>
#include <boost/algorithm/string/replace.hpp>
#include <boost/algorithm/string/split.hpp>
#include <boost/algorithm/string/trim.hpp>

#include "http_server.hpp"
#include "MimeTypes.h"
#include "models/http_response.hpp"
#include "boost/beast/http.hpp"
#include "compression/compression.hpp"

namespace http = boost::beast::http;

static boost::asio::thread_pool fs_pool(10);

static std::optional<std::vector<DirectoryListing> > listDir(const std::filesystem::path &dir);

static std::optional<std::string> get_mimetype(const std::string &path);

boost::asio::awaitable<void> response_handler(boost::asio::ip::tcp::socket socket, HttpRequest request) {
    auto file = std::make_shared<std::ifstream>(request.path, std::ios::in);
    auto buf = std::make_shared<std::array<char, BUFFER_SIZE> >();
    std::vector<std::string> accept_encodings;
    boost::split(accept_encodings, request.headers[http::field::accept_encoding], boost::is_any_of(","));
    std::ranges::for_each(accept_encodings, [](std::string &item) {
        boost::to_lower(item);
        boost::trim(item);
    });
    std::unique_ptr<Compressor> compressor;
    compressor = Compressor::factory(
        accept_encodings,
        [&socket](
            const unsigned char *buffer,
            const std::size_t n
        ) -> boost::asio::awaitable<void> {
            co_await async_write(socket, boost::asio::buffer(std::format("{:x}\r\n", n)), boost::asio::use_awaitable);
            co_await async_write(
                socket,
                boost::asio::buffer(buffer, n),
                boost::asio::use_awaitable
            );
            co_await async_write(socket, boost::asio::buffer("\r\n", 2), boost::asio::use_awaitable);
        }
    );

    if (!std::filesystem::is_directory(request.path) && file->is_open()) {
        auto headers = std::unordered_map<std::string, std::string>{};
        auto content_len = std::filesystem::file_size(request.path);
        auto mime = get_mimetype(request.path);
        auto can_compress = compressor != nullptr && Compressor::can_compress(mime.value_or(""), content_len);
        if (can_compress) {
            headers[http::to_string(http::field::content_encoding)] = compressor->get_algorithm_name().value();
            headers[http::to_string(http::field::transfer_encoding)] = "chunked";
        } else {
            headers[http::to_string(http::field::content_length)] = std::to_string(content_len);
        }
        headers[http::to_string(http::field::content_disposition)] =
                "inline; filename=\"" + std::filesystem::path(request.path).filename().string() + "\"";
        if (mime.has_value()) {
            headers[http::to_string(http::field::content_type)] = mime.value();
        }
        auto response = FileHttpResponse(HttpStatus::OK, headers, file);
        while (!response.is_closed()) {
            const auto n = response.to_stream(buf);
            if (can_compress && response.get_writing_status() != WRITING_META) {
                co_await compressor->compress(*buf, n);
            } else {
                co_await async_write(socket, boost::asio::buffer(buf->data(), n), boost::asio::use_awaitable);
            }
        }

        if (can_compress) {
            co_await compressor->flush();
            co_await async_write(socket, boost::asio::buffer("0\r\n\r\n"), boost::asio::use_awaitable);
        }
    } else if (std::filesystem::is_directory(request.path) && std::filesystem::exists(request.path + "/index.html")) {
        auto path = request.path + "/index.html";
        auto index = std::make_shared<std::ifstream>(path, std::ios::in);

        auto headers = std::unordered_map<std::string, std::string>{};
        auto content_len = std::filesystem::file_size(path);
        auto can_compress = compressor != nullptr && Compressor::can_compress("text/html", content_len);
        if (can_compress) {
            headers[http::to_string(http::field::content_encoding)] = compressor->get_algorithm_name().value();
            headers[http::to_string(http::field::transfer_encoding)] = "chunked";
        } else {
            headers[http::to_string(http::field::content_length)] = std::to_string(content_len);
        }
        headers[http::to_string(http::field::content_disposition)] =
                "inline; filename=\"" + std::filesystem::path(path).filename().string() + "\"";
        headers[http::to_string(http::field::content_type)] = "text/html";

        auto response = FileHttpResponse(HttpStatus::OK, headers, index);
        while (!response.is_closed()) {
            const auto n = response.to_stream(buf);
            if (can_compress && response.get_writing_status() != WRITING_META) {
                co_await compressor->compress(*buf, n);
            } else {
                co_await async_write(socket, boost::asio::buffer(buf->data(), n), boost::asio::use_awaitable);
            }
        }

        if (can_compress) {
            co_await compressor->flush();
            co_await async_write(socket, boost::asio::buffer("0\r\n\r\n"), boost::asio::use_awaitable);
        }
    } else if (std::filesystem::is_directory(request.path) && file->is_open()) {
        auto dir_template = std::string(raw_directory_template, sizeof(raw_directory_template));
        if (request.path == cwd) {
            boost::replace_all(dir_template, "{{back}}", "");
        } else {
            boost::replace_all(dir_template, "{{back}}", "<a class='back' href='..'>&larr; Back</a>");
        }

        boost::replace_all(dir_template, "{{title}}", request.path);
        auto listing = listDir(request.path);
        auto dirs = std::string();
        // ReSharper disable once CppUseStructuredBinding
        for (const auto &item: listing.value()) {
            std::string item_class;
            if (item.is_directory) {
                item_class = "dir";
            } else {
                item_class = "file";
            }

            dirs
                    .append("<li class='")
                    .append(item_class)
                    .append("'><a href='")
                    .append(item.directory_or_filename)
                    .append("/'>")
                    .append(item.directory_or_filename)
                    .append("</a></li>\n");
        }

        boost::replace_all(dir_template, "{{dirs}}", dirs);

        auto headers = std::unordered_map<std::string, std::string>{};
        headers[http::to_string(http::field::content_type)] = "text/html; charset=utf-8";
        auto can_compress = compressor != nullptr && Compressor::can_compress("text/html", dir_template.size());
        if (can_compress) {
            headers[http::to_string(http::field::content_encoding)] = compressor->get_algorithm_name().value();
            headers[http::to_string(http::field::transfer_encoding)] = "chunked";
        } else {
            headers[http::to_string(http::field::content_length)] = std::to_string(dir_template.size());
        }

        auto response = TextHttpResponse(
            HttpStatus::OK,
            headers,
            std::make_shared<std::string>(dir_template)
        );

        while (!response.is_closed()) {
            const auto n = response.to_stream(buf);
            if (can_compress && response.get_writing_status() != WRITING_META) {
                co_await compressor->compress(*buf, n);
            } else {
                co_await async_write(socket, boost::asio::buffer(buf->data(), n), boost::asio::use_awaitable);
            }
        }

        if (can_compress) {
            co_await compressor->flush();
            co_await async_write(socket, boost::asio::buffer("0\r\n\r\n"), boost::asio::use_awaitable);
        }
    } else {
        auto response = TextHttpResponse(
            HttpStatus::NotFound,
            std::unordered_map<std::string, std::string>{},
            nullptr
        );
        while (!response.is_closed()) {
            const auto n = response.to_stream(buf);
            co_await async_write(socket, boost::asio::buffer(buf->data(), n), boost::asio::use_awaitable);
        }
    }
}

std::optional<std::vector<DirectoryListing> > listDir(const std::filesystem::path &dir) {
    std::error_code ec;
    if (!std::filesystem::is_directory(dir, ec)) {
        // doesn't exist, isn't a directory, or couldn't be checked
        return std::nullopt;
    }

    std::vector<DirectoryListing> list;

    for (const std::filesystem::directory_entry &entry: std::filesystem::directory_iterator(dir, ec)) {
        const std::string name = entry.path().filename().string();

        if (entry.is_directory()) {
            list.push_back(DirectoryListing{true, name});
        } else if (entry.is_regular_file()) {
            list.push_back(DirectoryListing{false, name});
        }
    }

    return list;
}

std::optional<std::string> get_mimetype(const std::string &path) {
    auto mime = MimeTypes::getType(path.c_str());
    if (mime == nullptr) {
        return std::nullopt;
    }

    return mime;
}
