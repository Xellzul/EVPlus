/* dosystemmap.cpp -- the galaxy map dialog: its input, selection, route edit and redraw */

#include "ships.h"
#include "game.h"
#include "gameutil.h"
#include "player.h"
#include "render.h"
#include "sound.h"
#include "stellar.h"
#include "gamedialog.h"
#include "viewscale.h"
#include "space.h"
#include "buttons.h"
#include "text.h"
#include "painter.h"
#include "hyperroute.h"
#include "mapdialog.h"
#include "mapinfluence.h"
#include "mapinfopanel.h"
#include "mappainter.h"

double mapZoom = 0.5625;
double floatingMapZoom = 0.5625;

constexpr short kMapDlogID = 2000;
constexpr short kMapPictID = 0x213d;
constexpr short kNebulaPictBase = 0x251c;

/* zoom steps (galaxy units per pixel) and the limits they stop at */
constexpr double kZoomOutStep = 1.333333;
constexpr double kZoomInStep = 0.75;
constexpr double kZoomInLimit = 0.5;        /* zoom in while above it */
constexpr double kZoomOutLimit = 2.0;       /* zoom out while below it */
/* an arrow key's scroll, in galaxy units */
constexpr short kArrowScroll = 10;
/* a system's click rect around its centre: -10..+9 */
constexpr short kPickSlop = 10;
/* the button bar's slots */
constexpr short kMapSlotItems[] = {
    kItemAccept, kMapZoomOutItem, kMapZoomInItem, kMapClearRouteItem, kMapBordersItem, kMapSearchItem,
};

namespace {

bool ShiftDown()
{
    return KeyCheck(kScanLShift) != 0 || KeyCheck(kScanRShift) != 0;
}

/* the galaxy map dialog; Filter reaches the open map through current */
class MapDialog final : public GameDialog {
public:
    void Run();
    static void Draw();

private:
    void Hit(short itemHit) override;
    static Boolean Filter(DialogPtr dlg, const DialogEvent &event, short *itemHit);
    static void UpdateZoomFlags();
    void Finish(short savedStellar, unsigned char savedShow);

    bool Key(const DialogEvent &event, short *itemHit);
    void TabGate(const DialogEvent &event);
    void TabLink();
    void CenterOnCurrent();
    void Scroll(short dh, short dv);

    void ToggleBorders();
    void Zoom(double step);
    void ClearRoute();
    void ClickMap();
    short Pick(Point mouse, bool *gateDest);
    void EditRoute(short sys);
    void Target(short sys, bool gateDest);
    void Drag(Point mouse);

    static MapDialog *current;

