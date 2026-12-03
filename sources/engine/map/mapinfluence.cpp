/* mapinfluence.cpp -- the map's government borders, anchored to the map item, and the drag's partial redraw */

#include "game.h"
#include "gameutil.h"
#include "player.h"
#include "render.h"
#include "stellar.h"
#include "gamedialog.h"
#include "painter.h"
#include "mapinfluence.h"
#include "mapdialog.h"

/* the whole grid emptied, as the map opens */
void ClearMapInfluence(void)
{
    short sys;
    short i;
    short y;

    y = 0;
    do {
        for (sys = 0; sys < kMapBordersWidth; sys++) {
            for (i = 0; i < 4; i++) {
                influenceOwner[sys][y][i] = 0;
                influenceValue[sys][y][i] = 0;
            }
        }
    } while (++y < kMapBordersHeight);
}

/* the idle refine: armed by one idle, rebuilt at step 1 from every system's active member on the next */
void RefineMapInfluence(void)
{
    Handle item;
    short i;
    short j;
    short k;
    short sys;
    Rect box;
    short itemType;

    if (nextInfluenceSyst < 0) {
        nextInfluenceSyst = 0;
    } else if (nextInfluenceSyst <= kMaxSystems) {
        influenceStepSize = 1;
        for (i = 0; i < kMapBordersWidth; i++) {
            for (j = 0; j < kMapBordersHeight; j++) {
                for (k = 0; k < 4; k++) {
                    influenceOwner[i][j][k] = 0;
                    influenceValue[i][j][k] = 0;
                }
            }
        }
        GetDialogItem(mapDialog, kMapPictItem,&itemType, &item, &box);
        while (nextInfluenceSyst < kMaxSystems) {
            nextInfluenceSyst += 1;
            sys = FindActiveCoLocatedSystem(nextInfluenceSyst - 1);
            if (sys != -1)
                AddSystemInfluenceToMap(sys, &box);
        }
        if (nextInfluenceSyst == kMaxSystems) {
            nextInfluenceSyst = kMaxSystems + 1;
            InvalDialogItem(mapDialog, kMapPictItem);
        }
    }
}

// FUNCTION: EVNOVA 0x004a7470
// MAC: _ScrollMapDisplay i386 0x0001128d ppc 0x00014b8c
void ScrollMapDisplay(short dh, short dv)
{
    if (dh == 0 && dv == 0)
        return;
    partialMapDialogUpdate = 1;
    MapDialogUpdate();
    partialMapDialogUpdate = 0;
}

#define kInfluenceCoarseStep 8
#define kInfluenceGridMax 255

static int bordersVisibleWidth = kMapBordersWidth;
static int bordersVisibleHeight = kMapBordersHeight;

/* RecalcMapInfluence with the border grid limited to the map item's size in grid cells. */
// BUG: the limit only ever shrinks, so one rebuild with a smaller rect would keep every
// later rebuild cut to it; every caller passes the map item's rect today, so it stays the dialog size
static void RecalcVisibleMapInfluence(int32_t left, int32_t top, int32_t right, int32_t bottom, Rect *r)
{
    short width;
    short height;

    width = (r->right - r->left) / 2;
    if (width < bordersVisibleWidth)
        bordersVisibleWidth = width;
    height = (r->bottom - r->top) / 2;
    if (height < bordersVisibleHeight)
        bordersVisibleHeight = height;
    RecalcMapInfluence(left, top, right, bottom, r);
}

// FUNCTION: EVNOVA 0x004a9bf0
// MAC: _MapPosToInfluenceCoords i386 0x000114f7 ppc 0x00014e78
void MapPosToInfluenceCoords(short x, short y, Rect *r, short *outX, short *outY)
{
    short sx;
    short sy;

    sx = ((x - mapScroll.h) / mapZoom);
    sy = ((y - mapScroll.v) / mapZoom);
    *outX = sx / 2;
    *outY = sy / 2;
    *outX += (r->right - r->left) / 2 / 2;
    *outY += (r->bottom - r->top) / 2 / 2;
}

// FUNCTION: EVNOVA 0x004a9d10
// MAC: _RecalcAllMapInfluence i386 0x00011c37 ppc 0x00015694
void RecalcAllMapInfluence(Rect *r)
{
    influenceStepSize = kInfluenceCoarseStep;
    nextInfluenceSyst = -1;
    influenceCoordsCached = 0;
    RecalcVisibleMapInfluence(0, 0, kInfluenceGridMax, kInfluenceGridMax, r);
}

