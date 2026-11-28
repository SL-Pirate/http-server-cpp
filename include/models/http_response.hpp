//
// Created by isira.h on 11/24/26.
//

#pragma once
#include <memory>
#include <unordered_map>
#include <boost/asio/buffer.hpp>
#include <http_status_codes.hpp>

#include "http_server.hpp"

enum class Method;

template<typename T>
class HttpResponse {
protected:
    int pointer = 0;
    int meta_written = 0;
    bool is_meta_written = false;
    bool _is_closed = false;
    std::shared_ptr<std::vector<char> > meta = nullptr;

    void write_string(const std::shared_ptr<std::vector<char> > &buffer, const std::string &content);

    std::shared_ptr<std::vector<char> > generate_meta();

    int write_meta(const std::shared_ptr<std::array<char, BUFFER_SIZE> > &buffer);

public:
    const HttpStatus::Code status_code;
    const std::unordered_map<std::string, std::string> headers;
    const std::shared_ptr<T> body;

    HttpResponse(
        const HttpStatus::Code status_code,
        const std::unordered_map<std::string, std::string> &headers,
        const std::shared_ptr<T> &body
    ) : status_code(status_code),
        headers(headers),
        body(body) {
    }

    bool is_closed() const { return _is_closed; };

    virtual ~HttpResponse() = default;

    virtual int to_stream(std::shared_ptr<std::array<char, BUFFER_SIZE> > buffer) = 0;
};

class TextHttpResponse : public HttpResponse<std::string> {
public:
    TextHttpResponse(
        const HttpStatus::Code status_code,
        const std::unordered_map<std::string, std::string> &headers,
        const std::shared_ptr<std::string> &body
    ) : HttpResponse(status_code, headers, body) {
    }

    int to_stream(std::shared_ptr<std::array<char, BUFFER_SIZE> > buffer) override;
};

class FileHttpResponse : HttpResponse<std::ifstream> {
public:
    FileHttpResponse(
        const HttpStatus::Code status_code,
        const std::unordered_map<std::string, std::string> &headers,
        const std::shared_ptr<std::ifstream> &body
    ) : HttpResponse(status_code, headers, body) {
    }

    int to_stream(std::shared_ptr<std::array<char, BUFFER_SIZE> > buffer) override;
};

// class BinaryHttpResponse : HttpResponse<std::pmr::vector<std::byte> > {
// public:
//     BinaryHttpResponse(
//         const HttpStatus::Code status_code,
//         const std::unordered_map<std::string, std::string> &headers,
//         const std::shared_ptr<std::pmr::vector<std::byte> > &body
//     ) : HttpResponse(status_code, headers, body) {
//     }
//
//     std::ostream to_stream() const override;
// };

// class StreamHttpResponse : HttpResponse<std::istream> {
// public:
//     StreamHttpResponse(
//         const HttpStatus::Code status_code,
//         const std::unordered_map<std::string, std::string> &headers,
//         const std::shared_ptr<std::istream> &body
//     ) : HttpResponse(status_code, headers, body) {
//     }
//
//     std::ostream to_stream() const override;
// };
