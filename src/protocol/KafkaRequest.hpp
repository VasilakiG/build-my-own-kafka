#pragma once

#include <KafkaPrimitives.hpp>
#include <KafkaElements.hpp>
#include <Types.hpp>
#include <vector>

namespace protocol::KafkaRequest
{
    std::int32_t readMessageSize(std::vector<std::uint8_t> const &buffer);

    template <typename T>
    Types::KafkaRequestHeaderV2<T> createRequestHeaderFromBuffer(std::vector<std::uint8_t> const &buffer);
}
