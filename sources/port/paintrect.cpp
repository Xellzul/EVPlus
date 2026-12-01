/* paintrect.cpp -- InvertRect, EraseRect; exe 0x004b6bc0, 0x004b6ec0. Notes: Research/notes/qddraw.md */

#include "scaleddraw.h"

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