// FUNCTION: EVNOVA 0x004a9d50
// MAC: _RecalcMapInfluence i386 0x000119ee ppc 0x0001545c
void RecalcMapInfluence(int32_t left, int32_t top, int32_t right, int32_t bottom, Rect *r)
{
    short i;
    short dy;
    short x;
    short y;
    short group;
    short syst;
    Boolean seen[kMaxSystems];

    if (influenceStepSize < 1)
        influenceStepSize = 1;

    for (x = 0; x < kMapBordersWidth; x += influenceStepSize) {
        for (y = 0; y < kMapBordersHeight; y += influenceStepSize) {
            for (group = 0; group < kInfluenceLayers; group++) {
                influenceOwner[x][y][group] = 0;
                influenceValue[x][y][group] = 0;
            }
        }
    }

    for (i = 0; i < kMaxSystems; i++)
        seen[i] = 0;

    for (i = 0; i < kMaxSystems; i++) {
        group = systemData[i].colocGroup;
        if (group != -1) {
            if (seen[group] == 0) {
                seen[group] = 1;
                syst = FindActiveCoLocatedSystem(i);
                if (syst != -1)
                    AddSystemInfluenceToMap(syst, r);
            }
        } else
            AddSystemInfluenceToMap(i, r);
    }

    if (influenceStepSize > 1) {
        for (x = 0; x < kMapBordersWidth; x += influenceStepSize) {
            for (y = 0; y < kMapBordersHeight; y += influenceStepSize) {
                for (i = 0; i < influenceStepSize; i++) {
                    for (dy = 0; dy < influenceStepSize; dy++) {
                        if (x + i < bordersVisibleWidth
                            && y + dy < bordersVisibleHeight) {
                            for (group = 0; group < kInfluenceLayers; group++) {
                                influenceOwner[x + i][y + dy][group] =
                                    influenceOwner[x][y][group];
                                influenceValue[x + i][y + dy][group] =
                                    influenceValue[x][y][group];
                            }
                        }
                    }
                }
            }
        }
    }

    influenceCoordsCached = 1;
}

#define kInfluenceSlots 4
#define kInfluenceRadius 22.0
#define kTightInfluenceRadius 11.0
#define kInfluenceMargin 12         /* cells added to the rounded radius */
#define kTightInfluenceMargin 9
#define kInfluenceFalloff 0.2
#define kTightInfluenceFalloff 0.4

