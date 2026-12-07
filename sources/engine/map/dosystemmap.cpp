/* dosystemmap.cpp -- the galaxy map dialog: its input, selection, route edit and redraw */

#include <math.h>
#include <algorithm>
#include "ships.h"
#include "game.h"
#include "player.h"
#include "render.h"
#include "sound.h"
#include "stellar.h"
#include "gamedialog.h"
#include "buttons.h"
#include "painter.h"
#include "textlayout.h"
#include "hyperroute.h"
#include "mapborders.h"
#include "mapdialog.h"
#include "mapinfopanel.h"
#include "mappainter.h"
#include "screen.h"

double mapZoom = 0.5625;
double floatingMapZoom = 0.5625;

constexpr short kMapDlogID = 2000;
constexpr short kMapPictID = 0x213d;
constexpr short kNebulaPictBase = 0x251c;

/* an arrow key's scroll, in galaxy units */
constexpr short kArrowScroll = 10;
/* a system's click rect around its anchor: -10..+9 */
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
    static void Update();

private:
    void Hit(short itemHit) override;
    static Boolean Filter(DialogPtr dlg, const DialogEvent &event, short *itemHit);
    static void UpdateZoomFlags();
    void Finish(short savedStellar, unsigned char savedShow);
    void RevealGateDestinations();
    void Draw();
    void DrawMap(UI::Painter &load);
    void SetScroll(double h, double v);
    void BuildBorders();

    bool Key(const DialogEvent &event, short *itemHit);
    void TabGate(const DialogEvent &event);
    void TabLink(const DialogEvent &event);
    void CenterOnCurrent();
    void Scroll(short dh, short dv);

    void ToggleBorders();
    void Zoom(bool out);
    void ClearRoute();
    void ClickMap();
    short Pick(DevicePoint mouse, bool *gateDest);
    void EditRoute(short sys);
    void Target(short sys, bool gateDest);
    void Drag();

    static MapDialog *current;

    Rect box = {};      /* the map picture item's rect */
    MapView view;
    MapBorders borders;
    /* the galaxy point in the box's middle, finer than mapScroll holds it */
    double scrollH = 0;
    double scrollV = 0;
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
    dialog.Open(kMapDlogID, Update, Filter, &mapDialog);
    if (!dialog.IsOpen()) {
        current = previous;
        return;
    }
    Picture nebulae[kMaxNebulae][kNebulaSizes];
    Picture backdrop(mapBackgroundPic);
    unsigned char savedShow = settings.showMapBorders;
    short savedStellar = shipData->targetStellar;
    if (mapZoom <= 0.0)
        mapZoom = 1.0;
    showClearRouteButton = 0;
    if (hypergateMapMode == 0 && hyperRoute.HasJumps())
        showClearRouteButton = 1;
    for (short i = 0; i < kMaxNebulae; i++) {
        if (nebulaData[i].loaded != 0 && nebulaData[i].explored != 0) {
            for (short j = 0; j < kNebulaSizes; j++) {
                nebulae[i][j].Bind(nebulaPic[i][j]);
                nebulae[i][j].Load(kNebulaPictBase + i * kNebulaSizes + j);
            }
        }
    }
    RecalcMissionSystsForMap();
    /* the targeted link's system, else (landed, none, or hidden) the current one */
    selSystem = onPlanet == 0 ? TargetedLinkSystem() : -1;
    if (selSystem == -1)
        selSystem = shipData->curSystem;
    backdrop.Load(kMapPictID);
    FlushEvents(everyEvent - diskMask, 0);
    short itemType;
    Handle item;
    GetDialogItem(mapDialog, kMapPictItem, &itemType, &item, &box);
    view = MapView(box, loadPort.port->pix, mapZoom);
    SetScroll(mapScroll.h, mapScroll.v);
    RevealGateDestinations();
    BuildBorders();
    RedrawDialog(mapDialog);
    Update();
    Loop();
    short halfW = (GetDialogPortRect(mapDialog)->right - GetDialogPortRect(mapDialog)->left) / 2;
    short halfH = (GetDialogPortRect(mapDialog)->bottom - GetDialogPortRect(mapDialog)->top) / 2;
    while (KeyCheck(keyPrefs.map))
        BusyIdle();
    dialog.Close();
    current = previous;
    borders.Drop();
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
        // BUG (all versions): the route's next jump replaces any target picked in the map
        if (hypergateMapMode == 0)
            hyperRoute.Cue();
    }
    if (portDialog == NULL && playerIsLanded == 0
        && settings.showMapBorders != savedShow)
        SavePrefs();
}

