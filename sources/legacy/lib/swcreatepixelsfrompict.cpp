/* swcreatepixelsfrompict.cpp -- SWCreatePixelsFromPict (win 0x00478fa0, donor SpriteWorldUtils.c line 392). Notes: Research/notes/swcreatepixelsfrompict.md */
#include "spriteworld.h"
#include "burger.h"

#define kWhite555   0x7fff

/* a picture's 16-bit pixels at its size, on white where it has none */
void SWCreatePixelsFromPict(PixMapPtr *pictPixP, void *pictH)
{
    PixMapPtr tempPix;
    Rect pictRect;

    *pictPixP = 0;

    QDGetPictureBounds((PicHandle)pictH, &pictRect);
    OffsetRect(&pictRect, -pictRect.left, -pictRect.top);

    tempPix = NewPixels16(pictRect);

    *pictPixP = tempPix;

    FillPixels16(tempPix, kWhite555);
    Picture16((PicHandle)pictH, pictRect, (uint16_t *)tempPix->baseAddr, tempPix->rowBytes, false);
}
