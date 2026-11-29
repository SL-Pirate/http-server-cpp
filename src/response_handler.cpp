//
// Created by isira.h on 11/22/26.
//

#include <filesystem>
#include <fstream>
#include <boost/algorithm/string/replace.hpp>

#include "http_server.hpp"
#include "MimeTypes.h"
#include "models/http_response.hpp"
#include "boost/beast/http.hpp"

namespace http = beast::http;

static asio::thread_pool fs_pool(10);

static std::optional<std::vector<DirectoryListing> > listDir(const std::filesystem::path &dir);

static std::optional<std::string> get_mimetype(const std::string &path);

asio::awaitable<void> response_handler(asio::ip::tcp::socket socket, HttpRequest request) {
    auto file = std::make_shared<std::ifstream>(request.path, std::ios::in);
    auto buf = std::make_shared<std::array<char, BUFFER_SIZE> >();

    if (!std::filesystem::is_directory(request.path)) {
        auto headers = std::unordered_map<std::string, std::string>{};
        headers[http::to_string(http::field::content_length)] =
                std::to_string(std::filesystem::file_size(request.path));
        headers[http::to_string(http::field::content_disposition)] =
                "inline; filename=\"" + std::filesystem::path(request.path).filename().string() + "\"";
        if (auto mime = get_mimetype(request.path)) {
            headers[http::to_string(http::field::content_type)] = mime.value();
        }
        auto response = FileHttpResponse(HttpStatus::OK, headers, file);
        while (!response.is_closed()) {
            const auto n = response.to_stream(buf);
            co_await asio::async_write(socket, asio::buffer(buf->data(), n), asio::use_awaitable);
        }
    } else {
        auto dir_template = std::string(raw_directory_template, sizeof(raw_directory_template));
        if (request.path == std::filesystem::current_path().string()) {
            replace_all(dir_template, "{{back}}", "");
        } else {
            replace_all(dir_template, "{{back}}", "<a class='back' href='..'>&larr; Back</a>");
        }

        replace_all(dir_template, "{{title}}", request.path);
        if (auto listing = listDir(request.path); !listing.has_value()) {
            auto response = TextHttpResponse(
                HttpStatus::NotFound,
                std::unordered_map<std::string, std::string>{},
                std::make_shared<std::string>(HttpStatus::reasonPhrase(HttpStatus::NotFound))
            );
        } else {
            auto dirs = std::string();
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

            replace_all(dir_template, "{{dirs}}", dirs);
        }

        auto headers = std::unordered_map<std::string, std::string>{};
        headers[http::to_string(http::field::content_type)] = "text/html; charset=utf-8";
        headers[http::to_string(http::field::content_length)] = std::to_string(dir_template.size());

        auto response = TextHttpResponse(
            HttpStatus::OK,
            headers,
            std::make_shared<std::string>(dir_template)
        );

        while (!response.is_closed()) {
            const auto n = response.to_stream(buf);
            co_await asio::async_write(socket, asio::buffer(buf->data(), n), asio::use_awaitable);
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
