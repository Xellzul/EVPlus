/* mappainter.cpp -- the galaxy map's picture: nebulae, routes, links, systems, arrows and names; the floating map */

#include <algorithm>
#include <math.h>
#include "game.h"
#include "gameutil.h"
#include "render.h"
#include "stellar.h"
#include "gamedialog.h"
#include "space.h"
#include "text.h"
#include "painter.h"
#include "textlayout.h"
#include "viewscale.h"
#include "mapdialog.h"
#include "mappainter.h"
#include "hyperroute.h"

/* half sizes around a system's anchor, big marks then small: its ring, the current system's dot, the brackets */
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
/* the name's pen off the system's anchor */
constexpr double kNameOffsetH = 7.0;
constexpr double kNameOffsetV = 4.0;
/* a gate arrow's arms: their length and angle off the line */
constexpr float kGateArmLength = 8.0f;
constexpr short kGateArmAngle = 45;
/* the in-flight map's click boxes: half their side, wider with big marks */
constexpr double kFloatingPickSlop = 8;
constexpr double kFloatingWidePickSlop = 12;

namespace {

/* the active system of the gate's hyperLinks[link] destination, or -1; as PlayerEnterHypergate finds it */
short GateDestSystem(short link)
{
    short stellar = stellarData[hypergateMapModeStellar].hyperLinks[link];

    if (stellar < 0 || stellar >= kMaxStellars)
        return -1;
    short sys = stellarData[stellar].system;
    if (sys < 0 || sys >= kMaxSystems)
        sys = FindSystemFromStellar(stellar);
    return FindActiveCoLocatedSystem(sys);
}

} // namespace

short GateDestinations(short *list)
{
    short n = 0;

    if (hypergateMapMode == 0 || hypergateMapModeStellar < 0 || hypergateMapModeStellar >= kMaxStellars)
        return 0;
    for (short link = 0; link < kSpobHyperLinks; link++) {
        short dest = GateDestSystem(link);
        if (dest == -1 || std::find(list, list + n, dest) != list + n)
            continue;
        list[n++] = dest;
    }
    return n;
}

bool IsGateDestination(short sys)
{
    short list[kSpobHyperLinks];
    short n = GateDestinations(list);

    return std::find(list, list + n, sys) != list + n;
}

short TargetedLinkSystem(void)
{
    short slot = shipData->targetStellar;

    if (shipData->navTargetKind != kNavTargetLink || slot < 0 || slot >= kMaxSystemLinks)
        return -1;
    return FindActiveCoLocatedSystem(systemData[shipData->curSystem].links[slot]);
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

/* named: explored, and zoomed out only the selected one */
bool IsNamed(short sys, double zoom)
{
    return systemData[sys].loaded != 0 && systemData[sys].exploreLevel > 0
        && (zoom <= kMapZoomAllNames || sys == selSystem);
}

/* a device rect from its edges, kept to what a Rect holds */
Rect DeviceRect(int left, int top, int right, int bottom)
{
    Rect r;

    SetRect(&r, TextLayout::ClampShort(left), TextLayout::ClampShort(top), TextLayout::ClampShort(right),
            TextLayout::ClampShort(bottom));
    return r;
}

} // namespace

/* a logical pen width in device pixels, by the vertical scale like the rings */
int MapPainter::Pen(short logical) const
{
    return Scaled::DevicePen(logical, view.ScaleY());
}

/* the explored nebulae, each channel the greater of picture and map, at the first picture size that covers their device
   rect */
void MapPainter::Nebulae()
{
    const PlatRect &box = view.DeviceBox();

    for (short i = 0; i < kMaxNebulae; i++) {
        if (nebulaData[i].loaded == 0 || nebulaData[i].explored == 0)
            continue;
        DevicePoint at = view.At({ nebulaData[i].xPos, nebulaData[i].yPos });
        PlatRect place = { at.x, at.y, view.GalaxyX(nebulaData[i].width), view.GalaxyY(nebulaData[i].height) };
        if (place.x >= box.x + box.w || place.y >= box.y + box.h || place.x + place.w <= box.x
                || place.y + place.h <= box.y)
            continue;
        short fit = 0;
        for (short j = 0; j < kNebulaSizes; j++) {
            if (nebulaPic[i][j] != 0) {
                Rect bounds;
                QDGetPictureBounds(nebulaPic[i][j], &bounds);
                fit = j;
                if (bounds.right - bounds.left >= place.w || bounds.bottom - bounds.top >= place.h)
                    break;
            }
        }
        if (nebulaPic[i][fit] != 0)
            p.PictureDevice(nebulaPic[i][fit], place, UI::Blit::AdMax);
    }
}

