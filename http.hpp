#pragma once
#include <string>
#include <unordered_map>
struct HttpRequest {
    std::string method;
    std::string path;
    std::string version;
    std::unordered_map<std::string, std::string> headers;
    std::string body;
};

enum class ParseStatus {
    Complete,
    Incomplete,
    Invalid
};

ParseStatus parseRequest(const std::string& rawRequest, HttpRequest& result);