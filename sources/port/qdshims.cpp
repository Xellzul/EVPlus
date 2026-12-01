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
