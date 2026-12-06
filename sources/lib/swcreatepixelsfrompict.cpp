/* swcreatepixelsfrompict.cpp -- SWCreatePixelsFromPict (win 0x00478fa0, donor SpriteWorldUtils.c line 392). Notes: Research/notes/swcreatepixelsfrompict.md */
#include "spriteworld.h"
#include "burger.h"

#define kWhite555   0x7fff

/* a picture's 16-bit pixels at its size, on white where it has none */
// FUNCTION: EVNOVA 0x00478fa0
// MAC: _SWCreateGWorldFromPict i386 0x000a7dc7 ppc 0x000b2bf4
void SWCreatePixelsFromPict(SpriteWorldPtr destSpriteWorld,
                            PixMapPtr *pictPixP, void *pictH)
{
    PixMapPtr tempPix;
    Rect pictRect;

    *pictPixP = 0;

    if (destSpriteWorld->pixelDepth != 16)
        Fatal("sprite pixels are 16-bit, not %d", destSpriteWorld->pixelDepth);

    QDGetPictureBounds((PicHandle)pictH, &pictRect);
    OffsetRect(&pictRect, -pictRect.left, -pictRect.top);

    tempPix = NewPixels16(pictRect);

    *pictPixP = tempPix;

    FillPixels16(tempPix, kWhite555);
    Picture16((PicHandle)pictH, pictRect, (uint16_t *)tempPix->baseAddr, tempPix->rowBytes, false);
}
