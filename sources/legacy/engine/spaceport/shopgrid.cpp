/* shopgrid.cpp -- the outfitter's and shipyard's icon grid: loaded pictures and cell rects; dialog globals reset */

#include "dialogs.h"
#include "stellar.h"
#include "render.h"
#include "painter.h"

/* the icon grids' arrow and page keys */
constexpr Key kGridLeftKey = Key::Left;
constexpr Key kGridRightKey = Key::Right;
constexpr Key kGridUpKey = Key::Up;
constexpr Key kGridDownKey = Key::Down;
constexpr Key kGridPageUpKey = Key::PageUp;
constexpr Key kGridPageDownKey = Key::PageDown;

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
void SetupListRects(const Rect &grid)
{
    int i;
    Rect *cell;
    Rect *icon;

    for (i = 0; i < kGridCells; i++) {
        cell = &listScreenRect[i];
        cell->left = i % kGridCols * kGridCellWidth + grid.left;
        cell->top = i / kGridCols * kGridCellHeight + grid.top;
        cell->right = cell->left + kGridCellWidth + 1;
        cell->bottom = cell->top + kGridCellHeight + 1;
        icon = &listPicScreenRect[i];
        icon->left = (cell->left + cell->right - kGridThumbSize) / 2;
        icon->bottom = (cell->top + cell->bottom + kGridThumbSize / 2) / 2;
        icon->right = icon->left + kGridThumbSize;
        icon->top = icon->bottom - kGridThumbSize;
    }
}

short ShopGrid::Count() const
{
    short count = 0;

    for (short i = 0; i < size; i++)
        if (list[i] != -1)
            count++;
    return count;
}

short ShopGrid::Move(Key k)
{
    if (cell != -1) {
        short count = Count();

        if (k == kGridRightKey) {
            if (cell < kGridCells - 1) {
                if (list[scroll + cell + 1] != -1)
                    cell++;
            } else if (scroll < count - kGridCells) {
                scroll += kGridCols;
                cell -= kGridCols - 1;
            }
        } else if (k == kGridLeftKey) {
            if (cell > 0) {
                cell--;
            } else if (scroll > 0) {
                scroll -= kGridCols;
                cell += kGridCols - 1;
            }
        } else if (k == kGridUpKey || k == kGridPageUpKey) {
            if (cell >= kGridCols)
                cell -= kGridCols;
            else if (scroll > 0)
                scroll -= kGridCols;
        } else if (k == kGridDownKey || k == kGridPageDownKey) {
            if (cell < kGridCells - kGridCols) {
                if (list[scroll + cell + kGridCols] != -1)
                    cell += kGridCols;
            } else if (scroll < count - kGridCells) {
                scroll += kGridCols;
            }
        }
    } else if (k == kGridRightKey || k == kGridDownKey || k == kGridPageDownKey) {
        cell = 0;
    } else {
        cell = kGridCells - 1;
    }
    short item = list[scroll + cell];
    while (item == -1 && cell > 0) {
        cell--;
        item = list[scroll + cell];
    }
    return item;
}

short ShopGrid::Pick(short at)
{
    short item = list[scroll + at];

    cell = item == -1 ? -1 : at;
    return item;
}

short ShopGrid::ScrollRow(short rows)
{
    short moved = cell - rows * kGridCols;

    scroll += rows * kGridCols;
    if (cell >= 0 && moved >= 0 && moved < kGridCells) {
        cell = moved;
        return list[scroll + cell];
    }
    cell = -1;
    return -1;
}

/* a wheel notch presses upItem or downItem while that button is lit */
bool ShopGrid::WheelHit(int wheel, short upItem, short downItem, short *itemHit) const
{
    if (wheel > 0 && CanScrollUp()) {
        *itemHit = upItem;
        return true;
    }
    if (wheel < 0 && CanScrollDown()) {
        *itemHit = downItem;
        return true;
    }
    return false;
}

void DescScroll::Reset()
{
    scroll = 0;
    owner = -1;
    max = 0;
}

void DescScroll::Draw(UI::Painter &p, const Rect &box, const void *text, uint32_t length, const UI::TextSpec &spec,
                      const TextSpan *spans, int spanCount, short newOwner)
{
    if (newOwner != owner) {
        scroll = 0;
        owner = newOwner;
    }
    lineHeight = p.LineHeight(spec.style);
    max = p.SpansHeight(box, text, length, spec.style) - (box.bottom - box.top);
    if (max < 0)
        max = 0;
    else if (lineHeight > 0)
        max = (max + lineHeight - 1) / lineHeight * lineHeight;
    if (scroll > max)
        scroll = max;
    p.Fill(box, UI::kBlack);
    p.TextSpans(box, text, length, spec, scroll, spans, spanCount);
}

void DescScroll::Wheel(int *wheel, Point where, DialogPtr dialog, short item)
{
    Rect box;
    int old;

    if (*wheel == 0 || max <= 0)
        return;
    box = ItemBox(dialog, item);
    if (!PtInRectPoint(where, &box))
        return;
    old = scroll;
    scroll -= *wheel * lineHeight;
    if (scroll < 0)
        scroll = 0;
    if (scroll > max)
        scroll = max;
    if (scroll != old)
        RedrawDialog(dialog);
    *wheel = 0;
}

bool IsGridKey(Key k)
{
    return k == kGridLeftKey || k == kGridRightKey || k == kGridUpKey || k == kGridDownKey || k == kGridPageUpKey ||
           k == kGridPageDownKey;
}

short GridCellAt(Point where, const Rect &grid)
{
    Rect box = grid;

    if (!PtInRectPoint(where, &box))
        return -1;
    short col = (where.h - box.left) / kGridCellWidth;
    short row = (where.v - box.top) / kGridCellHeight;
    if (col < 0 || col > kGridCols - 1 || row < 0 || row > kGridCells / kGridCols - 1)
        return -1;
    return row * kGridCols + col;
}

ShopGrid OutfitGrid(void)
{
    return { dockedPortItems, kMaxOutfits, outfitScroll, selOutfitListItem };
}

ShopGrid ShipyardGrid(void)
{
    return { dockedPortShipTypes, kMaxShipTypes, shipyardScroll, selShipListItem };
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
