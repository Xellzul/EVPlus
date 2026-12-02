/* shopgrid.cpp -- the outfitter's and shipyard's icon grid: loaded pictures and cell rects; dialog globals reset */

#include "dialogs.h"
#include "stellar.h"
#include "render.h"
#include "painter.h"

#define kPictCacheSlots 128

static PictCacheSlot iconCache[kPictCacheSlots];
short nagCount;

/* an empty slot, else the one used longest ago */
static PictCacheSlot &IconSlotToFill(void)
{
    int pick = -1;

    for (int i = 0; i < kPictCacheSlots; i++)
        if (iconCache[i].picID == -1)
            pick = i;
    if (pick >= 0)
        return iconCache[pick];
    pick = 0;
    for (int i = 1; i < kPictCacheSlots; i++)
        if (iconCache[i].stamp < iconCache[pick].stamp)
            pick = i;
    return iconCache[pick];
}

/* draws a shop grid picture at destRect, keeping the last pictures loaded; false when it was loaded now */
Boolean RetrieveMenuIcon(short picID, const UI::Surface &dest, Rect *destRect)
{
    for (PictCacheSlot &slot : iconCache) {
        if (slot.picID == picID) {
            UI::Painter(dest).Picture(slot.pic, *destRect);
            slot.stamp = ReadTick();
            return 1;
        }
    }
    PicHandle pic = GetPicture(picID);
    if (pic == NULL) {
        UI::Painter(dest).Fill(*destRect, UI::kBlack);
        return 1;
    }
    PictCacheSlot &slot = IconSlotToFill();
    if (slot.pic != NULL)
        QDReleaseResource(slot.pic);
    slot.picID = picID;
    slot.pic = pic;
    slot.stamp = ReadTick();
    UI::Painter(dest).Picture(pic, *destRect);
    return 0;
}

// FUNCTION: EVNOVA 0x00499150
// MAC: _SetupListRects i386 0x00051a2c ppc 0x0005a340
void SetupListRects(Point *where)
{
    int i;
    Rect *cell;
    Rect *icon;

    for (i = 0; i < kGridCells; i++) {
        cell = &listScreenRect[i];
        cell->left = i % kGridCols * kGridCellWidth + where->h;
        cell->top = i / kGridCols * kGridCellHeight + where->v;
        cell->right = cell->left + kGridCellWidth + 1;
        cell->bottom = cell->top + kGridCellHeight + 1;
        icon = &listPicScreenRect[i];
        icon->left = (cell->left + cell->right - kGridThumbSize) / 2;
        icon->bottom = (cell->top + cell->bottom + kGridThumbSize / 2) / 2;
        icon->right = icon->left + kGridThumbSize;
        icon->top = icon->bottom - kGridThumbSize;
    }
}

// FUNCTION: EVNOVA 0x0049ed00
// MAC: _SetupDialogs i386 0x0005715d ppc 0x0005f500
void SetupDialogs(void)
{
    alertDialog = NULL;
    tradeDialog = NULL;
    portDialog = NULL;
    outfitDialog = NULL;
    shipyardDialog = NULL;
    shipDescDialog = NULL;
    infoDialog = NULL;
    missionDialog = NULL;
    barDialog = NULL;
    raceDialog = NULL;
    newsDialog = NULL;
    commDialog = NULL;
    haggleDialog = NULL;
    plunderDialog = NULL;
    mapDialog = NULL;
    captureDialog = NULL;
    for (PictCacheSlot &slot : iconCache) {
        slot.picID = -1;
        slot.pic = NULL;
        slot.stamp = 0;
    }
    nagCount = 0;
}

// FUNCTION: EVNOVA 0x0049eec0
// MAC: _DisposeDialogs i386 0x000572b0 ppc 0x0005f668
void DisposeDialogs(void)
{
    for (PictCacheSlot &slot : iconCache) {
        if (slot.pic != NULL)
            QDReleaseResource(slot.pic);
        slot.picID = -1;
        slot.pic = NULL;
    }
}
