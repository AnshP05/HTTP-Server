#include "http.hpp"
#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstddef>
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
        if (key.find_first_of(" \t") != std::string::npos) return false;
        headers[key] = value;

        start = end + 2;
    }
}
static ParseStatus parseBody(const std::string& rawRequest, HttpRequest& result) {
    if (result.headers.find("transfer-encoding") != result.headers.end()) {
        return ParseStatus::Invalid;
    }
    auto it = result.headers.find("content-length");
    if (it == result.headers.end()) {
        return ParseStatus::Complete;
    }
    size_t size = 0;
    const std::string& val = it->second;
    auto [ptr, ec] = std::from_chars(val.data(), val.data() + val.size(), size);
    if (ec != std::errc() || ptr != val.data()+ val.size()) {
        return ParseStatus::Invalid;
    }
    constexpr size_t MAX_BODY_SIZE = 1048576;
    if (size > MAX_BODY_SIZE) {
        return ParseStatus::Invalid;
    }

    size_t start = rawRequest.find("\r\n\r\n");
    if (start == std::string::npos) {
        return ParseStatus::Invalid;
    }

    size_t end = rawRequest.size();
    size_t bodyStart = start + 4;
    if (end - bodyStart < size) {
        return ParseStatus::Incomplete;
    }

    result.body = rawRequest.substr(bodyStart, size);

    return ParseStatus::Complete;

}

ParseStatus parseRequest(const std::string& rawRequest, HttpRequest& result) {
    result = HttpRequest{};
    constexpr size_t MAX_HEAD_SIZE = 8192;
    size_t header_end = rawRequest.find("\r\n\r\n");
    if (header_end == std::string::npos) {
        if (rawRequest.size() >= MAX_HEAD_SIZE) {
            return ParseStatus::Invalid;
        } else {
            return ParseStatus::Incomplete;
        }
    } else if (header_end + 4 > MAX_HEAD_SIZE) {
        return ParseStatus::Invalid;
    }
    if (!parseRequestLine(rawRequest, result)) {
        return ParseStatus::Invalid;
    }
    if (!parseHeaders(rawRequest, result)) {
        return ParseStatus::Invalid;
    }
    return parseBody(rawRequest, result);
}
