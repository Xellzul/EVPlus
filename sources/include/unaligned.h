/* unaligned.h -- 16- and 32-bit loads and stores at any address. Mac resource data is only 2-byte
   aligned and 16-bit pixel rows start at any even address; a fixed-size memcpy compiles to a plain
   load or store. Host byte order: swap separately. */
#ifndef UNALIGNED_H
#define UNALIGNED_H

#include <stdint.h>
#include <string.h>

static inline uint16_t Load16(const void *p)
{
    uint16_t v;

    memcpy(&v, p, sizeof v);
    return v;
}

static inline uint32_t Load32(const void *p)
{
    uint32_t v;

    memcpy(&v, p, sizeof v);
    return v;
}

static inline void Store16(void *p, uint16_t v)
{
    memcpy(p, &v, sizeof v);
}

static inline void Store32(void *p, uint32_t v)
{
    memcpy(p, &v, sizeof v);
}

#endif
