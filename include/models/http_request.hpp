//
// Created by isira.h on 11/22/26.
//

# pragma once

#include <string>

struct HttpRequest {
    std::string path;

    explicit HttpRequest(const std::string& request);
};
