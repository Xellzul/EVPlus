/* swcreatepixelmaskfrompixels.cpp -- SWCreatePixelMaskFromPixels (win 0x00479250, donor SpriteWorldUtils.c line 930). Notes: Research/notes/swcreatepixelmaskfrompixels.md */
/* The win exe has a four-byte stub here (`or eax,-1 / ret'), so a PICT sprite whose
   mask ID is its own picture failed to load. This is the mac's 16-bit path
   (_SWCreateMaskAndFixImage, reached because the default transparent colour is white):
   pixels of the transparent colour become clear in the mask and black in the image. */
#include "spriteworld.h"

#undef kClear
#undef kSolid
#define kClear  0xFFFF
#define kSolid  0x0000

RGBColor gSWTransparentColor = {0xff, 0xff, 0xff};  /* white */

/* pixels of the transparent colour become 0 in the picture and clear in the mask, the rest solid; -1 when the
   two maps differ in row bytes */
short SWCreatePixelMaskFromPixels(PixMapPtr pictureP, PixMapPtr maskP)
{
    if (GetPixRowBytes(pictureP) != GetPixRowBytes(maskP))
        return -1;

    int32_t width = pictureP->bounds.right - pictureP->bounds.left;
    int32_t height = pictureP->bounds.bottom - pictureP->bounds.top;
    int32_t rowBytes = GetPixRowBytes(pictureP);
    int32_t skip = rowBytes - width * (int32_t)sizeof(uint16_t);
    int32_t start = pictureP->bounds.top * rowBytes + pictureP->bounds.left * (int32_t)sizeof(uint16_t);
    uint16_t transparent = Pixel::FromColor(gSWTransparentColor) & kAlphaMask16;
    uint16_t *dst = (uint16_t *)(GetPixBaseAddr(pictureP) + start);
    uint16_t *mask = (uint16_t *)(GetPixBaseAddr(maskP) + start);

    for (int32_t y = 0; y < height; y++) {
        for (int32_t x = 0; x < width; x++) {
            if ((*dst & kAlphaMask16) == transparent) {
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
    return noErr;
}
