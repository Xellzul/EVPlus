/* swcreategworldfrompict.cpp -- SWCreateGWorldFromPict (win 0x00478fa0, donor SpriteWorldUtils.c line 392). Notes: Research/notes/swcreategworldfrompict.md */
#include "spriteworld.h"


// FUNCTION: EVNOVA 0x00478fa0
// MAC: _SWCreateGWorldFromPict i386 0x000a7dc7 ppc 0x000b2bf4
void SWCreateGWorldFromPict(SpriteWorldPtr destSpriteWorld,
                            CGrafPtr *pictGWorld, void *pictH)
{
    CGrafPtr saveGWorld;
    CGrafPtr tempGWorld;
    Rect pictRect;
    short depth;

    *pictGWorld = 0;

    GetPort(&saveGWorld);

    depth = destSpriteWorld->pixelDepth;

    QDGetPictureBounds((PicHandle)pictH, &pictRect);
    OffsetRect(&pictRect, -pictRect.left, -pictRect.top);

    NewGWorld(&tempGWorld, depth, &pictRect);

    *pictGWorld = tempGWorld;

    SetPort(tempGWorld);

    EraseRect(&pictRect);
    DrawPicHandle((PicHandle)pictH, &pictRect);

    SetPort(saveGWorld);
}
