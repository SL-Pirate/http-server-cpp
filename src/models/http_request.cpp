//
// Created by isira.h on 11/22/26.
//

#include "models/http_request.hpp"

#include <filesystem>
#include <sstream>
#include <string>

HttpRequest::HttpRequest(const std::string& request) {
    std::istringstream string_stream(request);
    std::string first_line;
    std::getline(string_stream, first_line);
    std::istringstream first_line_stream(first_line);
    std::string _path;
    for (int i = 0; i < 2; i++) {
        std::getline(first_line_stream, _path, ' ');
    }
    this->path =  std::filesystem::current_path().string() + _path;
}
