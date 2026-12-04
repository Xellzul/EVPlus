/* qdshims.cpp -- small QuickDraw and Event Manager calls: page flip, mouse and buttons */

#include "render.h"
#include "uiscale.h"
#include "screen.h"

/* ScreenEndScene (mac @ScreenEndScene@0): the screen has changed. It is shown at the next frame end or wait
   (Screen::EndFrame, Screen::Idle), not here. */
// FUNCTION: EVNOVA 0x004b6850
void ScreenEndScene(void)
{
    Screen::Changed();
}

// FUNCTION: EVNOVA 0x004b68a0
void GetGlobalMouse(Point *pt)
{
    int32_t h;
    int32_t v;

    MouseReadPosition(&h, &v);
    UI::Mapping screen(gGamePort.pix);
    pt->h = (short)screen.LogicalX(h);
    pt->v = (short)screen.LogicalY(v);
}

void PortDeviceMouse(short left, short top, int32_t *h, int32_t *v)
{
    UI::Mapping screen(gGamePort.pix);

    MouseReadPosition(h, v);
    *h -= screen.X(left);
    *v -= screen.Y(top);
}

/* measured from the port's corner in device pixels and read back through the port's own scale, so the point
   is the one drawn under the mouse */
Point PortMouse(const PixMap &pix, short left, short top)
{
    int32_t h;
    int32_t v;
    Point pt;

    PortDeviceMouse(left, top, &h, &v);
    UI::Mapping local(pix);
    pt.h = (short)local.LogicalX(h);
    pt.v = (short)local.LogicalY(v);
    return pt;
}

// FUNCTION: EVNOVA 0x004b68d0
void FlushEvents(unsigned short whichMask, unsigned short stopMask)
{
    KeyboardFlush();
}

// FUNCTION: EVNOVA 0x004b68e0
Boolean Button(void)
{
    KeyboardKbhit();
    return MouseReadButtons();
}

// FUNCTION: EVNOVA 0x004b68f0
Boolean StillDown(void)
{
    KeyboardKbhit();
    return MouseReadButtons();
}
