#pragma once

#include <Types.hpp>
#include <KafkaPrimitives.hpp>
#include <iostream>

namespace protocol::KafkaElements
{
    template <typename Iter>
    protocol::Types::Tag readElement(Iter &it, Iter end)
    {
        Types::Tag result;

        try
        {
            result.id = protocol::KafkaPrimitives::readUnsignedVarInt(it, end);
            result.value = protocol::KafkaPrimitives::readCompactString(it, end);
        }
        catch (const std::runtime_error &error)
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
            length = protocol::KafkaPrimitives::readUnsignedVarInt(it, end);
        }
        catch (const std::runtime_error &error)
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
}
