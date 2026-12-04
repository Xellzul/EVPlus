/* statusradar.cpp -- DrawStatusRadar (win link order 0x0045d600), the fifth member of the status-painter run and the one function of it that is NOT in statusparts.cpp. Notes: Research/notes/statusradar.md */

#include "gameutil.h"
#include "player.h"
#include "render.h"
#include "ships.h"
#include "stellar.h"
#include "space.h"
#include "game.h"
#include "painter.h"

/* the radar is statusOffRect[0] */
#define kRadarRect          0
#define kRadarScale         0.03125     /* 1/32: system units to radar pixels */
#define kRadarStaticFrames  10
#define kRadarArrowDist     7000000.0   /* draw the departure arrow past this squared distance */

namespace {

/* one draw of the radar: the box on the load page, its centre, the player's scanners */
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

private:
    short PlaceX(double dx) const;
    short PlaceY(double dy) const;
    RGBColor SpobInk(SpobRecord *spob) const;
    RGBColor ShipInk(short ship) const;
    static short SpobRadius(SpobRecord *spob);
    static bool ShipVisible(short ship);
    void Block(Rect blip, short radius, const RGBColor &ink, bool round);

    UI::Painter &load;
    Rect src;           /* in the status bar's picture */
    Rect box;           /* on the load page */
    int32_t cx;
    int32_t cy;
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

/* the radar column / row of an offset from the player in system units; double keeps the offset as computed */
short Radar::PlaceX(double dx) const
{
    return cx + (int32_t)dx * kRadarScale;
}

short Radar::PlaceY(double dy) const
{
    return cy + (int32_t)dy * kRadarScale;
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

/* the point blip grown by radius each way, cut to the box: framed, or an oval */
void Radar::Block(Rect blip, short radius, const RGBColor &ink, bool round)
{
    InsetRect(&blip, -radius, -radius);
    if (!SectRect(&blip, &box, &blip))
        return;
    if (round)
        load.Oval(blip, ink);
    else
        load.Frame(blip, ink);
}

/* the system's nav-default spobs: stations and gates framed, planets as ovals sized by their sprite */
void Radar::Spobs()
{
    Rect blip;
    short stellar;

    for (int32_t i = 0; i < kNavSlots; i++) {
        stellar = systemData[shipData[0].curSystem].navDefault[i];
        if (stellar == -1)
            continue;
        SpobRecord *spob = &stellarData[stellar];
        blip.left = blip.right = PlaceX(spob->pos.h - shipData[0].pos.x);
        blip.top = blip.bottom = PlaceY(spob->pos.v - shipData[0].pos.y);
        RGBColor ink = SpobInk(spob);
        if ((spob->flags & kSpobIsStation) != 0 || (spob->flags2 & kSpobGateOrWormhole) != 0)
            Block(blip, 1, ink, false);
        else
            Block(blip, SpobRadius(spob), ink, true);
    }
}

/* other ships in the system: heavy ones framed under a density scanner, the rest one pixel */
void Radar::Ships()
{
    Rect blip;

    for (short i = 1; i < kMaxShips; i++) {
        if (shipData[i].active == 0 || shipData[i].curSystem != shipData[0].curSystem || !ShipVisible(i))
            continue;
        blip.left = blip.right = PlaceX(shipData[i].pos.x - shipData[0].pos.x);
        blip.top = blip.bottom = PlaceY(shipData[i].pos.y - shipData[0].pos.y);
        RGBColor ink = ShipInk(i);
        if (density != 0 && shipClass[shipData[i].type].mass >= 100)
            Block(blip, 1, ink, false);
        else if (blip.left >= box.left && blip.left <= box.right && blip.top >= box.top && blip.top <= box.bottom)
            load.Line(blip.left, blip.top, blip.left, blip.top, ink);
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
    load.Line(cx, cy, cx, cy, color);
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
    load.Line(tip.x, tip.y, barb.x, barb.y, ink);
    tip = barb;
    Accel((angle + 0x87), 6.0f, &tip);
    load.Line(barb.x, barb.y, tip.x, tip.y, ink);
    tip = barb;
    Accel((angle - 0x87), 6.0f, &tip);
    load.Line(barb.x, barb.y, tip.x, tip.y, ink);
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
            radar.Spobs();
            radar.Ships();
        }
        radar.Player();
        radar.DepartureArrow();
    }
    radar.Show();
}
