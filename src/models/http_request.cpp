//
// Created by isira.h on 11/22/26.
//

#include "models/http_request.hpp"

#include <string>
#include <vector>
#include <boost/algorithm/string.hpp>

#include "http_server.hpp"

HttpRequest::HttpRequest(const std::string &request) {
    std::vector<std::string> lines;
    boost::algorithm::split(lines, request, boost::is_any_of("\n"));
    std::vector<std::string> line_1_items;
    split(line_1_items, lines[0], boost::is_any_of(" "));
    // protecting against path escalation
    if (line_1_items[1].contains("..")) {
        boost::replace_all(line_1_items[1], "..", "");
    }
    this->path = cwd + line_1_items[1];
    if (path.ends_with('/')) {
        path.pop_back(); // removing trailing /
    }
    this->method = HttpMethod::toHttpMethod(line_1_items[0]);

    for (int i = 1; i < lines.size(); i++) {
        boost::trim(lines[i]);
        if (lines[i].empty()) break;;
        std::vector<std::string> header_key_value;
        boost::split(header_key_value, lines[i], boost::is_any_of(":"));
        std::ranges::for_each(header_key_value, [&](auto &item) { boost::trim(item); });
        headers[boost::beast::http::string_to_field(header_key_value[0])] = header_key_value[1];
    }
}
