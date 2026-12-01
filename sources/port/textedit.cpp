/* textedit.cpp -- the port's TextEdit records (win TU region 0x004bcd30-0x004bcf80; its TEUpdate, 0x004bcf30, is
   Painter::EditDraw) */

#include "macport.h"
#include "burger.h"
#include "textlayout.h"

// FUNCTION: EVNOVA 0x004bcd90
TEHandle TENew(const Rect *destRect, const Rect *viewRect)
{
    TEHandle te;
    Rect *r;

    te = (TEHandle)AllocAHandle2(sizeof(TERec), 0);
    LockAHandle((Handle)te);
    memset(*te, 0, sizeof(TERec));

    r = &(*te)->destRect;
    r->top = destRect->top;
    r->left = destRect->left;
    r->bottom = destRect->bottom;
    r->right = destRect->right;

    r = &(*te)->viewRect;
    r->top = viewRect->top;
    r->left = viewRect->left;
    r->bottom = viewRect->bottom;
    r->right = viewRect->right;
    return te;
}

// FUNCTION: EVNOVA 0x004bce10
void TECalText(TEHandle hTE, const TextLayout::Font &font, const PixMap &pix)
{
    (*hTE)->height = TextLayout::WrappedHeight(font, pix, (*hTE)->text, (*hTE)->textLength,
                                               (*hTE)->viewRect.right - (*hTE)->viewRect.left);
}

// FUNCTION: EVNOVA 0x004bce40
void TESetText(const void *text, int32_t length, TEHandle hTE, const TextLayout::Font &font, const PixMap &pix)
{
    if ((*hTE)->text != NULL)
        DeallocAPointer((*hTE)->text);
    (*hTE)->text = (char *)AllocAPointer(length);
    (*hTE)->textLength = length;
    if (length != 0)
        memcpy((*hTE)->text, text, length);
    TECalText(hTE, font, pix);
}

/*
 * Scrolls the text within its view, clamped so the last line cannot rise
 * above the bottom of the view nor the first fall below its top. Nothing is drawn.
 */
// FUNCTION: EVNOVA 0x004bce90
void TEPinScroll(int dh, int dv, TEHandle hTE)
{
    int top;
    int bottom;
    int viewBottom;
    int viewTop;

    top = (*hTE)->destRect.top;
    bottom = top + (*hTE)->height;
    viewBottom = (*hTE)->viewRect.bottom;
    if (dv + bottom < viewBottom) {
        dv = viewBottom - bottom;
        if (dv > 0)
            dv = 0;
    } else {
        viewTop = (*hTE)->viewRect.top;
        if (top + dv > viewTop)
            dv = viewTop - top;
    }
    OffsetRect(&(*hTE)->destRect, dh, dv);
}

// FUNCTION: EVNOVA 0x004bcf80
void TEDispose(TEHandle hTE)
{
    if ((*hTE)->text != NULL)
        DeallocAPointer((*hTE)->text);
    DeallocAHandle(hTE);
}
