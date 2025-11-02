#include <KafkaRequest.hpp>
#include <arpa/inet.h>
#include <stdexcept>

namespace protocol::KafkaRequest
{
    std::int32_t readMessageSize(std::vector<std::uint8_t> const &buffer)
    {
        auto it = std::begin(buffer);
        auto end = std::end(buffer);
        return htonl(KafkaPrimitives::readInt32(it, end));
    }

    template <typename T>
    Types::KafkaRequestHeaderV2<T> createRequestHeaderFromBuffer(std::vector<std::uint8_t> const &buffer)
    {
        auto it = std::begin(buffer) + sizeof(std::int32_t); // skips the 4 bytes from the messageSize
        auto end = std::end(buffer);

        Types::KafkaRequestHeaderV2<T> result;

        try
        {
            result.requestApiKey = KafkaPrimitives::readInt16(it, end);
            result.requestApiVersion = KafkaPrimitives::readInt16(it, end);
            result.correlationId = KafkaPrimitives::readInt32(it, end);
            result.clientId = KafkaPrimitives::readCompactString(it, end);
            result.tagBuffer = KafkaElements::readCompactArray<T>(it, end);
        }
        catch (const std::runtime_error &error)
        {
            std::cerr << "Runtime exception caught: " << error.what();
        }

        return result;
    }

    // Explicit instantiation for Tag
    template Types::KafkaRequestHeaderV2<Types::Tag> createRequestHeaderFromBuffer(std::vector<std::uint8_t> const &);
}
