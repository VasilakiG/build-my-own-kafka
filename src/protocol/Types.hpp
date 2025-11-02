#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace protocol::Types
{
    struct Tag
    {
        std::uint32_t id;
        std::string value;
    };

    template <typename T>
    struct KafkaRequestHeaderV2
    {
        std::int16_t requestApiKey;
        std::int16_t requestApiVersion;
        std::int32_t correlationId;
        std::string clientId;
        std::vector<T> tagBuffer;
    };

    struct KafkaResponseV4
    {
        std::int16_t errorCode;
    };
}
