/* blitpixieinterface.cpp -- SpriteWorld's BlitPixieInterface.c, tu-map object O12: the sprite draw and collision procs. Notes: Research/notes/blitpixieinterface.md */
#include "spriteworld.h"

/* The draw procs only say how a sprite is drawn (Canvas::Sprite draws it on the GPU): plain, or blended as
   SpriteBlend::Of says. */
void BlitPixieRLEDrawProc(SWFrameRec *srcFrameP, SWFrameRec *dstFrameP, Rect *srcRect, Rect *dstRect)
{
}

void BlitPixieRLETranslucentDrawProc(SWFrameRec *srcFrameP, SWFrameRec *dstFrameP, Rect *srcRect, Rect *dstRect)
{
}

// FUNCTION: EVNOVA 0x00471800
// MAC: _BlitPixieRLECollisionProc i386 0x000bba11 ppc 0x000c7744
Boolean BlitPixieRLECollisionProc(SpritePtr srcSpriteP, SpritePtr dstSpriteP,
                               Rect *srcRect, Rect *dstRect)
{
    Boolean collision;
    SWFrameRec *srcFrameP = srcSpriteP->curFrameP;
    SWFrameRec *dstFrameP = dstSpriteP->curFrameP;

    if (!(srcFrameP->isFrameLocked && dstFrameP->isFrameLocked))
        SW_ASSERT_FAIL("BlitPixieInterface.c", 0x333, 821);
    if (!(srcFrameP->rleTokenStart != 0 && dstFrameP->rleTokenStart != 0))
        SW_ASSERT_FAIL("BlitPixieInterface.c", 0x334, 822);

    if (!(srcRect->right - srcRect->left == dstRect->right - dstRect->left))
        SW_ASSERT_FAIL("BlitPixieInterface.c", 0x336, 824);
    if (!(srcRect->bottom - srcRect->top == dstRect->bottom - dstRect->top))
        SW_ASSERT_FAIL("BlitPixieInterface.c", 0x337, 825);

    srcRect->left = SW_PIXELBYTES(srcFrameP, srcRect->left);
    srcRect->right = SW_PIXELBYTES(srcFrameP, srcRect->right);
    dstRect->left = SW_PIXELBYTES(dstFrameP, dstRect->left);
    dstRect->right = SW_PIXELBYTES(dstFrameP, dstRect->right);

    collision = BlitPixieRLECollision(
                    (unsigned char *)srcFrameP->rleTokenStart,
                    (unsigned char *)dstFrameP->rleTokenStart,
                    srcRect,
                    dstRect);

    return collision;
}

// FUNCTION: EVNOVA 0x00471920
// MAC: _BlitPixieRLEPointCollisionProc i386 0x000bbb59 ppc 0x000c7888
Boolean BlitPixieRLEPointCollisionProc(SpritePtr sprite, Point *pt, Rect *rect)
{
    Rect r;
    Point p;
    SWFrameRec *fr;

    fr = sprite->curFrameP;
    if (!fr->isFrameLocked)
        SW_ASSERT_FAIL("BlitPixieInterface.c", 0x356, 856);
    if (fr->rleTokenStart == 0)
        SW_ASSERT_FAIL("BlitPixieInterface.c", 0x357, 857);
    r.left = rect->left << fr->pixelShift;
    r.right = rect->right << fr->pixelShift;
    r.top = rect->top;
    r.bottom = rect->bottom;
    p.h = pt->h << fr->pixelShift;
    p.v = pt->v;
    return BlitPixieRLECollisionWithPoint((unsigned char *)fr->rleTokenStart, &p, &r);
}
