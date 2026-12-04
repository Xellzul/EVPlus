/* statusradar.cpp -- DrawStatusRadar (win link order 0x0045d600), the fifth member of the status-painter run and the one function of it that is NOT in statusparts.cpp. Notes: Research/notes/statusradar.md */

#include "gameutil.h"
#include "player.h"
#include "render.h"
#include "ships.h"
#include "stellar.h"
#include "space.h"
#include "game.h"
#include "painter.h"
#include "scaleddraw.h"
#include "uiscale.h"
#include <cmath>

/* the radar is statusOffRect[0] */
#define kRadarRect          0
#define kRadarScale         0.03125     /* 1/32: system units to radar pixels */
#define kRadarStaticFrames  10
#define kRadarArrowDist     7000000.0   /* draw the departure arrow past this squared distance */
#define kRadarCullMargin    256         /* device pixels: blips further outside the radar are skipped */

namespace {

/* one draw of the radar: the box on the load page, its centre, the player's scanners. Blips are placed and drawn
   in the page's device pixels from the centre's device pixel, hard edged, cut to the box. */
class Radar {
public:
    Radar(UI::Painter &load, Boolean iff, Boolean density);

    void Static();
    void Background();
    void Spobs();
    void Ships();
    void Player();
    void DepartureArrow();
    void Show();
    const Rect &Box() const { return box; }

private:
    bool Place(double dx, double dy, int &x, int &y) const;
    int DeviceX(float h) const;
    int DeviceY(float v) const;
    RGBColor SpobInk(SpobRecord *spob) const;
    RGBColor ShipInk(short ship) const;
    static short SpobRadius(SpobRecord *spob);
    static bool ShipVisible(short ship);
    void Block(int x, int y, const RGBColor &ink);
    void Ring(int x, int y, short radius, const RGBColor &ink);
    void Dot(int x, int y, const RGBColor &ink);

