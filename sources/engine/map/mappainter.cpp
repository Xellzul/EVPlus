/* mappainter.cpp -- the galaxy map's picture: routes, links, systems, arrows and names; the floating map */

#include "ships.h"
#include "game.h"
#include "gameutil.h"
#include "player.h"
#include "render.h"
#include "stellar.h"
#include "gamedialog.h"
#include "viewscale.h"
#include "space.h"
#include "text.h"
#include "painter.h"
#include "mapdialog.h"
#include "mappainter.h"

/* half sizes around a system's centre, big marks then small: its ring, the current system's dot, the brackets */
constexpr short kRingBig = 6;
constexpr short kRingSmall = 4;
constexpr short kDotBig = 3;
constexpr short kDotSmall = 2;
constexpr short kBracketBig = 8;
constexpr short kBracketSmall = 6;
constexpr short kBracketArm = 4;
/* pen widths */
constexpr short kRoutePen = 2;
constexpr short kRingPenBig = 2;
constexpr short kRingPenSmall = 1;
constexpr short kGatePenSelected = 3;
constexpr short kGatePen = 2;
/* the mission arrows: 16 px icons off the ring's top corners */
constexpr short kArrowSize = 0x10;
/* the name's offset from the system's centre */
constexpr double kNameOffsetH = 7.0;
constexpr double kNameOffsetV = 4.0;
/* a gate arrow's arms: their length and angle off the line */
constexpr float kGateArmLength = 8.0f;
constexpr short kGateArmAngle = 45;

MapView::MapView(const Rect &box) : box(box)
{
    width = box.right - box.left;
    height = box.bottom - box.top;
    originH = box.left + width / 2;
    originV = box.top + height / 2;
    scrollH = mapScroll.h;
    scrollV = mapScroll.v;
    zoom = mapZoom;
}

short GateDestSystem(short link)
{
    short stellar = stellarData[hypergateMapModeStellar].hyperLinks[link];
    short sys = stellarData[stellar].system;

    if (sys < 0 || sys >= kMaxSystems)
        sys = FindSystemFromStellar(stellar);
    return FindActiveCoLocatedSystem(sys);
}

namespace {

/* shown: the current system, an active explored one or a known one */
bool IsShown(short sys)
{
    if (shipData->curSystem == sys)
        return true;
    return (FindActiveCoLocatedSystem(sys) != -1 && systemData[sys].exploreLevel > 0)
        || systemData[sys].known != 0;
}

/* the mission arrows of sys's group; green alone unless several arrows may share a system */
void MissionArrows(short sys, bool &red, bool &green)
{
    red = false;
    green = false;
    for (short k = 0; k < kMissionSystMax; k++) {
        if (missionSyst[k] != -1
            && FindFirstCoLocatedSystem(sys) == FindFirstCoLocatedSystem(missionSyst[k])) {
            red = true;
            break;
        }
    }
    if (greenMissionSyst != -1
        && FindFirstCoLocatedSystem(sys) == FindFirstCoLocatedSystem(greenMissionSyst)) {
        green = true;
        if (multiArrowsOnSingleSystem == 0)
            red = false;
    }
}

} // namespace

/* the explored nebulae at the first picture size that covers them, laid over the map (partial: copied) */
void MapPainter::Nebulae(UI::Painter &back, bool partial)
{
    for (short i = 0; i < kMaxNebulae; i++) {
        if (nebulaData[i].loaded == 0 || nebulaData[i].explored == 0)
            continue;
        Rect nebR;
        nebR.left = (view.originH
                            + nebulaData[i].xPos / (float)mapZoom
                            - view.scrollH / mapZoom);
        nebR.top = (view.originV
                           + nebulaData[i].yPos / (float)mapZoom
                           - view.scrollV / mapZoom);
        nebR.right = (nebR.left
                             + nebulaData[i].width / (float)mapZoom);
        nebR.bottom = (nebR.top
                              + nebulaData[i].height / (float)mapZoom);
        Rect shown;
        if (!SectRect(&nebR, &view.box, &shown))
            continue;
        short fit = 0;
        for (short j = 0; j < kNebulaSizes; j++) {
            if (nebulaPic[i][j] != 0) {
                Rect bounds;
                QDGetPictureBounds(nebulaPic[i][j], &bounds);
                fit = j;
                if (bounds.right - bounds.left >= nebR.right - nebR.left
                        || bounds.bottom - bounds.top >= nebR.bottom - nebR.top)
                    break;
            }
        }
        if (nebulaPic[i][fit] != 0) {
            Rect r2;
            SectRect(&view.box, &nebR, &r2);
            back.Picture(nebulaPic[i][fit], nebR);
            p.Copy(UI::Surface(View::UIBack()), r2, r2, partial ? UI::Blit::Copy : UI::Blit::AdMax);
        }
    }
}