    HyperRoute route;
    Rect box;           /* the map picture item's rect */
};

MapDialog *MapDialog::current = nullptr;

/* opens the map, runs it, closes it and sets the target */
void MapDialog::Run()
{
    if (screenFaded != 0)
        return;
    ShowTheCursor();
    MapDialog *previous = current;
    current = this;
    dialog.Open(kMapDlogID, MapDialogUpdate, Filter, &mapDialog);
    if (!dialog.IsOpen()) {
        current = previous;
        return;
    }
    Picture nebulae[kMaxNebulae][kNebulaSizes];
    Picture backdrop(mapBackgroundPic);
    unsigned char savedShow = settings.showMapBorders;
    influenceCoordsCached = 0;
    short savedStellar = shipData->targetStellar;
    if (mapZoom <= 0.0)
        mapZoom = 1.0;
    HyperRoute::Compact();
    route.Measure();
    showClearRouteButton = 0;
    if (hypergateMapMode == 0 && route.HasHops())
        showClearRouteButton = 1;
    for (short i = 0; i < kMaxNebulae; i++) {
        if (nebulaData[i].loaded != 0 && nebulaData[i].explored != 0) {
            for (short j = 0; j < kNebulaSizes; j++) {
                nebulae[i][j].Bind(nebulaPic[i][j]);
                nebulae[i][j].Load(kNebulaPictBase + i * kNebulaSizes + j);
            }
        }
    }
    partialMapDialogUpdate = 0;
    ClearMapInfluence();
    RecalcMissionSystsForMap();
    // BUG (all versions): a targeted link that is now hidden selects -1
    if (shipData->navTargetKind == kNavTargetLink && shipData->targetStellar != -1 && onPlanet == 0)
        selSystem = FindActiveCoLocatedSystem(
            systemData[shipData->curSystem].links[shipData->targetStellar]);
    else
        selSystem = shipData->curSystem;
    backdrop.Load(kMapPictID);
    FlushEvents(everyEvent - diskMask, 0);
    RedrawDialog(mapDialog);
    MapDialogUpdate();
    short itemType;
    Handle item;
    GetDialogItem(mapDialog, kMapPictItem, &itemType, &item, &box);
    if (settings.showMapBorders != 0)
        RecalcAllMapInfluence(&box);
    Loop();
    short halfW = (GetDialogPortRect(mapDialog)->right - GetDialogPortRect(mapDialog)->left) / 2;
    short halfH = (GetDialogPortRect(mapDialog)->bottom - GetDialogPortRect(mapDialog)->top) / 2;
    while (KeyCheck(keyPrefs.map))
        BusyIdle();
    dialog.Close();
    current = previous;
    for (short i = 0; i < kMaxNebulae; i++)
        for (short j = 0; j < kNebulaSizes; j++)
            nebulae[i][j].Release();
    backdrop.Release();

    /* the status bar is redrawn when the dialog covered it */
    short centreH = (GetCWindowPortRect(gWind)->right - GetCWindowPortRect(gWind)->left) / 2;
    short centreV = (GetCWindowPortRect(gWind)->bottom - GetCWindowPortRect(gWind)->top) / 2;
    Rect r;
    SetRect(&r, centreH - halfW, centreV - halfH, centreH + halfW, centreV + halfH);
    Rect status = *GetCWindowPortRect(gWind);
    status.left = status.right - kStatusBarWidth;
    if (SectRect(&r, &status, &status))
        RedrawStatus(1);
    RedrawDialogs(1);
    OSCursorReset();
    cursorHidden = 0;
    ShowTheCursor();
    Finish(savedStellar, savedShow);
    FlushEvents(7, 0);
}

/* the target as the map closes (landed: the planet target restored), then the borders setting saved */
void MapDialog::Finish(short savedStellar, unsigned char savedShow)
{
    if (portDialog != NULL && playerIsLanded != 0) {
        shipData->targetStellar = savedStellar;
    } else {
        // BUG (all versions): the route's next hop replaces any target picked in the map
        if (hypergateMapMode == 0)
            HyperRoute::Cue();
    }
    if (portDialog == NULL && playerIsLanded == 0
        && settings.showMapBorders != savedShow)
        SavePrefs();
}

void MapDialog::Hit(short itemHit)
{
    if (itemHit == kItemAccept)
        done = 1;
    if (itemHit == kMapCursorItem) {
        cursorHidden = 0;
        ShowTheCursor();
    }
    if (itemHit == kMapBordersItem)
        ToggleBorders();
    if (itemHit == kMapZoomOutItem && canZoomOut != 0)
        Zoom(kZoomOutStep);
    if (itemHit == kMapZoomInItem && canZoomIn != 0)
        Zoom(kZoomInStep);
    if (itemHit == kMapClearRouteItem)
        ClearRoute();
    if (itemHit == kMapSearchItem)
        DoSystemSearch();
    if (itemHit == kMapPictItem)
        ClickMap();
}

void MapDialog::ToggleBorders()
{
    settings.showMapBorders = (settings.showMapBorders == 0);
    InvalDialogItem(mapDialog, kMapBordersItem);
    InvalDialogItem(mapDialog, kMapPictItem);
    if (settings.showMapBorders != 0)
        RecalcAllMapInfluence(&box);
}

void MapDialog::Zoom(double step)
{
    // BUG (all versions): 1.333333 x 0.75 is not 1, so zooming out and in drifts
    mapZoom = mapZoom * step;
    InvalDialogItem(mapDialog, kMapInfoItem);
    InvalDialogItem(mapDialog, kMapPictItem);
    InvalDialogItem(mapDialog, kMapZoomOutItem);
    InvalDialogItem(mapDialog, kMapZoomInItem);
    InvalDialogItem(mapDialog, kMapRouteItem);
    if (settings.showMapBorders != 0)
        RecalcAllMapInfluence(&box);
}

/* Clear Route: redrawn at once; the target is dropped (landed: kept), its kind is kept */
void MapDialog::ClearRoute()
{
    route.Clear();
    showClearRouteButton = 0;
    InvalDialogItem(mapDialog, kMapPictItem);
    InvalDialogItem(mapDialog, kMapRouteItem);
    InvalDialogItem(mapDialog, kMapClearRouteItem);
    MapDialogUpdate();
    if (portDialog == NULL || playerIsLanded == 0)  /* landed: the target is the planet, restored on close */
        shipData->targetStellar = -1;
    statusRedraw[kRedrawNav] = 1;
    DrawStatus();
}

/* a click in the map: a system is selected (shift: the route edited), empty space drags the map */
void MapDialog::ClickMap()
{
    Point mouse;
    bool gateDest = false;

    GetMouse(&mouse);
    short sys = Pick(mouse, &gateDest);
    if (sys != -1)
        sys = FindActiveCoLocatedSystem(sys);
    if (sys == -1) {
        Drag(mouse);
        return;
    }
    InvalDialogItem(mapDialog, kMapInfoItem);
    InvalDialogItem(mapDialog, kMapPictItem);
    InvalDialogItem(mapDialog, kMapRouteItem);
    if (ShiftDown() && hypergateMapMode == 0)
        EditRoute(sys);
    else
        Target(sys, gateDest);
}

/* the clickable system under the mouse, first by index, or -1; gateDest: the last tested one's gate flag */
short MapDialog::Pick(Point mouse, bool *gateDest)
{
    MapView view(box);

    for (short sys = 0; sys < kMaxSystems; sys++) {
        if (systemData[sys].loaded == 0)
            continue;
        Rect r;
        r.left = view.X(systemData[sys].pos.h);
        r.top = view.Y(systemData[sys].pos.v);
        r.right = r.left;
        r.bottom = r.top;
        InsetRect(&r, -kPickSlop, -kPickSlop);
        if (!PtInRectPoint(mouse, &r))
            continue;
        bool inRoute = false;
        for (short k = 0; k < kMissionSystMax; k++) {
            if (sys == missionSyst[k] && missionSyst[k] != -1) {
                inRoute = true;
                break;
            }
        }
        bool selected = greenMissionSyst == sys;
        *gateDest = false;
        if (hypergateMapMode != 0 && hypergateMapModeStellar >= 0
            && hypergateMapModeStellar < kMaxStellars) {
            for (short i = 0; i < kSpobHyperLinks; i++) {
                if (stellarData[hypergateMapModeStellar].hyperLinks[i] != -1
                    && GateDestSystem(i) == sys) {
                    *gateDest = true;
                    break;
                }
            }
        }
        if (hypergateMapMode != 0 && !*gateDest
            && sys != shipData->curSystem)
            continue;
        if (systemData[sys].known != 0)
            return sys;
        if (inRoute || selected || *gateDest)
            return sys;

        /* an unknown system: only a link of the current system, or with shift of the route's end */
        short prev;
        if (!ShiftDown() || route.Len() <= 1) {
            prev = shipData->curSystem;
        } else {
            prev = hyperRoute[route.Len() - 1];
            if (systemData[prev].pos.h == systemData[sys].pos.h
                && systemData[prev].pos.v == systemData[sys].pos.v)
                return sys;
        }
        for (short i = 0; i < kMaxSystemLinks; i++) {
            if (systemData[prev].links[i] == -1)
                continue;
            short link = FindActiveCoLocatedSystem(systemData[prev].links[i]);
            if (link == -1)  /* the link's system is hidden */
                continue;
            if (link == sys)
                return link;
            if (systemData[link].pos.h == systemData[sys].pos.h
                && systemData[link].pos.v == systemData[sys].pos.v)
                return link;
        }
    }
    return -1;
}

/* shift-click: the route edited; an appended hop is selected and lights Clear Route */
void MapDialog::EditRoute(short sys)
{
    // BUG (all versions): a cut keeps the selection and never turns Clear Route off, even down to no hops
    if (!route.Edit(sys))
        return;
    showClearRouteButton = 1;
    InvalDialogItem(mapDialog, kMapPictItem);
    InvalDialogItem(mapDialog, kMapRouteItem);
    InvalDialogItem(mapDialog, kMapClearRouteItem);
    {
        UI::Painter load(UI::Surface::Load());

        load.Fill(*GetDialogPortRect(mapDialog), UI::kBlack);
        if (mapBackgroundPic != NULL)
            load.Picture(mapBackgroundPic, *GetDialogPortRect(mapDialog));
    }
    MapButtons().DrawOnDialog(-1);
    selSystem = sys;
}

/* plain click: sys selected and, in flight, targeted as a gate destination or a link of the current system */
void MapDialog::Target(short sys, bool gateDest)
{
    selSystem = sys;
    if (onPlanet != 0)
        return;
    if (hypergateMapMode != 0) {
        if (gateDest) {
            shipData->navTargetKind = kNavTargetGate;
            shipData->targetStellar = selSystem;
        } else {
            shipData->navTargetKind = -1;
            shipData->targetStellar = -1;
        }
        return;
    }
    short link = -1;
    for (short i = 0; i < kMaxSystemLinks; i++) {
        if (systemData[shipData->curSystem].links[i] != -1
            && sys == FindActiveCoLocatedSystem(systemData[shipData->curSystem].links[i])) {
            link = i;
            break;
        }
    }
    if (link != -1) {
        shipData->navTargetKind = kNavTargetLink;
        shipData->targetStellar = link;
    } else {
        // BUG (all versions): a system that is no link drops the target but keeps navTargetKind
        shipData->targetStellar = -1;
    }
    statusRedraw[kRedrawNav] = 1;
    DrawStatus();
}

/* drags the map while the button is down, redrawing only the map; then the borders and a full redraw */
void MapDialog::Drag(Point mouse)
{
    if (!StillDown())
        return;
    Point anchor;
    GetMouse(&anchor);
    MapScroll savedScroll = mapScroll;
    while (StillDown()) {
        BusyIdle();
        short prevV = mouse.v;
        short prevH = mouse.h;
        GetMouse(&mouse);
        // BUG (all versions): a far drag converts an out-of-range double to short (UB)
        mapScroll.h = (savedScroll.h
                              - (mouse.h - anchor.h) * mapZoom);
        mapScroll.v = (savedScroll.v
                              - (mouse.v - anchor.v) * mapZoom);
        ScrollMapDisplay(mouse.h - prevH, mouse.v - prevV);
        nv_UpdateDialogWindow(0);
    }
    MouseFlushWheel();      /* no zoom from notches turned during the drag */
    if (settings.showMapBorders != 0)
        RecalcAllMapInfluence(&box);
    if (mapScroll.h != savedScroll.h
        || mapScroll.v != savedScroll.v)
        MapDialogUpdate();
}

/* which zoom buttons are lit */
void MapDialog::UpdateZoomFlags()
{
    canZoomIn = mapZoom > kZoomInLimit ? 1 : 0;
    canZoomOut = mapZoom < kZoomOutLimit ? 1 : 0;
}

/* keys, clicks outside the map (the buttons, after a full redraw), the borders' idle refine and the wheel */
Boolean MapDialog::Filter(DialogPtr dlg, const DialogEvent &event, short *itemHit)
{
    UpdateZoomFlags();
    if (event.what == DialogInput::Key && current->Key(event, itemHit))
        return 1;
    if (event.what == DialogInput::Click) {
        Point pt = event.where;
        if (PtInRect(pt.h, pt.v, &current->box) != 0) {
            *itemHit = kMapPictItem;
            return 1;
        }
        MapDialogUpdate();
        return ButtonItemHit(MapButtons().Track(pt), kMapSlotItems, itemHit);
    }
    if (event.what == DialogInput::Idle && settings.showMapBorders != 0
        && influenceCoordsCached != 0)
        RefineMapInfluence();
    if (event.what == DialogInput::Idle) {
        /* the wheel: one notch up presses + while it is lit, one notch down - */
        short notches = MouseTakeWheel();
        if (notches > 0 && canZoomIn != 0) {
            *itemHit = kMapZoomInItem;
            return 1;
        }
        if (notches < 0 && canZoomOut != 0) {
            *itemHit = kMapZoomOutItem;
            return 1;
        }
    }
    return 0;
}

/* a key: true with the item it presses; Tab, space and the arrows also go on to the dialog manager */
bool MapDialog::Key(const DialogEvent &event, short *itemHit)
{
    EventChar key = tolower(event.ch);

    if (IsReturnChar(key) || key == kEscapeChar) {
        *itemHit = kItemAccept;
        return true;
    } else if ((key == kTabChar || key == '\\') && onPlanet == 0) {
        if (hypergateMapMode != 0 && hypergateMapModeStellar >= 0
            && hypergateMapModeStellar < kMaxStellars)
            TabGate(event);
        else
            TabLink();
    } else if (key == 'c') {
        // BUG (all versions): c clears the route while Clear Route is unlit, in hypergate mode too
        *itemHit = kMapClearRouteItem;
        return true;
    } else if (key == 'b') {
        *itemHit = kMapBordersItem;
        return true;
    } else if (key == ' ') {
        CenterOnCurrent();
    } else if (key == '-') {
        *itemHit = kMapZoomOutItem;
        return true;
    } else if (key == '+' || key == '=') {
        *itemHit = kMapZoomInItem;
        return true;
    } else if (key == kLeftArrowChar) {
        Scroll(-kArrowScroll, 0);
    } else if (key == kRightArrowChar) {
        Scroll(kArrowScroll, 0);
    } else if (key == kUpArrowChar) {
        Scroll(0, -kArrowScroll);
    } else if (key == kDownArrowChar) {
        Scroll(0, kArrowScroll);
    } else if (key == 'f' || key == 's') {
        *itemHit = kMapSearchItem;
        return true;
    } else if (KeyCheck(keyPrefs.map) != 0) {
        /* the map key ends the map only when no key above matched */
        *itemHit = kItemAccept;
        return true;
    }
    return false;
}

/* Tab in hypergate mode: the next gate destination (shift: the previous) targeted and selected */
void MapDialog::TabGate(const DialogEvent &event)
{
    short list[kSpobHyperLinks];
    short n = 0;

    for (short i = 0; i < kSpobHyperLinks; i++)
        list[i] = -1;
    for (short i = 0; i < kSpobHyperLinks; i++) {
        short stellar = stellarData[hypergateMapModeStellar].hyperLinks[i];
        // BUG (all versions): a stellar index bounded by kMaxSystems, not kMaxStellars
        if (stellar >= 0 && stellar < kMaxSystems) {
            // BUG (all versions): not the active co-located member clicks use, so a jump can miss it
            list[n] = FindSystemFromStellar(stellar);
            n++;
        }
    }
    if (n <= 0)
        return;
    short cur = -1;
    for (short i = 0; i < n; i++) {
        if (selSystem == list[i]) {
            cur = i;
            break;
        }
    }
    if (cur == -1)
        cur = 0;
    else if ((event.mods & shiftKey) != 0)
        cur = cur == 0 ? n - 1 : cur - 1;
    else
        cur = (cur + 1) % n;
    shipData[0].navTargetKind = kNavTargetGate;
    shipData[0].targetStellar = list[cur];
    selSystem = list[cur];
    InvalDialogItem(mapDialog, kMapInfoItem);
    InvalDialogItem(mapDialog, kMapPictItem);
    InvalDialogItem(mapDialog, kMapRouteItem);
}

/* Tab: the next shown link of the current system targeted, its system selected */
void MapDialog::TabLink()
{
    bool ok[kMaxSystemLinks];
    short count = 0;

    shipData[0].navTargetKind = kNavTargetLink;
    for (short i = 0; i < kMaxSystemLinks; i++) {
        ok[i] = systemData[shipData[0].curSystem].links[i] != -1
            && FindActiveCoLocatedSystem(systemData[shipData[0].curSystem].links[i]) != -1;
        if (ok[i])
            count++;
    }
    // BUG (all versions): steps on from whatever targetStellar held (even a planet) and ignores shift
    if (count > 0) {
        do {
            shipData[0].targetStellar += 1;
            if (shipData[0].targetStellar >= kMaxSystemLinks)
                shipData[0].targetStellar = 0;
            if (shipData[0].targetStellar < 0)
                shipData[0].targetStellar = kMaxSystemLinks - 1;
        } while (!ok[shipData[0].targetStellar]);
    } else
        shipData[0].targetStellar = -1;
    statusRedraw[kRedrawNav] = 1;
    InvalDialogItem(mapDialog, kMapInfoItem);
    InvalDialogItem(mapDialog, kMapPictItem);
    InvalDialogItem(mapDialog, kMapRouteItem);
    DrawStatus();
    if (shipData[0].navTargetKind == kNavTargetLink && shipData[0].targetStellar != -1)
        selSystem = FindActiveCoLocatedSystem(
            systemData[shipData[0].curSystem].links[shipData[0].targetStellar]);
    else
        selSystem = shipData[0].curSystem;
}

/* space: back to the current system, selected; the target stays */
void MapDialog::CenterOnCurrent()
{
    PlaySound(beepSnd[4], 1, gSoundVolume, gSoundVolume);
    mapScroll.h = systemData[shipData[0].curSystem].pos.h;
    mapScroll.v = systemData[shipData[0].curSystem].pos.v;
    selSystem = shipData[0].curSystem;
    InvalDialogItem(mapDialog, kMapInfoItem);
    InvalDialogItem(mapDialog, kMapRouteItem);
    InvalDialogItem(mapDialog, kMapPictItem);
    if (settings.showMapBorders != 0)
        RecalcAllMapInfluence(&box);
}

/* an arrow key: the scroll moves in galaxy units whatever the zoom */
void MapDialog::Scroll(short dh, short dv)
{
    // BUG (all versions): the scroll is unbounded and wraps around the short
    mapScroll.h += dh;
    mapScroll.v += dv;
    InvalDialogItem(mapDialog, kMapPictItem);
    if (settings.showMapBorders != 0)
        RecalcAllMapInfluence(&box);
}

/* the whole dialog put together (partial: only the map, on the load page, without borders) */
void MapDialog::Draw()
{
    UI::Painter load(UI::Surface::Load());
    UI::Painter work{UI::Surface(View::UIWork())};
    UI::Painter back{UI::Surface(View::UIBack())};
    UI::Painter &map = partialMapDialogUpdate != 0 ? load : work;

    load.Fill(*GetDialogPortRect(mapDialog), UI::kBlack);
    if (partialMapDialogUpdate == 0 && mapBackgroundPic != NULL)
        load.Picture(mapBackgroundPic, *GetDialogPortRect(mapDialog));
    if (partialMapDialogUpdate == 0) {
        UpdateZoomFlags();
        MapButtons().Draw(load, -1);
    }
    /* fetched here: the first draw comes before Run stores box */
    Handle item;
    short itemType;
    Rect box;
    GetDialogItem(mapDialog, kMapPictItem, &itemType, &item, &box);
    map.Fill(box, UI::kBlack);
    if (partialMapDialogUpdate == 0 && settings.showMapBorders != 0)
        DrawMapInfluence(work, box);
    MapPainter painter(map, box);
    painter.Nebulae(back, partialMapDialogUpdate != 0);
    painter.Map();
    painter.Selection(selSystem);
    painter.Names();
    if (partialMapDialogUpdate != 0) {
        LoadPageToDialog(mapDialog, box);
        return;
    }
    load.Copy(UI::Surface(View::UIWork()), box, box);
    MapInfoPanel(load).Draw();
    MapButtons().Draw(load, -1);
    LoadPageToDialog(mapDialog);
}

} // namespace

void DoSystemMap(void)
{
    MapDialog().Run();
}

void MapDialogUpdate(void)
{
    MapDialog::Draw();
}
