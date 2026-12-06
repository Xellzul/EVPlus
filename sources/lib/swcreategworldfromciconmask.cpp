/* swcreategworldfromciconmask.cpp -- SWCreateGWorldFromCIconMask (win 0x00479070, donor SpriteWorldUtils.c line 444). Notes: Research/notes/swcreategworldfromciconmask.md */
#include "spriteworld.h"
#include "burger.h"

#define kWhite555   0x7fff

// FUNCTION: EVNOVA 0x00479070
// MAC: _SWCreateGWorldFromCIconMask i386 0x000a7fbd ppc 0x000b2e0c
void SWCreateGWorldFromCIconMask(SpriteWorldPtr destSpriteWorld,
                                 PixMapPtr *maskGWorldP, Image_t *cIconH)
{
    Rect bounds;
    int32_t srcSkip;
    PixMapPtr maskPix;
    int32_t y;
    int32_t width;
    int32_t x;
    unsigned char *src;
    unsigned short *dst;
    int32_t dstSkip;

    if (destSpriteWorld->pixelDepth != 16)
        Fatal("sprite pixels are 16-bit, not %d", destSpriteWorld->pixelDepth);

    SetRect(&bounds, 0, 0, cIconH->Width, cIconH->Height);

    maskPix = NewPixels16(bounds);

    src = cIconH->ImagePtr;
    srcSkip = cIconH->RowBytes - cIconH->Width;

    dst = (unsigned short *)GetPixBaseAddr(maskPix);
    dstSkip = maskPix->rowBytes - (maskPix->bounds.right - maskPix->bounds.left) * 2;

    y = cIconH->Height;
    width = cIconH->Width;

    do {
        x = width;

        do {
            *dst = (*src == 0) ? 0 : kWhite555;
            dst++;
            src++;
        } while (--x != 0);

        src += srcSkip;
        dst = (unsigned short *)((char *)dst + dstSkip);
    } while (--y != 0);

    SWInvertGWorld(maskPix);

    *maskGWorldP = maskPix;
}
