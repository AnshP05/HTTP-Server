#include <sys/socket.h>
#include <iostream>
#include <unistd.h>
#include <netinet/in.h>
#include <cstdio>
#include <string>
#include "http.hpp"

int main() {
	int sock = socket(AF_INET, SOCK_STREAM, 0);
	
	if (sock >=  0){
		std::cout << "Success" << sock << "\n";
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
			std::cout << "CLient connected: " << csocket << std::endl;
		} else {
			std::perror("Accept");
			close(sock);
			return 1;
		}

		char buffer[1024];
		std::string request;
		constexpr size_t MAX_HEADER_SIZE = 8192;
		while (true){
			ssize_t n = recv(csocket, buffer, sizeof(buffer), 0);
			if (n == -1) {
				std::perror("Reciving Error");
				break;
			} else if (n == 0) {
				std::cout << "Connection closed by client\n";
				break;
			} else {
				std::cout << "Bytes recieved: " << n << std::endl;
				std::cout.write(buffer, n);
				request.append(buffer, n);
				size_t idx = request.find("\r\n\r\n");
				// Seperator found: within limit or no
				// Not found: within limit or no?
				if (idx != std::string::npos) {
					if (idx > MAX_HEADER_SIZE - 4) {
						std::cout << "Header too big\n";
						break;
					} else {
						const char response[] =
							"HTTP/1.1 200 OK\r\n"
							"Content-Type: text/plain\r\n"
							"Content-Length: 5\r\n"
							"Connection: close\r\n"
							"\r\n"
							"Hello";
						ssize_t s = send(csocket, response, sizeof(response) - 1, 0);
						if (s > 0) {
							std::cout << "Message accepted for transmission\n";
							break;
						} else if (s == 0) {
							std::cout << "Empty message\n";
							break;
						} else {
							std::perror("send");
							break;
						}
					}
				}
				else {
					size_t size = request.size();
					if (size >= MAX_HEADER_SIZE) {
						std::cout << "Header too large, end not found.\n";
						break;
					} else {
						continue;
					}
				}
				
			}
		}
		close(csocket);
	}
	
	close(sock);
	return 0;
}
