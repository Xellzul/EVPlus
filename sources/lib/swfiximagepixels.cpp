/* swfiximagepixels.cpp -- SWFixImagePixels (win 0x00479260, donor SpriteWorldUtils.c line 1099). Notes: Research/notes/swfiximagepixels.md */
#include "spriteworld.h"

#undef kClear
#undef kSolid
#define kClear  0xFFFF
#define kSolid  0x0000

/* where the mask is set the picture's pixel becomes 0 and the mask clear, elsewhere the mask solid */
void SWFixImagePixels(PixMapPtr pictureP, PixMapPtr maskP)
{
    int32_t width = pictureP->bounds.right - pictureP->bounds.left;
    int32_t height = pictureP->bounds.bottom - pictureP->bounds.top;
    int32_t rowBytes = GetPixRowBytes(pictureP);
    int32_t skip = rowBytes - width * (int32_t)sizeof(uint16_t);
    int32_t start = pictureP->bounds.top * rowBytes + pictureP->bounds.left * (int32_t)sizeof(uint16_t);
    uint16_t *dst = (uint16_t *)(GetPixBaseAddr(pictureP) + start);
    uint16_t *mask = (uint16_t *)(GetPixBaseAddr(maskP) + start);

    for (int32_t y = 0; y < height; y++) {
        for (int32_t x = 0; x < width; x++) {
            if (*mask) {
                *dst++ = 0;
                *mask++ = kClear;
            } else {
                dst++;
                *mask++ = kSolid;
            }
        }
        dst = (uint16_t *)((char *)dst + skip);
        mask = (uint16_t *)((char *)mask + skip);
    }
}
