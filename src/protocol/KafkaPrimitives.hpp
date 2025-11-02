#pragma once

#include <arpa/inet.h>
#include <bit>
#include <cstdint>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>
#include <array>
#include <iostream>

namespace protocol::KafkaPrimitives
{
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
    std::uint32_t readUnsignedVarInt(Iter &it, Iter end)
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
            length = readUnsignedVarInt(it, end) + 1;
        }
        catch (const std::runtime_error &error)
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
}
