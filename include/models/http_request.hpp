//
// Created by isira.h on 11/22/26.
//

# pragma once

#include <string>
#include <boost/beast/http/field.hpp>

#include "http_methods.hpp"

struct HttpRequest {
    std::string path;
    HttpMethod::Method method;
    std::unordered_map<boost::beast::http::field, std::string> headers = std::unordered_map<boost::beast::http::field, std::string>{};

    explicit HttpRequest(const std::string &request);
};
