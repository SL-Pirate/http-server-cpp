//
// Created by isira.h on 11/28/26.
//

#include "models/http_response.hpp"

#include <fstream>

template<typename T>
// ReSharper disable once CppMemberFunctionMayBeStatic
std::shared_ptr<std::vector<char> > HttpResponse<T>::generate_meta() {
    const auto buffer = std::make_shared<std::vector<char> >();
    write_string(
        buffer,
        std::string("HTTP/1.1 ")
        .append(std::to_string(status_code))
        .append(" ")
        .append(HttpStatus::reasonPhrase(status_code))
        .append("\r\n")
    );

    for (const auto &[key, value]: headers) {
        auto header = std::string(key).append(": ").append(value).append("\r\n");
        write_string(buffer, header);
    }
    write_string(buffer, "\r\n");

    return buffer;
}

template<typename T>
// ReSharper disable once CppMemberFunctionMayBeStatic
void HttpResponse<T>::write_string(const std::shared_ptr<std::vector<char> > &buffer, const std::string &content) {
    for (auto character: content) {
        buffer->push_back(character);
    }
}

template<typename T>
int HttpResponse<T>::write_meta(const std::shared_ptr<std::array<char, BUFFER_SIZE> > &buffer) {
    writing_status = WRITING_META;
    if (is_meta_written) return 0;
    if (this->meta == nullptr) {
        this->meta = generate_meta();
    }
    if (meta_written < this->meta->size()) {
        for (int i = 0; i < meta->size(); i++) {
            (*buffer)[i] = this->meta->at(meta_written);
            meta_written++;
            if (meta_written >= BUFFER_SIZE - 1) {
                return BUFFER_SIZE;
            }

            is_meta_written = true;
        }
    } else {
        if (!is_meta_written) {
            is_meta_written = true;
            return meta_written % BUFFER_SIZE;
        }
    }
    return meta_written;
}

long TextHttpResponse::to_stream(const std::shared_ptr<std::array<char, BUFFER_SIZE> > buffer) {
    if (is_closed()) return 0;

    if (!is_meta_written) {
        return write_meta(buffer);
    }

    writing_status = WRITING_BODY;

    if (body == nullptr) {
        writing_status = WRITING_COMPLETE;
        _is_closed = true;
        return 0;
    }

    if (pointer < body->size()) {
        for (int i = 0; i < BUFFER_SIZE; i++) {
            if (pointer >= this->body->size()) return pointer % BUFFER_SIZE;
            (*buffer)[i] = this->body->at(pointer++);
            if (pointer % BUFFER_SIZE >= BUFFER_SIZE - 1) {
                return i + 1;
            }
        }
    }

    writing_status = WRITING_COMPLETE;
    _is_closed = true;
    return 0;
}

long FileHttpResponse::to_stream(const std::shared_ptr<std::array<char, BUFFER_SIZE> > buffer) {
    if (is_closed()) return 0;

    if (!is_meta_written) {
        return write_meta(buffer);
    }

    writing_status = WRITING_BODY;
    if (body == nullptr || !body->is_open()) {
        writing_status = WRITING_COMPLETE;
        _is_closed = true;
        return 0;
    }

    body->read(buffer->data(), BUFFER_SIZE - 1); // BUFFER_SIZE -1 for leaving space for the EoF

    if (body->gcount() <= 0) {
        writing_status = WRITING_COMPLETE;
        _is_closed = true;
    }

    return body->gcount();
}