// FUNCTION: EVNOVA 0x004aa070
// MAC: _AddSystemInfluenceToMap i386 0x00011592 ppc 0x00014f4c
Boolean AddSystemInfluenceToMap(short sys, Rect *r)
{
    short mapX;
    short mapY;
    short k;
    short gx;
    short gy;
    short radius;
    short govt;
    short lowestSlot;
    short lowest;
    short distX;
    short distY;
    int32_t r2;
    int32_t d2;
    int32_t level;
    unsigned char strength;
    Boolean placed;

    if (systemData[sys].loaded != 0
        && systemData[sys].known != 0
        && systemData[sys].exploreLevel > 0
        && systemData[sys].govt != -1
        && (govtData[systemData[sys].govt].flags2 & kGovtNoInfluence) == 0
        && SystemIsInhabited(sys) != 0) {
        MapPosToInfluenceCoords(systemData[sys].pos.h, systemData[sys].pos.v, r,
                                &mapX, &mapY);
        systemData[sys].influenceX = mapX;
        systemData[sys].influenceY = mapY;
        if (influenceStepSize > 1) {
            mapX -= mapX % influenceStepSize;
            mapY -= mapY % influenceStepSize;
        }

        govt = systemData[sys].govt;
        if ((govtData[govt].flags2 & kGovtMinor) != 0)
            radius = RoundD(kTightInfluenceRadius / mapZoom) + kTightInfluenceMargin;
        else
            radius = RoundD(kInfluenceRadius / mapZoom) + kInfluenceMargin;
        if (influenceStepSize > 1)
            radius -= radius % influenceStepSize;
        r2 = radius * radius;

        if (mapX >= -radius && mapX <= radius + bordersVisibleWidth
            && mapY >= -radius && mapY <= radius + bordersVisibleHeight) {
            for (gx = mapX - radius; gx <= mapX + radius; gx += influenceStepSize) {
                for (gy = mapY - radius; gy <= mapY + radius;
                     gy += influenceStepSize) {
                    if (gx >= 0 && gx < bordersVisibleWidth
                        && gy >= 0 && gy < bordersVisibleHeight) {
                        distX = gx - mapX;
                        distY = gy - mapY;
                        if (distX < 0)
                            distX *= -1;
                        if (distY < 0)
                            distY *= -1;
                        d2 = distX * distX + distY * distY;
                        if (d2 > r2)
                            continue;

                        if ((govtData[govt].flags2 & kGovtMinor) != 0)
                            level = ((r2 - d2) * kTightInfluenceFalloff
                                              * mapZoom);
                        else
                            level = ((r2 - d2) * kInfluenceFalloff * mapZoom);
                        if (level < 1)
                            level = 1;
                        if (level > 255)
                            level = 255;
                        strength = level;

                        placed = 0;
                        for (k = 0; k < kInfluenceSlots; k++) {
                            if (influenceValue[gx][gy][k] != 0) {
                                if (GovtAllies(govt, influenceOwner[gx][gy][k]) != 0) {
                                    if (strength
                                        > influenceValue[gx][gy][k]) {
                                        influenceOwner[gx][gy][k] = govt;
                                        influenceValue[gx][gy][k] =
                                            strength;
                                    }
                                    placed = 1;
                                    break;
                                }
                            }
                        }
                        if (placed == 0) {
                            for (k = 0; k < kInfluenceSlots; k++) {
                                if (influenceValue[gx][gy][k] == 0) {
                                    influenceValue[gx][gy][k] = strength;
                                    influenceOwner[gx][gy][k] = govt;
                                    placed = 1;
                                    break;
                                }
                            }
                        }
                        if (placed == 0) {
                            lowest = 0;
                            lowestSlot = 3;
                            for (k = 0; k < kInfluenceSlots; k++) {
                                if (lowest == 0 || influenceValue[gx][gy][k] < lowest) {
                                    lowest = influenceValue[gx][gy][k];
                                    lowestSlot = k;
                                }
                            }
                            if (lowest != 0) {
                                influenceValue[gx][gy][lowestSlot] =
                                    strength;
                                influenceOwner[gx][gy][lowestSlot] = govt;
                            }
                        }
                    }
                }
            }
            return 1;
        }
    }
    return 0;
}

// FUNCTION: EVNOVA 0x004aa620
// MAC: _DrawMapInfluence i386 0x0000e360 ppc 0x00011b5c
void DrawMapInfluence(UI::Painter &p, Rect bounds)
{
    Rect cell;
    short x;
    short k;
    unsigned char best;
    unsigned char v;
    RGBColor color;
    short y;

    if (influenceStepSize < 1)
        influenceStepSize = 1;

    for (x = 0; x < kMapBordersWidth; x += influenceStepSize) {
        for (y = 0; y < kMapBordersHeight; y += influenceStepSize) {
            if (influenceValue[x][y][0] == 0)
                continue;

            cell.left = x * 2 + bounds.left;
            cell.right = cell.left + influenceStepSize * 2;
            cell.top = y * 2 + bounds.top;
            cell.bottom = cell.top + influenceStepSize * 2;

            if (cell.right < bounds.left)
                continue;
            if (cell.left > bounds.right)
                continue;
            if (cell.bottom < bounds.top)
                continue;
            if (cell.top > bounds.bottom)
                continue;

            if (cell.left < bounds.left)
                cell.left = bounds.left;
            if (cell.right > bounds.right)
                cell.right = bounds.right;
            if (cell.top < bounds.top)
                cell.top = bounds.top;
            if (cell.bottom > bounds.bottom)
                cell.bottom = bounds.bottom;

            best = 0;
            for (k = 0; k < kInfluenceLayers; k++) {
                v = influenceValue[x][y][k];
                if (v > 255)
                    v = 255;
                if (v > best) {
                    const RGBColor &govt = govtData[influenceOwner[x][y][k]].rgb;
                    color = { (unsigned char)(v * govt.red / 512), (unsigned char)(v * govt.green / 512),
                              (unsigned char)(v * govt.blue / 512) };
                    best = v;
                }
            }

            p.Fill(cell, color);
        }
    }
}
