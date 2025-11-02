#include <Server.hpp>
#include <KafkaRequest.hpp>
#include <KafkaResponse.hpp>
#include <Types.hpp>
#include <arpa/inet.h>
#include <iostream>
#include <unistd.h>
#include <vector>

namespace net
{
    Server::Server(std::uint16_t port)
    {
        this->server_fd = socket(AF_INET, SOCK_STREAM, 0);
        if (this->server_fd < 0)
        {
            throw std::runtime_error("Failed to create server socket");
        }

        // Since the tester restarts the program quite often, setting SO_REUSEADDR ensures that we don't run into 'Address already in use' errors
        int reuse = 1;
        if (setsockopt(this->server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0)
        {
            throw std::runtime_error("setsockopt failed");
        }

        struct sockaddr_in server_addr{};
        server_addr.sin_family = AF_INET;
        server_addr.sin_addr.s_addr = INADDR_ANY;
        server_addr.sin_port = htons(port);

        if (bind(this->server_fd, reinterpret_cast<struct sockaddr *>(&server_addr), sizeof(server_addr)) != 0)
        {
            throw std::runtime_error("Failed to bind to port 9092");
        }

        int connection_backlog = 5;
        if (listen(this->server_fd, connection_backlog) != 0)
        {
            throw std::runtime_error("listen failed");
        }
    }

    Server::~Server()
    {
        close(this->client_fd);
        close(this->server_fd);
    }

    void Server::run()
    {
        std::cout << "Waiting for a client to connect...\n";

        struct sockaddr_in client_addr{};
        socklen_t client_addr_len = sizeof(client_addr);
        this->client_fd = accept(server_fd, reinterpret_cast<struct sockaddr *>(&client_addr), &client_addr_len);

        std::cout << "Client connected\n";

        std::vector<std::uint8_t> buffer(1024);
        ssize_t bytesReceived = recv(this->client_fd, buffer.data(), buffer.size(), 0);

        auto const messageSize = protocol::KafkaRequest::readMessageSize(buffer);
        auto header = protocol::KafkaRequest::createRequestHeaderFromBuffer<protocol::Types::Tag>(buffer);
        auto response = protocol::KafkaResponse::createApiVersion4Response(header);

        auto const correlationId = htonl(header.correlationId);
        auto const apiVersionErrorCode = htons(response.errorCode);

        if (send(this->client_fd, &messageSize, sizeof(messageSize), 0) == -1)
        {
            throw std::runtime_error("Failed to send message size!\nSkipping sending correlation ID...");
        }
        else if (send(this->client_fd, &correlationId, sizeof(correlationId), 0) == -1)
        {
            throw std::runtime_error("Message size was sent, but failed to send correlation ID!\nSkipping sending error code...");
        }
        else if (send(this->client_fd, &apiVersionErrorCode, sizeof(apiVersionErrorCode), 0) == -1)
        {
            throw std::runtime_error("Message size and correlation ID were sent, but failed to send API version!\n");
        }
    }
}
