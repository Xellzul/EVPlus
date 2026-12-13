/* bigendian.hpp -- big-endian helper functions */
#pragma once

#include <cstdint>

namespace BigEndian {

constexpr unsigned kBitsPerByte = 8;

inline uint16_t U16(const uint8_t *p)
{
    return (uint16_t)(uint32_t(p[0]) << kBitsPerByte | p[1]);
}

inline int16_t S16(const uint8_t *p)
{
    return (int16_t)U16(p);
}

inline uint32_t U32(const uint8_t *p)
{
    return uint32_t(p[0]) << (3 * kBitsPerByte) | uint32_t(p[1]) << (2 * kBitsPerByte) |
           uint32_t(p[2]) << kBitsPerByte | p[3];
}

inline int32_t S32(const uint8_t *p)
{
    return (int32_t)U32(p);
}

}
