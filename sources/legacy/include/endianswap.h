/* endianswap.h -- the big-endian field readers the win port uses on Mac-authored resources.
   Notes: Research/notes/endianswap.md */
#ifndef ENDIANSWAP_H
#define ENDIANSWAP_H

#include "unaligned.h"

/* BurgerLib's SwapEndian */
static __inline short SwapEndianShort(const unsigned short *p)
{
    unsigned short t;

    t = Load16(p);
    t = __builtin_bswap16(t);
    return t;
}

static __inline int32_t SwapEndianLong(const uint32_t *p)
{
    uint32_t t;

    t = Load32(p);
    t = __builtin_bswap32(t);
    return t;
}

/* a big-endian short at p, read byte by byte */
static __inline short BigEndianShort(const unsigned char *p)
{
    return (short)(p[0] << 8 | p[1]);
}

/* a big-endian long at p, read byte by byte */
static __inline uint32_t BigEndianLong(const unsigned char *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

#endif
