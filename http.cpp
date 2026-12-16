#include "http.hpp"
#include <algorithm>
#include <cctype>
static bool parseRequestLine(const std::string& rawRequest, HttpRequest& result) {
    size_t endIndex = rawRequest.find("\r\n");
    if (endIndex == std::string::npos) return false;

    std::string requestLine = rawRequest.substr(0, endIndex);
    size_t firstSpace = requestLine.find(' ');
    if (firstSpace == std::string::npos || firstSpace == 0) return false;

    size_t secondSpace = requestLine.find(' ', firstSpace + 1);
    if (secondSpace == std::string::npos || secondSpace == firstSpace + 1 || secondSpace == requestLine.size() - 1) return false;
    if (requestLine.find(' ', secondSpace + 1) != std::string::npos) return false;

    result.method = requestLine.substr(0, firstSpace);
    result.path = requestLine.substr(firstSpace + 1, secondSpace - firstSpace - 1);
    result.version = requestLine.substr(secondSpace + 1);

    return true;
}

// Helper
static std::string trim(const std::string& value) {
    size_t start = value.find_first_not_of(" \t");
    if (start == std::string::npos) return "";
    size_t end = value.find_last_not_of(" \t");
    return value.substr(start, end - start + 1);
}
static bool parseHeaders(const std::string& rawRequest, HttpRequest& result) {
    size_t endIndex = rawRequest.find("\r\n");
    if (endIndex == std::string::npos) return false;

    size_t start = endIndex + 2;
    std::unordered_map<std::string, std::string>& headers = result.headers;
    while (true) {
        size_t end = rawRequest.find("\r\n", start);
        if (end == std::string::npos) return false;
        if (end == start) return true;

        size_t colon = rawRequest.find(':', start);
        if (colon == std::string::npos || colon >= end || colon == start) return false;
        std::string key = rawRequest.substr(start, colon - start);
        std::transform(key.begin(), key.end(), key.begin(),[] (unsigned char c) { return std::tolower(c);});
        std::string value = trim(rawRequest.substr(colon + 1, end - colon - 1));
        if (headers.find(key) != headers.end()) return false;

        headers[key] = value;

        start = end + 2;
    }
}






bool parseRequest(const std::string& rawRequest, HttpRequest& result) {
    result = HttpRequest{};
    if (!parseRequestLine(rawRequest, result)) {
        return false;
    }
    if (!parseHeaders(rawRequest, result)) {
        return false;
    }
    return true;
}