//
// Created by isira.h on 11/22/26.
//

#include "models/http_request.hpp"

#include <filesystem>
#include <string>
#include <vector>
#include <boost/algorithm/string.hpp>

HttpRequest::HttpRequest(const std::string &request) {
    std::vector<std::string> lines;
    boost::split(lines, request, boost::is_any_of("\n"));
    std::vector<std::string> line_1_items;
    boost::split(line_1_items, lines[0], boost::is_any_of(" "));
    this->path = std::filesystem::current_path().string() + line_1_items[1];
    path.pop_back();    // removing trailing /
    this->method = HttpMethod::toHttpMethod(line_1_items[0]);

    // protecting against path escalation
    if (path.contains("..")) {
        boost::replace_all(path, "..", "");
    }
}
