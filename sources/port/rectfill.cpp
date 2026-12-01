/* rectfill.cpp -- FillRectWithColor (win 0x004b6a10), InvertRect (0x004b6bc0), EraseRect (0x004b6ec0) on the current
   port. Notes: Research/notes/rectfill.md, Research/notes/qddraw.md */

#include "scaleddraw.h"

CGrafPtr CurrentGrafPort;             /* 0x00870064 */

/* A rect filled with a colour on the current port (16-bit; nothing on other depths, as the exe). */
// FUNCTION: EVNOVA 0x004b6a10
void FillRectWithColor(Rect *r, RGBColor *color)
{
    if (r != NULL && CurrentGrafPort->pix.pixelSize == 16)
        Scaled::FillRect(*r, *color);
}

/* the colours of a rect inverted (16-bit; every port the game makes is) */
// FUNCTION: EVNOVA 0x004b6bc0
void InvertRect(Rect *r)
{
    if (CurrentGrafPort != NULL && r != NULL && CurrentGrafPort->pix.pixelSize == 16)
        Scaled::InvertRect(*r);
}

/* the Toolbox erase is a fill in the port's background colour */
// FUNCTION: EVNOVA 0x004b6ec0
void EraseRect(Rect *r)
{
    if (CurrentGrafPort == NULL)
        return;
    FillRectWithColor(r, &CurrentGrafPort->backColor);
}