/* hypergate mode: the gate's destinations become known before the map is first drawn */
void MapDialog::RevealGateDestinations()
{
    short dests[kSpobHyperLinks];
    short count = GateDestinations(dests);

    for (short k = 0; k < count; k++)
        systemData[dests[k]].known = 1;
}

/* the map scrolled there; mapScroll gets it cut to whole units */
void MapDialog::SetScroll(double h, double v)
{
    mapScroll.h = TextLayout::ClampShort(h);
    mapScroll.v = TextLayout::ClampShort(v);
    /* a scroll past mapScroll's range stops at its end */
    scrollH = fabs(h - mapScroll.h) < 1 ? h : mapScroll.h;
    scrollV = fabs(v - mapScroll.v) < 1 ? v : mapScroll.v;
    view.SetScroll(scrollH, scrollV);
}

/* the borders rebuilt for the zoom while shown, else dropped; a scroll needs no rebuild */
void MapDialog::BuildBorders()
{
    if (settings.showMapBorders != 0)
        borders.Build(mapZoom, view.ScaleX());
    else
        borders.Drop();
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
        Zoom(true);
    if (itemHit == kMapZoomInItem && canZoomIn != 0)
        Zoom(false);
    if (itemHit == kMapClearRouteItem)
        ClearRoute();
    if (itemHit == kMapSearchItem && DoSystemSearch())
        SetScroll(mapScroll.h, mapScroll.v);
    if (itemHit == kMapPictItem)
        ClickMap();
}

void MapDialog::ToggleBorders()
{
    settings.showMapBorders = (settings.showMapBorders == 0);
    InvalDialogItem(mapDialog, kMapBordersItem);
    InvalDialogItem(mapDialog, kMapPictItem);
    BuildBorders();
}

void MapDialog::Zoom(bool out)
{
    mapZoom = out ? mapZoom / kMapZoomStep : mapZoom * kMapZoomStep;
    InvalDialogItem(mapDialog, kMapInfoItem);
    InvalDialogItem(mapDialog, kMapPictItem);
    InvalDialogItem(mapDialog, kMapZoomOutItem);
    InvalDialogItem(mapDialog, kMapZoomInItem);
    InvalDialogItem(mapDialog, kMapRouteItem);
    view = MapView(box, loadPort.port->pix, mapZoom);
    view.SetScroll(scrollH, scrollV);
    BuildBorders();
}

/* Clear Route: redrawn at once; the target is dropped (landed: kept), its kind is kept */
void MapDialog::ClearRoute()
{
    hyperRoute.Clear();
    showClearRouteButton = 0;
    InvalDialogItem(mapDialog, kMapPictItem);
    InvalDialogItem(mapDialog, kMapRouteItem);
    InvalDialogItem(mapDialog, kMapClearRouteItem);
    Update();
    if (portDialog == NULL || playerIsLanded == 0)  /* landed: the target is the planet, restored on close */
        shipData->targetStellar = -1;
    statusRedraw[kRedrawNav] = 1;
    DrawStatus();
}

