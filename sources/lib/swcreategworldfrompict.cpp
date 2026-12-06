/* swcreategworldfrompict.cpp -- SWCreateGWorldFromPict (win 0x00478fa0, donor SpriteWorldUtils.c line 392). Notes: Research/notes/swcreategworldfrompict.md */
#include "spriteworld.h"
#include "burger.h"

#define kWhite555   0x7fff

/* a picture's 16-bit pixels at its size, on white where it has none */
// FUNCTION: EVNOVA 0x00478fa0
// MAC: _SWCreateGWorldFromPict i386 0x000a7dc7 ppc 0x000b2bf4
void SWCreateGWorldFromPict(SpriteWorldPtr destSpriteWorld,
                            PixMapPtr *pictGWorld, void *pictH)
{
    PixMapPtr tempGWorld;
    Rect pictRect;

    *pictGWorld = 0;

    if (destSpriteWorld->pixelDepth != 16)
        Fatal("sprite pixels are 16-bit, not %d", destSpriteWorld->pixelDepth);

    QDGetPictureBounds((PicHandle)pictH, &pictRect);
    OffsetRect(&pictRect, -pictRect.left, -pictRect.top);

    tempGWorld = NewPixels16(pictRect);

    *pictGWorld = tempGWorld;

    FillPixels16(tempGWorld, kWhite555);
    Picture16((PicHandle)pictH, pictRect, (uint16_t *)tempGWorld->baseAddr, tempGWorld->rowBytes, false);
}