/* the map in overdraw order: route, links, rings and arrows, current dot, gate arrows, names */
void MapPainter::Map()
{
    if (hypergateMapMode == 0)
        Route();
    CurrentLinks();
    KnownLinks();
    TargetLink();
    Systems();
    CurrentDot();
    GateArrows();
    MapNames();
}

void MapPainter::Link(MapScroll from, MapScroll to, const RGBColor &colour, short pen)
{
    p.Line(view.X(from.h), view.Y(from.v), view.X(to.h), view.Y(to.v), colour, pen);
}

/* the hyper route, 2 px green */
void MapPainter::Route()
{
    for (short i = 0; i < kMaxHyperRoute - 1; i++) {
        if (hyperRoute[i] != -1 && hyperRoute[i + 1] != -1)
            Link(systemData[hyperRoute[i]].pos, systemData[hyperRoute[i + 1]].pos, brightGreen, kRoutePen);
    }
}

/* every link of the current system, over the route */
void MapPainter::CurrentLinks()
{
    short i = shipData->curSystem;

    for (short j = 0; j < kMaxSystemLinks; j++) {
        if (systemData[i].links[j] != -1) {
            short dest = FindActiveCoLocatedSystem(systemData[i].links[j]);
            if (dest != -1)
                Link(systemData[i].pos, systemData[dest].pos,
                     hypergateMapMode != 0 ? rgbRealDarkGrey : rgbLessDarkGrey);
        }
    }
}

/* known systems' links, skipping those into the current system or an earlier known one */
void MapPainter::KnownLinks()
{
    bool done[kMaxSystems] = {};

    done[shipData->curSystem] = true;
    for (short i = 0; i < kMaxSystems; i++) {
        if (systemData[i].loaded == 0 || systemData[i].exploreLevel <= 0 || systemData[i].known == 0)
            continue;
        for (short j = 0; j < kMaxSystemLinks; j++) {
            if (systemData[i].links[j] == -1)
                continue;
            short dest = FindActiveCoLocatedSystem(systemData[i].links[j]);
            if (dest == -1 || done[dest])
                continue;
            RGBColor color;
            if (i == shipData->curSystem && shipData->navTargetKind == kNavTargetLink
                && j == shipData->targetStellar)
                color = dimGreen;
            else if (hypergateMapMode != 0)
                color = rgbRealDarkGrey;
            else
                color = rgbLessDarkGrey;
            Link(systemData[i].pos, systemData[dest].pos, color);
        }
        done[i] = true;
    }
}

/* the targeted link once more, dim green */
void MapPainter::TargetLink()
{
    if (shipData->navTargetKind != kNavTargetLink)
        return;
    short i = shipData->curSystem;
    short j = shipData->targetStellar;
    if (j >= 0 && j < kMaxSystemLinks && systemData[i].links[j] != -1) {
        short dest = FindActiveCoLocatedSystem(systemData[i].links[j]);
        if (dest != -1)
            Link(systemData[i].pos, systemData[dest].pos, dimGreen);
    }
}