/* the map in overdraw order: route, links, rings and arrows, current dot, gate arrows; names come after, over
   whatever the caller draws between */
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
}

void MapPainter::Link(MapScroll from, MapScroll to, const RGBColor &colour, int pen)
{
    DevicePoint a = view.At(from);
    DevicePoint b = view.At(to);

    Line((float)a.x, (float)a.y, (float)b.x, (float)b.y, colour, pen);
}

/* a line centred on its points: pulled back by half its pen, in whole pixels so it stays sharp; an odd pen still sits
   half a pixel right and down */
void MapPainter::Line(float x0, float y0, float x1, float y1, const RGBColor &colour, int pen)
{
    float hang = (float)(pen / 2);

    p.LineDevice(x0 - hang, y0 - hang, x1 - hang, y1 - hang, colour, (float)pen);
}

/* the route's pen: a link's plus an equal fringe each side, at least a pixel, so green shows beside a link over it */
int MapPainter::RoutePen() const
{
    int link = Pen(1);

    return link + 2 * std::max(1, SnapToPixel((kRoutePen * view.ScaleY() - link) / 2));
}

void MapPainter::Route()
{
    short from = shipData->curSystem;

    for (short i = 0; i < hyperRoute.Count(); i++) {
        short to = hyperRoute.At(i);
        if (systemData[from].pos.h != systemData[to].pos.h || systemData[from].pos.v != systemData[to].pos.v)
            Link(systemData[from].pos, systemData[to].pos, brightGreen, RoutePen());
        from = to;
    }
}

/* the targeted link slot when its system is shown, else -1 */
short MapPainter::TargetedSlot() const
{
    return TargetedLinkSystem() != -1 ? shipData->targetStellar : -1;
}

/* the current system's links except the targeted one */
void MapPainter::CurrentLinks()
{
    short i = shipData->curSystem;
    short targeted = TargetedSlot();

    for (short j = 0; j < kMaxSystemLinks; j++) {
        if (systemData[i].links[j] != -1 && j != targeted) {
            short dest = FindActiveCoLocatedSystem(systemData[i].links[j]);
            if (dest != -1)
                Link(systemData[i].pos, systemData[dest].pos,
                     hypergateMapMode != 0 ? rgbRealDarkGrey : rgbLessDarkGrey, Pen(1));
        }
    }
}

/* the other known systems' links, skipping those into the current system or an earlier known one */
void MapPainter::KnownLinks()
{
    bool done[kMaxSystems] = {};

    done[shipData->curSystem] = true;
    for (short i = 0; i < kMaxSystems; i++) {
        if (systemData[i].loaded == 0 || systemData[i].exploreLevel <= 0 || systemData[i].known == 0)
            continue;
        /* CurrentLinks draws the current system's links; a line drawn twice gets heavier edges */
        for (short j = 0; j < kMaxSystemLinks && i != shipData->curSystem; j++) {
            if (systemData[i].links[j] == -1)
                continue;
            short dest = FindActiveCoLocatedSystem(systemData[i].links[j]);
            if (dest == -1 || done[dest])
                continue;
            Link(systemData[i].pos, systemData[dest].pos,
                 hypergateMapMode != 0 ? rgbRealDarkGrey : rgbLessDarkGrey, Pen(1));
        }
        done[i] = true;
    }
}

/* the targeted link over every other, dim green */
void MapPainter::TargetLink()
{
    short i = shipData->curSystem;
    short j = TargetedSlot();

    if (j != -1)
        Link(systemData[i].pos, systemData[FindActiveCoLocatedSystem(systemData[i].links[j])].pos, dimGreen, Pen(1));
}

/* each shown system's ring on a black disc that ends under the ring's middle, so only the ring smooths the outer
   edge; then its mission arrows off the top corners of the ring's box */
