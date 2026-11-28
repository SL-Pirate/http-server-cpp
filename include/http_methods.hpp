//
// Created by isira.h on 11/28/26.
//

#pragma once

#include <string_view>
#include <boost/algorithm/string/case_conv.hpp>

namespace HttpMethod {
    enum class Method { Get, Head, Post, Put, Delete, Connect, Options, Trace, Patch };

    constexpr std::string_view toString(const Method m) {
        switch (m) {
            case Method::Get: return "GET";
            case Method::Head: return "HEAD";
            case Method::Post: return "POST";
            case Method::Put: return "PUT";
            case Method::Delete: return "DELETE";
            case Method::Connect: return "CONNECT";
            case Method::Options: return "OPTIONS";
            case Method::Trace: return "TRACE";
            case Method::Patch: return "PATCH";
        }
        return {};
    }

    constexpr Method toHttpMethod(std::string &method) {
        boost::to_upper(method);
        if (method == "GET") {
            return Method::Get;
        }
        if (method == "HEAD") {
            return Method::Head;
        }
        if (method == "POST") {
            return Method::Post;
        }
        if (method == "PUT") {
            return Method::Put;
        }
        if (method == "DELETE") {
            return Method::Delete;
        }
        if (method == "CONNECT") {
            return Method::Connect;
        }
        if (method == "OPTIONS") {
            return Method::Options;
        }
        if (method == "TRACE") {
            return Method::Trace;
        }
        if (method == "PATCH") {
            return Method::Patch;
        }

        return Method::Get;
    }
}