/* each shown system's ring, then its mission arrows */
void MapPainter::Systems()
{
    for (short i = 0; i < kMaxSystems; i++) {
        if (systemData[i].loaded == 0 || systemData[i].prepared == 0)
            continue;
        bool show = IsShown(i);
        bool redArrow;
        bool greenArrow;
        MissionArrows(i, redArrow, greenArrow);
        if (!show && !redArrow && !greenArrow)
            continue;
        Rect sysBox;
        sysBox.left = view.X(systemData[i].pos.h);
        sysBox.top = view.Y(systemData[i].pos.v);
        sysBox.right = sysBox.left;
        sysBox.bottom = sysBox.top;
        short pen;
        if (view.zoom <= kMapZoomBigMarks) {
            pen = kRingPenBig;
            InsetRect(&sysBox, -kRingBig, -kRingBig);
        } else {
            pen = kRingPenSmall;
            InsetRect(&sysBox, -kRingSmall, -kRingSmall);
        }
        p.FillOval(sysBox, UI::kBlack);
        RGBColor color;
        ColorCodeSystem(i, &color);
        p.Oval(sysBox, color, pen);
        Rect arrowBox;
        if (redArrow) {
            SetRect(&arrowBox, sysBox.left - kArrowSize, sysBox.top - kArrowSize, sysBox.left, sysBox.top);
            if (redMapArrow != NULL)
                p.Icon(redMapArrow, arrowBox);
        }
        if (greenArrow) {
            SetRect(&arrowBox, sysBox.right, sysBox.top - kArrowSize, sysBox.right + kArrowSize, sysBox.top);
            if (greenMapArrow != NULL)
                p.Icon(greenMapArrow, arrowBox);
        }
    }
}

/* the current system's cyan dot */
void MapPainter::CurrentDot()
{
    short cur = shipData->curSystem;

    if (cur < 0 || cur >= kMaxSystems)
        return;
    Rect sysBox;
    sysBox.left = view.X(systemData[cur].pos.h);
    sysBox.top = view.Y(systemData[cur].pos.v);
    sysBox.right = sysBox.left;
    sysBox.bottom = sysBox.top;
    if (view.zoom <= kMapZoomBigMarks)
        InsetRect(&sysBox, -kDotBig, -kDotBig);
    else
        InsetRect(&sysBox, -kDotSmall, -kDotSmall);
    p.FillOval(sysBox, *cyanColor);
    p.Oval(sysBox, *cyanColor);
}

/* hypergate mode: an arrow from each destination to the current system, white when selected; marks it known */
void MapPainter::GateArrows()
{
    // BUG: the upper bound tests hypergateMapMode, not the stellar, and can never fail
    if (!(hypergateMapMode != 0 && hypergateMapModeStellar >= 0
          && hypergateMapMode < kMaxSystems))
        return;
    for (short gateLink = 0; gateLink < kSpobHyperLinks; gateLink++) {
        if (stellarData[hypergateMapModeStellar].hyperLinks[gateLink] == -1)
            continue;
        short dest = GateDestSystem(gateLink);
        if (dest < 0 || dest >= kMaxSystems)
            continue;
        RGBColor color;
        short pen;
        if (dest == selSystem) {
            color = UI::kWhite;
            pen = kGatePenSelected;
        } else {
            color = *cyanColor;
            pen = kGatePen;
        }
        MapScroll from = systemData[shipData->curSystem].pos;
        MapScroll to = systemData[dest].pos;
        FloatPoint curPt;
        FloatPoint destPt;
        curPt.x = view.X(from.h);
        curPt.y = view.Y(from.v);
        destPt.x = view.X(to.h);
        destPt.y = view.Y(to.v);
        p.Line(destPt.x, destPt.y, curPt.x, curPt.y, color, pen);
        short angle = CalcInterceptAngle(&destPt, &curPt);
        curPt = destPt;
        Accel(angle + kGateArmAngle, kGateArmLength, &curPt);
        p.Line(destPt.x, destPt.y, curPt.x, curPt.y, color, pen);
        curPt = destPt;
        Accel((angle + kFullCircle - kGateArmAngle) % kFullCircle, kGateArmLength, &curPt);
        p.Line(destPt.x, destPt.y, curPt.x, curPt.y, color, pen);
        systemData[dest].known = 1;
    }
}

/* the explored systems' resource names; zoomed out only the selected one's */
void MapPainter::MapNames()
{
    // BUG (all versions): FromPascal reads past the 32-byte name when its length byte is over 31
    for (short i = 0; i < kMaxSystems; i++) {
        if (systemData[i].loaded != 0 && systemData[i].exploreLevel > 0
            && (view.zoom <= kMapZoomAllNames || i == selSystem)) {
            p.Text(view.X(systemData[i].pos.h) + kNameOffsetH, view.Y(systemData[i].pos.v) + kNameOffsetV,
                   FromPascal(systemData[i].name), { UI::Style::Small, UI::kWhite });
        }
    }
}