    UI::Painter &load;
    Rect src;           /* in the status bar's picture */
    Rect box;           /* on the load page */
    int32_t cx;
    int32_t cy;
    Rect device;        /* the box in the page's device pixels */
    int dcx;            /* the centre's device pixel */
    int dcy;
    double sx;          /* device pixels per logical one */
    double sy;
    int pen;            /* one logical pixel in device pixels, both ways */
    Boolean iff;
    Boolean density;
};

Radar::Radar(UI::Painter &load, Boolean iff, Boolean density) : load(load), iff(iff), density(density)
{
    src = statusOffRect[kRadarRect];
    box = src;
    OffsetRect(&box, GetCWindowPortRect(gWind)->right - kStatusBarWidth, 0);
    cx = (box.left + box.right) * 0.5;
    cy = (box.top + box.bottom) * 0.5;
    UI::Mapping map(loadPort.world->pix);
    device = map.DeviceRect(box);
    dcx = map.X(cx);
    dcy = map.Y(cy);
    sx = map.ScaleX();
    sy = map.ScaleY();
    pen = Scaled::DevicePen(1, UI::Scale());
}

/* a jamming frame; one Rand call each draw */
void Radar::Static()
{
    int32_t frame = Rand(kRadarStaticFrames);

    if (staticPat[frame] != NULL)
        load.Pattern(box, (PixPatHandle)staticPat[frame]);
}

/* black under IFF, else the status bar's picture */
void Radar::Background()
{
    if (iff != 0)
        load.Fill(box, UI::kBlack);
    else
        load.Copy(UI::Surface(statusOffPort), src, box);
}

/* the device pixel of an offset from the player: the offset truncated to whole system units as the original, /32,
   scaled, rounded down; false when it lies far outside the box */
bool Radar::Place(double dx, double dy, int &x, int &y) const
{
    double h = dcx + floor((int32_t)dx * kRadarScale * sx);
    double v = dcy + floor((int32_t)dy * kRadarScale * sy);

    if (h < device.left - kRadarCullMargin || h > device.right + kRadarCullMargin ||
        v < device.top - kRadarCullMargin || v > device.bottom + kRadarCullMargin)
        return false;
    x = (int)h;
    y = (int)v;
    return true;
}

/* a logical point of the arrow (floats from the centre) in device pixels, rounded down */
int Radar::DeviceX(float h) const
{
    return dcx + (int)floor((h - cx) * sx);
}

int Radar::DeviceY(float v) const
{
    return dcy + (int)floor((v - cy) * sy);
}

RGBColor Radar::SpobInk(SpobRecord *spob) const
{
    RGBColor color;

    if (iff == 0)
        return *radarStatusColor[0];
    ColorCodeStellar(spob, &color);
    return color;
}

/* the targeted ship blinks: light grey / bright on every other radar tick */
RGBColor Radar::ShipInk(short ship) const
{
    RGBColor color;

    if (shipData[0].targetShip == ship && radarCount != 0)
        return iff != 0 ? rgbLightGrey : *radarStatusColor[1];
    if (iff == 0)
        return *radarStatusColor[0];
    ColorCodeShip(&shipData[ship], &color);
    return color;
}

/* 1, 2 or 3 by the width of the spob's sprite (32 without one) */
short Radar::SpobRadius(SpobRecord *spob)
{
    short size = 0x20;

    if (masterStellarSprite[spob->type] != NULL && masterStellarSprite[spob->type]->frameArray != NULL)
        size = GetSpriteXSize(masterStellarSprite[spob->type]);
    if (size >= 200)
        return 3;
    if (size >= 90)
        return 2;
    return 1;
}

/* cloaked ships show if their cloak leaves them on radar or the player sees cloaked ships */
bool Radar::ShipVisible(short ship)
{
    if (shipData[ship].IsCloaked() == 0)
        return true;
    return shipData[ship].CloakVisibleOnRadar() != 0 || shipData[0].seesCloaked[1] == 1;
}

/* two logical pixels square, up and left of the point */
void Radar::Block(int x, int y, const RGBColor &ink)
{
    Rect r = { (short)(y - pen), (short)(x - pen), (short)(y + pen), (short)(x + pen) };

    load.FillDevice(r, ink);
}

/* a one-pixel ring `radius' logical pixels round the point's top-left corner */
void Radar::Ring(int x, int y, short radius, const RGBColor &ink)
{
    int r = Scaled::DevicePen(radius, UI::Scale());
    Rect d = { (short)(y - r), (short)(x - r), (short)(y + r), (short)(x + r) };

    load.OvalDevice(d, ink, pen);
}

/* one logical pixel, right of and under the point */
void Radar::Dot(int x, int y, const RGBColor &ink)
{
    Rect r = { (short)y, (short)x, (short)(y + pen), (short)(x + pen) };

    load.FillDevice(r, ink);
}

/* the system's nav-default spobs: stations and gates as blocks, planets as rings sized by their sprite */
void Radar::Spobs()
{
    short stellar;
    int x;
    int y;

    for (int32_t i = 0; i < kNavSlots; i++) {
        stellar = systemData[shipData[0].curSystem].navDefault[i];
        if (stellar == -1)
            continue;
        SpobRecord *spob = &stellarData[stellar];
        bool placed = Place(spob->pos.h - shipData[0].pos.x, spob->pos.v - shipData[0].pos.y, x, y);
        RGBColor ink = SpobInk(spob);
        if ((spob->flags & kSpobIsStation) != 0 || (spob->flags2 & kSpobGateOrWormhole) != 0) {
            if (placed)
                Block(x, y, ink);
        } else {
            short radius = SpobRadius(spob);
            if (placed)
                Ring(x, y, radius, ink);
        }
    }
}

/* other ships in the system: heavy ones as blocks under a density scanner, the rest one pixel */
void Radar::Ships()
{
    int x;
    int y;

    for (short i = 1; i < kMaxShips; i++) {
        if (shipData[i].active == 0 || shipData[i].curSystem != shipData[0].curSystem || !ShipVisible(i))
            continue;
        bool placed = Place(shipData[i].pos.x - shipData[0].pos.x, shipData[i].pos.y - shipData[0].pos.y, x, y);
        RGBColor ink = ShipInk(i);
        if (!placed)
            continue;
        if (density != 0 && shipClass[shipData[i].type].mass >= 100)
            Block(x, y, ink);
        else
            Dot(x, y, ink);
    }
}

/* the player's dot in the centre */
void Radar::Player()
{
    RGBColor color;

    if (iff != 0)
        ColorCodeShip(shipData, &color);
    else
        color = *radarStatusColor[1];
    Dot(dcx, dcy, color);
}

/* on every other radar tick, far from the system's centre, with nav-default spobs and no jump targeted: an arrow
   toward the centre */
void Radar::DepartureArrow()
{
    FloatPoint tip;
    FloatPoint barb;
    int32_t links = 0;
    int32_t angle;

    if (radarCount == 0 || shipData[0].navTargetKind == kNavTargetLink)
        return;
    for (int32_t i = 0; i < kNavSlots; i++) {
        if (systemData[shipData[0].curSystem].navDefault[i] != -1)
            links++;
    }
    if (links <= 0)
        return;
    tip.x = tip.y = 0.0f;
    if (!(XYFloatSquaredDist(&shipData[0].pos, &tip) > kRadarArrowDist))
        return;
    angle = CalcInterceptAngle(&shipData[0].pos, &tip);
    RGBColor ink = *radarStatusColor[0];
    tip.x = barb.x = cx;
    tip.y = barb.y = cy;
    Accel(angle, 25.0f, &tip);
    Accel(angle, 50.0f, &barb);
    load.LineStepsDevice(DeviceX(tip.x), DeviceY(tip.y), DeviceX(barb.x), DeviceY(barb.y), ink, pen);
    tip = barb;
    Accel((angle + 0x87), 6.0f, &tip);
    load.LineStepsDevice(DeviceX(barb.x), DeviceY(barb.y), DeviceX(tip.x), DeviceY(tip.y), ink, pen);
    tip = barb;
    Accel((angle - 0x87), 6.0f, &tip);
    load.LineStepsDevice(DeviceX(barb.x), DeviceY(barb.y), DeviceX(tip.x), DeviceY(tip.y), ink, pen);
}

void Radar::Show()
{
    if (preventStatusCopy == 0)
        UI::Painter(UI::Surface::Screen()).Copy(UI::Surface::Load(), box, box);
}

} // namespace

// FUNCTION: EVNOVA 0x0045d600
// MAC: _DrawStatusRadar i386 0x000496e0 ppc 0x000520ec
void DrawStatusRadar(Boolean highlight)
{
    if (statusOffRect[kRadarRect].left >= statusOffRect[kRadarRect].right ||
        statusOffRect[kRadarRect].top >= statusOffRect[kRadarRect].bottom)
        return;
    if (playerIsLanded)
        highlight = 1;
    Boolean iff = shipData->HasIFF();
    Boolean density = shipData->HasDensityScanner();
    UI::Painter load(UI::Surface::Load());
    Radar radar(load, iff, density);

    // BUG (all versions): under static the exe draws the player dot and arrow at cx = the pattern index, cy unset
    // (off the radar); skipped here
    if (highlight == 0 && interferenceThisFrame != 0) {
        radar.Static();
    } else {
        radar.Background();
        if (highlight == 0) {
            UI::Painter::Clip clip(load, radar.Box());
            radar.Spobs();
            radar.Ships();
        }
        radar.Player();
        radar.DepartureArrow();
    }
    radar.Show();
}