void MapPainter::Systems()
{
    bool big = view.Zoom() <= kMapZoomBigMarks;
    short half = big ? kRingBig : kRingSmall;
    float radius = (float)(half * view.ScaleY());
    float pen = (float)((big ? kRingPenBig : kRingPenSmall) * view.ScaleY());
    int sideX = view.OffsetX(half);
    int sideY = view.OffsetY(half);
    int arrowW = view.OffsetX(kArrowSize);
    int arrowH = view.OffsetY(kArrowSize);

    for (short i = 0; i < kMaxSystems; i++) {
        if (systemData[i].loaded == 0 || systemData[i].prepared == 0)
            continue;
        bool show = IsShown(i);
        bool redArrow;
        bool greenArrow;
        MissionArrows(i, redArrow, greenArrow);
        if (!show && !redArrow && !greenArrow)
            continue;
        DevicePoint at = view.At(systemData[i].pos);
        p.DiscDevice(at.x, at.y, radius - pen / 2, UI::kBlack);
        RGBColor color;
        ColorCodeSystem(i, &color);
        p.RingDevice(at.x, at.y, radius, pen, color);
        if (redArrow && redMapArrow != NULL)
            p.IconDevice(redMapArrow, { at.x - sideX - arrowW, at.y - sideY - arrowH, arrowW, arrowH });
        if (greenArrow && greenMapArrow != NULL)
            p.IconDevice(greenMapArrow, { at.x + sideX, at.y - sideY - arrowH, arrowW, arrowH });
    }
}

/* the current system's cyan dot, around the same point as its ring */
void MapPainter::CurrentDot()
{
    short cur = shipData->curSystem;

    if (cur < 0 || cur >= kMaxSystems)
        return;
    DevicePoint at = view.At(systemData[cur].pos);
    short half = view.Zoom() <= kMapZoomBigMarks ? kDotBig : kDotSmall;
    p.DiscDevice(at.x, at.y, (float)(half * view.ScaleY()), *cyanColor);
}

/* hypergate mode: an arrow from each destination to the current system, white when selected */
void MapPainter::GateArrows()
{
    short dests[kSpobHyperLinks];
    short count = GateDestinations(dests);

    for (short k = 0; k < count; k++) {
        short dest = dests[k];
        bool selected = dest == selSystem;
        RGBColor color = selected ? UI::kWhite : *cyanColor;
        int pen = Pen(selected ? kGatePenSelected : kGatePen);
        DevicePoint cur = view.At(systemData[shipData->curSystem].pos);
        DevicePoint at = view.At(systemData[dest].pos);
        FloatPoint curPt = { (float)cur.x, (float)cur.y };
        FloatPoint destPt = { (float)at.x, (float)at.y };
        /* the tip on the destination's anchor: the line's half-pen hang and its half-pen overrun past the end are taken
           back */
        short angle = CalcInterceptAngle(&destPt, &curPt);
        float dx = curPt.x - destPt.x;
        float dy = curPt.y - destPt.y;
        float length = sqrtf(dx * dx + dy * dy);
        float half = pen / 2.0f;
        float ux = length > 0 ? dx / length * half : 0;
        float uy = length > 0 ? dy / length * half : 0;
        p.LineDevice(destPt.x + ux - half, destPt.y + uy - half, curPt.x - half, curPt.y - half, color, (float)pen);
        for (short turn : { angle + kGateArmAngle, (angle + kFullCircle - kGateArmAngle) % kFullCircle }) {
            FloatPoint arm = { 0, 0 };
            Accel(turn, kGateArmLength, &arm);
            float ax = arm.x * (float)view.ScaleX();
            float ay = arm.y * (float)view.ScaleY();
            float armLength = sqrtf(ax * ax + ay * ay);
            float bx = armLength > 0 ? ax / armLength * half : 0;
            float by = armLength > 0 ? ay / armLength * half : 0;
            p.LineDevice(destPt.x + bx - half, destPt.y + by - half, destPt.x + ax - half, destPt.y + ay - half, color,
                         (float)pen);
        }
    }
}

/* a system's name at the name offset from its anchor; with big marks it starts past the selection's bracket */
void MapPainter::Name(short sys, const std::string &name)
{
    DevicePoint at = view.At(systemData[sys].pos);
    double offset = view.Zoom() <= kMapZoomBigMarks ? kBracketBig : kNameOffsetH;

    p.TextDevice(at.x + view.OffsetX(offset), at.y + view.OffsetY(kNameOffsetV), name,
                 { UI::Style::Small, UI::kWhite });
}

