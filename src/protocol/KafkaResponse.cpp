#include <KafkaResponse.hpp>

namespace protocol::KafkaResponse
{
    template <typename T>
    Types::KafkaResponseV4 createApiVersion4Response(Types::KafkaRequestHeaderV2<T> const &requestHeader)
    {
        Types::KafkaResponseV4 result;

        switch (requestHeader.requestApiVersion)
        {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
            result.errorCode = static_cast<std::int16_t>(KafkaErrorCodes::NONE);
            break;
        default:
            result.errorCode = static_cast<std::int16_t>(KafkaErrorCodes::UNSUPPORTED_VERSION);
            break;
        }

        return result;
    }

    template Types::KafkaResponseV4 createApiVersion4Response(Types::KafkaRequestHeaderV2<Types::Tag> const &);
}
