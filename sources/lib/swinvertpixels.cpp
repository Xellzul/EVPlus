/* swinvertpixels.cpp -- SWInvertPixels (win 0x004791b0, donor SpriteWorldUtils.c line 506) and SWInvertPixelsRect (win 0x004791d0, donor line 518). Notes: Research/notes/swinvertpixels.md */
#include "spriteworld.h"

// FUNCTION: EVNOVA 0x004791b0
// MAC: _SWInvertGWorld i386 0x000a703a ppc 0x000b1c60
void SWInvertPixels(PixMapPtr gWorldP)
{
    SWInvertPixelsRect(gWorldP, &gWorldP->bounds);
}

/* the 16-bit pixels of a rect (cut to the width x height) inverted, bit 15 cleared */
// FUNCTION: EVNOVA 0x004791d0
// MAC: _SWInvertRect i386 0x000a6fa2 ppc 0x000b1bc4
void SWInvertPixelsRect(PixMapPtr gWorldP, Rect *rectP)
{
    int left = rectP->left > 0 ? rectP->left : 0;
    int top = rectP->top > 0 ? rectP->top : 0;
    int right = rectP->right < gWorldP->width ? rectP->right : gWorldP->width;
    int bottom = rectP->bottom < gWorldP->height ? rectP->bottom : gWorldP->height;

    for (int y = top; y < bottom; y++) {
        unsigned short *row = Pixel::Row(*gWorldP, y);
        for (int x = left; x < right; x++)
            row[x] = (unsigned short)(~row[x] & 0x7fff);
    }
}
