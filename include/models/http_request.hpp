//
// Created by isira.h on 11/22/26.
//

# pragma once

#include <string>

#include "http_methods.hpp"

struct HttpRequest {
    std::string path;
    HttpMethod::Method method;

    explicit HttpRequest(const std::string &request);
};