/* a click in the map: a system is selected (shift: the route edited), empty space drags the map */
void MapDialog::ClickMap()
{
    DevicePoint mouse;
    bool gateDest = false;

    /* the dialog, the load page the map is drawn on and the view share device pixels */
    PortDeviceMouse(mapDialog->bounds.left, mapDialog->bounds.top, &mouse.x, &mouse.y);
    short sys = Pick(mouse, &gateDest);
    if (sys != -1)
        sys = FindActiveCoLocatedSystem(sys);
    if (sys == -1) {
        Drag();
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
short MapDialog::Pick(DevicePoint mouse, bool *gateDest)
{
    /* a system's click rect lies around its anchor, in the view's device pixels */
    int slopH = view.OffsetX(kPickSlop);
    int slopV = view.OffsetY(kPickSlop);

    for (short sys = 0; sys < kMaxSystems; sys++) {
        if (systemData[sys].loaded == 0)
            continue;
        DevicePoint at = view.At(systemData[sys].pos);
        if (mouse.x < at.x - slopH || mouse.x >= at.x + slopH || mouse.y < at.y - slopV || mouse.y >= at.y + slopV)
            continue;
        bool inRoute = false;
        for (short k = 0; k < kMissionSystMax; k++) {
            if (sys == missionSyst[k] && missionSyst[k] != -1) {
                inRoute = true;
                break;
            }
        }
        bool selected = greenMissionSyst == sys;
        *gateDest = IsGateDestination(sys);
        if (hypergateMapMode != 0 && !*gateDest
            && sys != shipData->curSystem)
            continue;
        if (systemData[sys].known != 0)
            return sys;
        if (inRoute || selected || *gateDest)
            return sys;

        /* an unknown system: only a link of the current system, or with shift of the route's end */
        short prev;
        if (!ShiftDown() || !hyperRoute.HasJumps()) {
            prev = shipData->curSystem;
        } else {
            prev = hyperRoute.Last();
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

/* shift-click: the route edited, a beep when full; when sys was appended or the route changed, sys is selected and
   Clear Route lit while jumps are left */
void MapDialog::EditRoute(short sys)
{
    short before = hyperRoute.Count();
    RouteEdit edit = hyperRoute.Edit(sys);
    if (edit == RouteEdit::Full)
        PlaySound(beepSnd[3], 1, gSoundVolume, gSoundVolume);
    /* anything but an append only cuts the route */
    if (edit != RouteEdit::Appended && hyperRoute.Count() == before)
        return;
    showClearRouteButton = hyperRoute.HasJumps() ? 1 : 0;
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

/* drags the map while the button is down, by the mouse's device pixels; only the map is redrawn until it ends, once
   per shown frame and only when the mouse moved */
void MapDialog::Drag()
{
    if (!StillDown())
        return;
    int32_t anchorH;
    int32_t anchorV;
    MouseReadPosition(&anchorH, &anchorV);
    DevicePoint start = view.Origin();
    int32_t lastH = anchorH;
    int32_t lastV = anchorV;
    while (StillDown()) {
        BusyIdle();
        if (Screen::FrameWaiting())
            continue;
        int32_t h;
        int32_t v;
        MouseReadPosition(&h, &v);
        if (h != lastH || v != lastV) {
            view.SetOrigin({ start.x + (h - anchorH), start.y + (v - anchorV) });
            SetScroll(view.ScrollH(), view.ScrollV());
            {
                UI::Painter load(UI::Surface::Load());
                DrawMap(load);
            }
            LoadPageToDialog(mapDialog, box);
            nv_UpdateDialogWindow(0);
            lastH = h;
            lastV = v;
        }
    }
    MouseFlushWheel();      /* no zoom from notches turned during the drag */
    /* where the button came up: a move not drawn yet still counts */
    int32_t h;
    int32_t v;
    MouseReadPosition(&h, &v);
    if (h != lastH || v != lastV) {
        view.SetOrigin({ start.x + (h - anchorH), start.y + (v - anchorV) });
        SetScroll(view.ScrollH(), view.ScrollV());
    }
    DevicePoint end = view.Origin();
    if (end.x != start.x || end.y != start.y)
        Update();
}

/* which zoom buttons are lit */
void MapDialog::UpdateZoomFlags()
{
    canZoomIn = mapZoom > kMapZoomInLimit ? 1 : 0;
    canZoomOut = mapZoom < kMapZoomOutLimit ? 1 : 0;
}

/* keys, clicks outside the map (the buttons, after a full redraw) and the wheel */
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
        Update();
        return ButtonItemHit(MapButtons().Track(pt), kMapSlotItems, itemHit);
    }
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
    const KeyPress &key = event.press;

    if (key.IsReturn() || key.Is(Key::Escape)) {
        *itemHit = kItemAccept;
        return true;
    } else if ((key.Is(Key::Tab) || key.Shortcut('\\')) && onPlanet == 0) {
        if (hypergateMapMode != 0)
            TabGate(event);
        else
            TabLink(event);
    } else if (key.Shortcut('c')) {
        /* as the button: nothing while it is unlit (no jumps, or hypergate mode) */
        if (showClearRouteButton == 0)
            return true;
        *itemHit = kMapClearRouteItem;
        return true;
    } else if (key.Shortcut('b')) {
        *itemHit = kMapBordersItem;
        return true;
    } else if (key.Shortcut(' ')) {
        CenterOnCurrent();
    } else if (key.Shortcut('-')) {
        *itemHit = kMapZoomOutItem;
        return true;
    } else if (key.Shortcut('+') || key.Shortcut('=')) {
        *itemHit = kMapZoomInItem;
        return true;
    } else if (key.Is(Key::Left)) {
        Scroll(-kArrowScroll, 0);
    } else if (key.Is(Key::Right)) {
        Scroll(kArrowScroll, 0);
    } else if (key.Is(Key::Up)) {
        Scroll(0, -kArrowScroll);
    } else if (key.Is(Key::Down)) {
        Scroll(0, kArrowScroll);
    } else if (key.Shortcut('f') || key.Shortcut('s')) {
        *itemHit = kMapSearchItem;
        return true;
    } else if (key.IsBinding(keyPrefs.map)) {
        /* the map key ends the map only when no key above matched */
        *itemHit = kItemAccept;
        return true;
    }
    return false;
}

/* Tab in hypergate mode: the next gate destination (shift: the previous) targeted and selected; from a system
   that is none of them, the first */
void MapDialog::TabGate(const DialogEvent &event)
{
    short list[kSpobHyperLinks];
    short n = GateDestinations(list);

    if (n <= 0)
        return;
    short cur = (short)(std::find(list, list + n, selSystem) - list);
    if (cur == n)
        cur = 0;
    else if ((event.press.mods & kModShift) != 0)
        cur = (cur + n - 1) % n;
    else
        cur = (cur + 1) % n;
    shipData[0].navTargetKind = kNavTargetGate;
    shipData[0].targetStellar = list[cur];
    selSystem = list[cur];
    InvalDialogItem(mapDialog, kMapInfoItem);
    InvalDialogItem(mapDialog, kMapPictItem);
    InvalDialogItem(mapDialog, kMapRouteItem);
}

/* Tab: the next shown link of the current system (shift: the previous) targeted, its system selected; with no link
   targeted, the first (shift: the last) */
void MapDialog::TabLink(const DialogEvent &event)
{
    short from = shipData->navTargetKind == kNavTargetLink ? shipData->targetStellar : -1;
    short next = NextShownLink(shipData->curSystem, from, (event.press.mods & kModShift) != 0);

    shipData->navTargetKind = kNavTargetLink;
    shipData->targetStellar = next;
    statusRedraw[kRedrawNav] = 1;
    InvalDialogItem(mapDialog, kMapInfoItem);
    InvalDialogItem(mapDialog, kMapPictItem);
    InvalDialogItem(mapDialog, kMapRouteItem);
    DrawStatus();
    selSystem = TargetedLinkSystem();
    if (selSystem == -1)
        selSystem = shipData->curSystem;
}

/* space: back to the current system, selected; the target stays */
void MapDialog::CenterOnCurrent()
{
    PlaySound(beepSnd[4], 1, gSoundVolume, gSoundVolume);
    SetScroll(systemData[shipData[0].curSystem].pos.h, systemData[shipData[0].curSystem].pos.v);
    selSystem = shipData[0].curSystem;
    InvalDialogItem(mapDialog, kMapInfoItem);
    InvalDialogItem(mapDialog, kMapRouteItem);
    InvalDialogItem(mapDialog, kMapPictItem);
}

/* an arrow key: the scroll moves in galaxy units whatever the zoom */
void MapDialog::Scroll(short dh, short dv)
{
    SetScroll(scrollH + dh, scrollV + dv);
    InvalDialogItem(mapDialog, kMapPictItem);
}

/* redraws the open map, if one is open */
void MapDialog::Update()
{
    if (current != nullptr)
        current->Draw();
}

/* the whole dialog put together on the load page: backdrop, buttons, the map, the panels */
void MapDialog::Draw()
{
    UI::Painter load(UI::Surface::Load());

    load.Fill(*GetDialogPortRect(mapDialog), UI::kBlack);
    if (mapBackgroundPic != NULL)
        load.Picture(mapBackgroundPic, *GetDialogPortRect(mapDialog));
    UpdateZoomFlags();
    DrawMap(load);
    MapInfoPanel(load).Draw();
    MapButtons().Draw(load, -1);
    LoadPageToDialog(mapDialog);
}

/* the map kept to its box: borders, nebulae, the map, the selection's brackets, the names over them */
void MapDialog::DrawMap(UI::Painter &load)
{
    UI::Painter::Clip clip(load, box);
    MapPainter painter(load, view);

    load.Fill(box, UI::kBlack);
    if (settings.showMapBorders != 0)
        borders.Draw(load, view);
    painter.Nebulae();
    painter.Map();
    painter.Selection(selSystem);
    painter.Names();
}

} // namespace

void DoSystemMap(void)
{
    MapDialog().Run();
}