/* the selection's bright green corner brackets */
void MapPainter::Selection(short sys)
{
    if (sys == -1)
        return;
    Rect r2;
    r2.left = view.X(systemData[sys].pos.h);
    r2.top = view.Y(systemData[sys].pos.v);
    r2.right = r2.left;
    r2.bottom = r2.top;
    if (view.zoom <= kMapZoomBigMarks)
        InsetRect(&r2, -kBracketBig, -kBracketBig);
    else
        InsetRect(&r2, -kBracketSmall, -kBracketSmall);
    // BUG (all versions): Line leaves out its end pixel, so the arms are 3 px and the corners lopsided
    p.Line(r2.left + 1, r2.top, r2.left + kBracketArm, r2.top, brightGreen);
    p.Line(r2.left + 1, r2.bottom, r2.left + kBracketArm, r2.bottom, brightGreen);
    p.Line(r2.right - 1, r2.top, r2.right - kBracketArm, r2.top, brightGreen);
    p.Line(r2.right - 1, r2.bottom, r2.right - kBracketArm, r2.bottom, brightGreen);
    p.Line(r2.left, r2.top + 1, r2.left, r2.top + kBracketArm, brightGreen);
    p.Line(r2.left, r2.bottom - 1, r2.left, r2.bottom - kBracketArm, brightGreen);
    p.Line(r2.right, r2.top + 1, r2.right, r2.top + kBracketArm, brightGreen);
    p.Line(r2.right, r2.bottom - 1, r2.right, r2.bottom - kBracketArm, brightGreen);
}

/* the names once more over the brackets, from the display names */
void MapPainter::Names()
{
    const UI::TextSpec white = { UI::Style::Small, UI::kWhite };

    for (short i = 0; i < kMaxSystems; i++) {
        if (systemData[i].loaded != 0 && systemData[i].exploreLevel > 0
            && (view.zoom <= kMapZoomAllNames || i == selSystem)) {
            p.Text(view.X(systemData[i].pos.h) + kNameOffsetH, view.Y(systemData[i].pos.v) + kNameOffsetV,
                   SystName(i), white);
        }
    }
}

// FUNCTION: EVNOVA 0x004a99f0
// MAC: _DrawMapInFloatingFrame i386 0x00011304 ppc 0x00014c38
/* the in-flight map around the current system; it leaves mapScroll there */
void DrawMapInFloatingFrame(void)
{
    UI::Painter p{UI::Surface(floatingMapFrame)};

    mapScroll.h = systemData[shipData[0].curSystem].pos.h;
    mapScroll.v = systemData[shipData[0].curSystem].pos.v;

    double savedZoom = mapZoom;
    mapZoom = floatingMapZoom;

    p.Fill(floatingMapFrame->frameRect, UI::kBlack);
    p.Frame(floatingMapFrame->frameRect, floatingBorderColor);
    MapPainter(p, floatingMapFrame->frameRect).Map();

    mapZoom = savedZoom;
}

// FUNCTION: EVNOVA 0x004a9b30
// MAC: _ShowFloatingMap i386 0x00011440 ppc 0x00014d78
/* shows the in-flight map, the targeted link's system selected */
void ShowFloatingMap(void)
{
    if (floatingMapZoom <= 0.0)
        floatingMapZoom = 1.0;
    selSystem = -1;
    if (shipData->navTargetKind == kNavTargetLink) {
        short route = shipData->targetStellar;
        if (route >= 0 && route < kMaxSystemLinks) {
            short link = systemData[shipData->curSystem].links[route];
            // BUG (all versions): an empty link slot reads systemData[-1]
            if (systemData[link].loaded != 0)
                selSystem = link;
        }
    }
    hypergateMapMode = 0;
    showFloatingMap = 1;
    floatingMapStartTime = ReadTick();
    RecalcMissionSystsForMap();
    DrawMapInFloatingFrame();
}
