#include "http.hpp"
#include <cassert>
#include <iostream>

int main() {
    HttpRequest result;

    assert(parseRequest("GET /about HTTP/1.1\r\n", result));

    assert(result.method == "GET");
    assert(result.path == "/about");
    assert(result.version == "HTTP/1.1");

    assert(parseRequest(
        "GET / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "Content-Length: 0\r\n"
        "X-Custom:   Hello World  \r\n"
        "\r\n",
        result
    ));

    assert(result.headers.size() == 3);
    assert(result.headers.at("host") == "localhost");
    assert(result.headers.at("content-length") == "0");
    assert(result.headers.at("x-custom") == "Hello World");

    assert(parseRequest(
        "POST /submit HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "Content-Length: 11\r\n"
        "\r\n"
        "Hello World",
        result
    ));

    assert(result.body == "Hello World");

    std::cout << "All tests passed\n";

    return 0;
}