/* the selection's bright green corner brackets: arms a pen thick along the four lines of a box */
void MapPainter::Selection(short sys)
{
    if (sys == -1)
        return;
    DevicePoint at = view.At(systemData[sys].pos);
    double reach = view.Zoom() <= kMapZoomBigMarks ? kBracketBig : kBracketSmall;
    /* the box spans -reach..reach around the anchor; each arm runs from a pen in from the corner, which stays open, to
       reach - kBracketArm */
    int penX = Scaled::DevicePen(1, view.ScaleX());
    int penY = Scaled::DevicePen(1, view.ScaleY());
    int edgeX = view.OffsetX(reach);
    int edgeY = view.OffsetY(reach);
    int armX = view.OffsetX(reach - kBracketArm);
    int armY = view.OffsetY(reach - kBracketArm);
    const int spansX[2][2] = { { -edgeX + penX, -armX }, { armX, edgeX - penX } };
    const int spansY[2][2] = { { -edgeY + penY, -armY }, { armY, edgeY - penY } };

    for (int side : { -1, 1 }) {
        int lineX = at.x + (side < 0 ? -edgeX : edgeX - penX);
        int lineY = at.y + (side < 0 ? -edgeY : edgeY - penY);
        for (int k = 0; k < 2; k++) {
            p.FillDevice(DeviceRect(at.x + spansX[k][0], lineY, at.x + spansX[k][1], lineY + penY), brightGreen);
            p.FillDevice(DeviceRect(lineX, at.y + spansY[k][0], lineX + penX, at.y + spansY[k][1]), brightGreen);
        }
    }
}

/* the named systems' names (IsNamed), over the brackets on the galaxy map */
void MapPainter::Names()
{
    for (short i = 0; i < kMaxSystems; i++) {
        if (IsNamed(i, view.Zoom()))
            Name(i, SystName(i));
    }
}

namespace {

/* the in-flight map's view: the current system in the middle */
MapView FloatingMapView()
{
    MapView view(floatingMapFrame->frameRect, floatingMapFrame->framePort->pix, floatingMapZoom);

    view.SetScroll(systemData[shipData->curSystem].pos.h, systemData[shipData->curSystem].pos.v);
    return view;
}

/* the mouse in the box -slop .. slop - 1 logical pixels around an anchor, compared in device pixels */
bool NearMark(DevicePoint mouse, DevicePoint at, const MapView &view, double slop)
{
    int h = view.OffsetX(slop);
    int v = view.OffsetY(slop);

    return mouse.x >= at.x - h && mouse.x < at.x + h && mouse.y >= at.y - v && mouse.y < at.y + v;
}

} // namespace

/* the in-flight map around the current system; it leaves mapScroll there */
void DrawMapInFloatingFrame(void)
{
    UI::Painter p{UI::Surface(floatingMapFrame)};

    mapScroll.h = systemData[shipData[0].curSystem].pos.h;
    mapScroll.v = systemData[shipData[0].curSystem].pos.v;

    MapView view = FloatingMapView();
    p.Fill(floatingMapFrame->frameRect, UI::kBlack);
    MapPainter painter(p, view);
    painter.Map();
    painter.Names();
    /* the border last, so marks and names near the edge do not cover it */
    p.Frame(floatingMapFrame->frameRect, floatingBorderColor);
}

/* measured where the map is drawn: the overlay shows the frame's pixels one to one on the screen */
short FloatingMapClick(void)
{
    int32_t h;
    int32_t v;

    MouseReadPosition(&h, &v);
    Rect place = View::ScreenRectOfView(floatingMapRect);
    DevicePoint mouse = { h - place.left, v - place.top };
    MapView view = FloatingMapView();
    const SystRecord &current = systemData[shipData->curSystem];

    if (NearMark(mouse, view.At(current.pos), view, kFloatingPickSlop))
        return -1;
    double slop = floatingMapZoom <= kMapZoomBigMarks ? kFloatingWidePickSlop : kFloatingPickSlop;
    for (short link = 0; link < kMaxSystemLinks; link++) {
        short dest = current.links[link];
        if (dest != -1 && FindActiveCoLocatedSystem(dest) != -1
            && NearMark(mouse, view.At(systemData[dest].pos), view, slop))
            return link;
    }
    return -2;
}

// FUNCTION: EVNOVA 0x004a9b30
// MAC: _ShowFloatingMap i386 0x00011440 ppc 0x00014d78
/* shows the in-flight map, the targeted link's system selected */
void ShowFloatingMap(void)
{
    if (floatingMapZoom <= 0.0)
        floatingMapZoom = 1.0;
    selSystem = TargetedLinkSystem();
    hypergateMapMode = 0;
    showFloatingMap = 1;
    floatingMapStartTime = ReadTick();
    RecalcMissionSystsForMap();
    DrawMapInFloatingFrame();
}
