#include <arpa/inet.h>
#include <bit>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <string>
#include <unistd.h>
#include <vector>

template <typename Iter>
std::int16_t readInt16(Iter &it, Iter end)
{
    if (std::distance(it, end) < 2)
    {
        throw std::runtime_error("Buffer underrun (int16)");
    }

    std::array<std::uint8_t, 2> result{static_cast<std::uint8_t>(*it),
                                       static_cast<std::uint8_t>(*(it + 1))};
    it += 2;

    return ntohs(std::bit_cast<std::uint16_t>(result));
}

template <typename Iter>
std::int32_t readInt32(Iter &it, Iter end)
{
    if (std::distance(it, end) < 4)
    {
        throw std::runtime_error("Buffer underrun (int32)");
    }

    std::array<std::uint8_t, 4> result{static_cast<std::uint8_t>(*it),
                                       static_cast<std::uint8_t>(*(it + 1)),
                                       static_cast<std::uint8_t>(*(it + 2)),
                                       static_cast<std::uint8_t>(*(it + 3))};
    it += 4;

    return ntohl(std::bit_cast<std::uint32_t>(result));
}

template <typename Iter>
uint32_t readUnsignedVarInt(Iter &it, Iter end)
{
    std::uint32_t value = 0;
    int shift = 0;
    while (true)
    {
        if (it == end)
        {
            throw std::runtime_error("Buffer underrun (varint)");
        }

        std::uint8_t byte = *it++;
        value |= (byte & 0x7F) << shift; // extract lower 7 bits and accumulate into result

        if ((byte & 0x80) == 0) // continuation bit (MSB) cleared: this is the final varint byte — lower 7 bits are data, so stop reading more bytes
        {
            break;
        }

        shift += 7;

        if (shift > 28) // this check ensures the varint doesn't exceed 5 bytes, and each byte contributes 7 bits of data(5 * 7 = 35 bits but we only use 32), which is the maximum needed to represent a 32-bit unsigned integer
        {
            throw std::runtime_error("VarInt too long");
        }
    }

    return value;
}

template <typename Iter>
std::string readCompactString(Iter &it, Iter end)
{
    std::uint32_t length = 0;
    try
    {
        length = readUnsignedVarInt(it, end);
    }
    catch (std::runtime_error error)
    {
        std::cerr << "Reading unsigned variable integer failed: " << error.what();
    }

    if (length == 0)
    {
        return "";
    }

    if (std::distance(it, end) < static_cast<long>(length - 1))
    {
        throw std::runtime_error("Buffer underrun (compactString)");
    }

    std::string result(it, it + (length - 1));
    it += (length - 1);

    return result;
}

struct Tag
{
    std::uint32_t id;
    std::string value;
};

template <typename Iter>
Tag readElement(Iter &it, Iter end)
{
    Tag result;

    try
    {
        result.id = readUnsignedVarInt(it, end);
        result.value = readCompactString(it, end);
    }
    catch (std::runtime_error error)
    {
        std::cerr << "Runtime error caught: " << error.what();
    }

    return result;
}

template <typename T, typename Iter>
std::vector<T> readCompactArray(Iter &it, Iter end)
{
    std::uint32_t length = 0;
    try
    {
        length = readUnsignedVarInt(it, end);
    }
    catch (std::runtime_error error)
    {
        std::cerr << "Reading unsigned variable integer failed: " << error.what();
    }

    if (length == 0)
    {
        return {};
    }

    std::vector<T> result;
    result.reserve(length - 1);

    for (auto i = 0; i < length - 1; i++)
    {
        result.push_back(readElement(it, end));
    }

    return result;
}

template <typename T>
struct KafkaRequestHeaderV2
{
    std::int16_t requestApiKey;
    std::int16_t requestApiVersion;
    std::int32_t correlationId;
    std::string clientId;
    std::vector<T> tagBuffer;
};

template <typename T>
KafkaRequestHeaderV2<T> createRequestHeaderFromBuffer(std::vector<std::uint8_t> const &buffer)
{
    auto it = std::begin(buffer) + sizeof(std::int32_t); // skips the 4 bytes from the messageSize
    auto end = std::end(buffer);

    KafkaRequestHeaderV2<T> result;

    try
    {
        result.requestApiKey = readInt16(it, end);
        result.requestApiVersion = readInt16(it, end);
        result.correlationId = readInt32(it, end);
        result.clientId = readCompactString(it, end);
        result.tagBuffer = readCompactArray<T>(it, end);
    }
    catch (std::runtime_error error)
    {
        std::cerr << "Runtime exception caught: " << error.what();
    }

    return result;
}

std::int32_t readMessageSize(std::vector<std::uint8_t> const &buffer)
{
    auto it = std::begin(buffer);
    auto end = std::end(buffer);
    return htonl(readInt32(it, end));
}

int main(int argc, char *argv[])
{
    // Disable output buffering
    std::cout << std::unitbuf;
    std::cerr << std::unitbuf;

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0)
    {
        std::cerr << "Failed to create server socket: \n";
        return 1;
    }

    // Since the tester restarts your program quite often, setting SO_REUSEADDR
    // ensures that we don't run into 'Address already in use' errors
    int reuse = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0)
    {
        close(server_fd);
        std::cerr << "setsockopt failed: \n";
        return 1;
    }

    struct sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(9092);

    if (bind(server_fd, reinterpret_cast<struct sockaddr *>(&server_addr), sizeof(server_addr)) != 0)
    {
        close(server_fd);
        std::cerr << "Failed to bind to port 9092\n";
        return 1;
    }

    int connection_backlog = 5;
    if (listen(server_fd, connection_backlog) != 0)
    {
        close(server_fd);
        std::cerr << "listen failed\n";
        return 1;
    }

    std::cout << "Waiting for a client to connect...\n";

    struct sockaddr_in client_addr{};
    socklen_t client_addr_len = sizeof(client_addr);

    int client_fd = accept(server_fd, reinterpret_cast<struct sockaddr *>(&client_addr), &client_addr_len);

    std::cout << "Client connected\n";

    std::vector<std::uint8_t> buffer(1024);
    ssize_t bytesReceived = recv(client_fd, buffer.data(), buffer.size(), 0);
    auto const messageSize = readMessageSize(buffer);

    auto requestHeader = createRequestHeaderFromBuffer<Tag>(buffer);

    auto const correlationId = htonl(requestHeader.correlationId);

    if (send(client_fd, &messageSize, sizeof(messageSize), 0) == -1)
    {
        std::cerr << "Failed to send message size!\nSkipping sending correlation ID...";
    }
    else if (send(client_fd, &correlationId, sizeof(correlationId), 0) == -1)
    {
        std::cerr << "Meassage size was sent but failed to send correlation ID!\n";
    }

    close(client_fd);
    close(server_fd);
    return 0;
}