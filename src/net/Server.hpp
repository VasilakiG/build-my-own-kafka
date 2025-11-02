#pragma once

#include <cstdint>
#include <string>

namespace net
{
    class Server
    {
    public:
        explicit Server(std::uint16_t port);
        ~Server();

        void run();

    private:
        int server_fd{-1};
        int client_fd{-1};
    };
}
