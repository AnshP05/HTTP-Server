#include <sys/socket.h>
#include <iostream>
#include <unistd.h>
#include <netinet/in.h>
#include <cstdio>
#include <string>
#include "http.hpp"
#include <fstream>
#include <sstream>
std::string contentTypeFor(const std::string& filename) {
	size_t pos = filename.find_last_of('.');
	if (pos == std::string::npos) return "application/octet-stream";
	const std::string end = filename.substr(pos);
	if (end == ".txt") {
		return "text/plain";
	} else if (end == ".html") {
		return "text/html";
	} else if (end == ".css") {
		return "text/css";
	} else {
		return "application/octet-stream";
	}
}
ssize_t respond(int clientSocket, const HttpRequest& request, ParseStatus status){
	if (status == ParseStatus::Invalid) {
		const char response[] =
			"HTTP/1.1 400 Bad Request\r\n"
			"Content-Length: 0\r\n"
			"Connection: close\r\n"
			"\r\n";
		return send(clientSocket, response, sizeof(response) - 1, 0);
	} else {
		std::cout << "Complete request\n";
		const std::string& method = request.method;
		const std::string& path = request.path;
		if (method == "GET" && path == "/") {
			std::string body = "Hello";
			std::string response = "HTTP/1.1 200 OK\r\n" 
			"Content-Type: text/plain\r\n"
			"Content-Length: " + std::to_string(body.size()) + 
			"\r\n"+ "Connection: close\r\n" + "\r\n" + body;
			return send(clientSocket, response.data(), response.size(), 0);
		} else if (method == "GET" && (path == "/hello.txt" || path == "/index.html")) {
			std::ifstream file("public" + path, std::ios::binary);
			if (file) {
				constexpr size_t MAX_FILE_SIZE = 1024 * 1024;
				char buffer[4096]; 
				std::string body = "";
				while (file) {
					file.read(buffer, sizeof(buffer));
					auto bytesRead = file.gcount();
					if (file.bad() || (file.fail() && !file.eof()) || body.size() + bytesRead > MAX_FILE_SIZE) {
						const char response[] =
							"HTTP/1.1 500 Internal Server Error\r\n"
							"Content-Length: 0\r\n"
							"Connection: close\r\n"
							"\r\n";
						return send(clientSocket, response, sizeof(response) - 1, 0);
					}
					body.append(buffer, bytesRead);
				}
				std::string response = "HTTP/1.1 200 OK\r\n" 
				"Content-Type: " + contentTypeFor(path.substr(1)) + "\r\n"
				"Content-Length: " + std::to_string(body.size()) + 
				"\r\n"+ "Connection: close\r\n" + "\r\n" + body;
				return send(clientSocket, response.data(), response.size(), 0);
			}
		} else if(method == "POST" && path == "/echo") {
			const std::string& body = request.body;
			std::string response = "HTTP/1.1 200 OK\r\n" 
			"Content-Type: text/plain\r\n"
			"Content-Length: " + std::to_string(body.size()) + "\r\n"
			"Connection: close\r\n"
			"\r\n" + body;
			return send(clientSocket, response.data(), response.size(), 0);
		} 
		const char response[] =
			"HTTP/1.1 404 Not Found\r\n"
			"Content-Length: 0\r\n"
			"Connection: close\r\n"
			"\r\n";
		return send(clientSocket, response, sizeof(response) - 1, 0);
		
	}
}
int main() {
	int sock = socket(AF_INET, SOCK_STREAM, 0);
	if (sock >=  0){
		std::cout << "Success\n" << sock << "\n";
	} else {
		std::perror("socket");
		return 1;
	}
	sockaddr_in address{};

	address.sin_family = AF_INET;
	address.sin_port = htons(8080);
	address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

	int bindSock = bind(sock, reinterpret_cast<const sockaddr*>(&address), sizeof(address));
	
	if (bindSock == 0) {
		std::cout << "Binding Succeded\n";
	} else {
		std::perror("bind");
		close(sock);
		return 1;
	}
	
	int lstn = listen(sock, 5);

	if (lstn == 0) {
		std::cout << "Listening on 127.0.0.1:8080\n";
	} else {
		std::perror("listen");
		close(sock);
		return 1;
	}
	while (true) {
		int csocket = accept(sock, nullptr, nullptr);

		if (csocket >= 0) {
			std::cout << "Client connected: " << csocket << "\n";
		} else {
			std::perror("Accept");
			close(sock);
			return 1;
		}

		char buffer[1024];
		std::string request;
		HttpRequest parsedRequest;
		while (true){
			ssize_t n = recv(csocket, buffer, sizeof(buffer), 0);
			if (n == -1) {
				std::perror("Reciving Error");
				break;
			} else if (n == 0) {
				std::cout << "Connection closed by client\n";
				break;
			} else {
				std::cout << "Bytes recieved: " << n << "\n";
				std::cout.write(buffer, n);
				std::cout << "\n";
				request.append(buffer, n);
				ParseStatus status = parseRequest(request, parsedRequest);
				if (status == ParseStatus::Incomplete) {
					continue;
				} 
				ssize_t s = respond(csocket, parsedRequest, status);
				if (s == -1) {
					std::perror("send");
					break;
				} else if (s > 0) {
					std::cout << s << " bytes sent to OS for sending\n";
				}
				break;		
			}
		}
		close(csocket);
	}
	
	close(sock);
	return 0;
}
