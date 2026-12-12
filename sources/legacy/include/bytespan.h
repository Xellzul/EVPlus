/* bytespan.h -- the bounds test parsers of resource and file bytes use before each read */
#pragma once

#include <stddef.h>

/* n bytes at offset lie inside a block of size bytes */
static inline bool BytesFit(size_t size, size_t offset, size_t n)
{
    return offset <= size && n <= size - offset;
}
