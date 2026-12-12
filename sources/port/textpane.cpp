/* textpane.cpp -- a text pane's measure and scroll (win TU region 0x004bcd30-0x004bcf80; its draw, 0x004bcf30, is
   Painter::PaneDraw) */

#include "textpane.h"
#include "textlayout.h"

// FUNCTION: EVNOVA 0x004bce10
void TextPane::Measure(const TextLayout::Font &font, const PixMap &pix)
{
    height = TextLayout::WrappedHeight(font, pix, text.data(), (int)text.size(), view.right - view.left);
}

/*
 * Scrolls the text within its view, clamped so the last line cannot rise
 * above the bottom of the view nor the first fall below its top. Nothing is drawn.
 */
// FUNCTION: EVNOVA 0x004bce90
void TextPane::PinScroll(int dv)
{
    int top;
    int bottom;
    int viewBottom;
    int viewTop;

    top = dest.top;
    bottom = top + height;
    viewBottom = view.bottom;
    if (dv + bottom < viewBottom) {
        dv = viewBottom - bottom;
        if (dv > 0)
            dv = 0;
    } else {
        viewTop = view.top;
        if (top + dv > viewTop)
            dv = viewTop - top;
    }
    OffsetRect(&dest, 0, dv);
}
