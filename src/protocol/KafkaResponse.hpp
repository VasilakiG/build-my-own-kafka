#pragma once

#include <Types.hpp>
#include <KafkaErrorCodes.hpp>

namespace protocol::KafkaResponse
{
    template <typename T>
    Types::KafkaResponseV4 createApiVersion4Response(Types::KafkaRequestHeaderV2<T> const &requestHeader);
}
