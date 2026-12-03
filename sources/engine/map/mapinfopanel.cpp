/* mapinfopanel.cpp -- the map dialog's text panels: the selected system and the route */

#include "game.h"
#include "gameutil.h"
#include "player.h"
#include "render.h"
#include "stellar.h"
#include "gamedialog.h"
#include "space.h"
#include "text.h"
#include "painter.h"
#include "mapdialog.h"
#include "mapinfopanel.h"

/* STR# kGameStrList entries of the panels */
enum : short {
    kStrPriceLevels = 0xc9,         /* Low, Med, High */
    kStrDisasters = 0xcc,           /* Higher, Lower */
    kStrGateHint = 0x134,           /* - Please select a hypergate destination - */
    kStrPorts = 0x135,
    kStrUnknown = 0x136,
    kStrHazards = 0x137,
    kStrGravityShear = 0x138,
    kStrAsteroidSparse = 0x139,     /* then moderate, dense */
    kStrAsteroidField = 0x13c,
    kStrInterferenceLight = 0x13d,  /* then moderate, heavy */
    kStrInterference = 0x140,
    kStrMurkReduced = 0x141,        /* then severely, greatly reduced */
    kStrVisibility = 0x144,
    kStrGovernment = 0x145,
    kStrLegalStatus = 0x146,
    kStrGoodsTraded = 0x147,
    kStrServices = 0x148,
    kStrFirstService = 0x149,       /* Trading, Outfitting, Shipyard */
    kStrNoServices = 0x14c,
    kStrIndependent = 0x14d,
    kStrUninhabited = 0x14e,
    kStrNone = 0x14f,
    kStrCurrentSystem = 0x151,
    kStrSelectedSystem = 0x152,
    kStrDestination = 0x153,
    kStrGateDestination = 0x154,
};

/* offsets from the panel items' top left */
constexpr short kLabelLeft = 10;
constexpr short kValueLeft = 0xf;
constexpr short kLineHeight = 0xc;
/* the system panel: Ports, its wrap line, then Navigation Hazards and the date */
constexpr short kFirstLine = 0xc;
constexpr short kSecondLine = 0x18;
constexpr short kThirdLine = 0x24;
constexpr short kPortsLeft = 0x2d;
constexpr short kHazardsLeft = 0x6e;
constexpr short kPortsWrapMargin = 0x14;     /* off the route panel's right */
constexpr short kDateMargin = 5;
/* the route panel's lines */
constexpr short kNameLine = 0x1a;
constexpr short kGovernmentLabel = 0x4b;
constexpr short kGovernmentLine = 0x58;
constexpr short kLegalLabel = 0x77;
constexpr short kLegalLine = 0x84;
constexpr short kGoodsLabel = 0x9b;
constexpr short kGoodsLine = 0xa8;
constexpr short kGoodsHeight = 0x48;         /* room for Goods Traded above Services: six lines */
constexpr short kServicesLabel = 0xfa;
constexpr short kServicesLine = 0x107;
constexpr short kNoServicesLine = 0x106;
/* price levels after a good: wrapped when past the panel's right less the margin, indented on the next line */
constexpr short kPriceMargin = 5;
constexpr short kPriceIndent = 0x19;
constexpr short kPriceLevelCount = 3;
/* hazard levels: the last value of the first two words */
constexpr short kInterferenceLight = 0x21;
constexpr short kInterferenceModerate = 0x42;
constexpr short kMurkReduced = 0x1e;
constexpr short kMurkSeverely = 0x3c;
constexpr short kAsteroidsSparse = 3;
constexpr short kAsteroidsModerate = 6;
constexpr short kCommodities = 6;
constexpr short kServiceKinds = 3;

namespace {

/* labels light grey */
UI::TextSpec Light()
{
    return { UI::Style::Small, rgbLightGrey };
}

/* values white */
UI::TextSpec White()
{
    return { UI::Style::Small, UI::kWhite };
}

/* a good's price levels shown (kDemandLow/Medium/High, or-ed) and those under an active disaster */
struct PriceLevels {
    short shown;
    short raised;
    short lowered;
};

void DrawPiece(UI::Painter &load, const std::string &text, const RGBColor &color)
{
    load.Text(text, { UI::Style::Small, color });
}

/* a good's levels after its name, wrapped and indented if too wide; disasters add Higher/Lower; the extra height */
short DrawPriceLevels(UI::Painter &load, const PriceLevels &levels, const Rect &panel, short h, short v)
{
    static const short kLevels[kPriceLevelCount] = { kDemandLow, kDemandMedium, kDemandHigh };

    if (levels.shown == 0)
        return 0;
    std::string names[kPriceLevelCount];
    std::string higher = IndString(kGameStrList, kStrDisasters);
    std::string lower = IndString(kGameStrList, kStrDisasters + 1);
    std::string text = " (";
    for (short i = 0; i < kPriceLevelCount; i++) {
        if ((levels.shown & kLevels[i]) != 0) {
            names[i] = IndString(kGameStrList, kStrPriceLevels + i);
            if (text.size() > 2)
                text += ", ";
            text += names[i];
            bool up = (levels.raised & kLevels[i]) != 0;
            bool down = (levels.lowered & kLevels[i]) != 0;
            if (up || down)
                text += ": ";
            if (up)
                text += higher;
            if (up && down)
                text += "/";
            if (down)
                text += lower;
        }
    }
    text += ")";
    const char *open = " (";
    short extra = 0;
    if (h + load.Measure(text, UI::Style::Small) > panel.right - kPriceMargin) {
        open = "(";
        h = panel.left + kPriceIndent;
        v += kLineHeight;
        extra = kLineHeight;
    }
    load.Pen(h, v);
    DrawPiece(load, open, rgbLightGrey);
    bool first = true;
    for (short i = 0; i < kPriceLevelCount; i++) {
        if (names[i].empty())
            continue;
        if (!first)
            DrawPiece(load, ", ", rgbLightGrey);
        first = false;
        DrawPiece(load, names[i], rgbLightGrey);
        bool up = (levels.raised & kLevels[i]) != 0;
        bool down = (levels.lowered & kLevels[i]) != 0;
        if (up || down)
            DrawPiece(load, ": ", rgbLightGrey);
        if (up)
            DrawPiece(load, higher, betterRGB);
        if (up && down)
            DrawPiece(load, "/", rgbLightGrey);
        if (down)
            DrawPiece(load, lower, worseRGB);
    }
    DrawPiece(load, ")", rgbLightGrey);
    return extra;
}

/* one line of Goods Traded: the name and its price levels; the height used */
short DrawGoodsLine(UI::Painter &load, const std::string &name, const PriceLevels &levels, const Rect &panel, short v)
{
    load.Text(panel.left + kValueLeft, v, name, { UI::Style::Small, UI::kWhite });
    if (levels.shown == 0)
        return kLineHeight;
    return kLineHeight + DrawPriceLevels(load, levels, panel,
                                         panel.left + kValueLeft + load.Measure(UpToNul(name), UI::Style::Small), v);
}

/* a commodity's levels as the preferences show them on the map */
PriceLevels CommodityLevels(short sys, short commodity)
{
    PriceLevels levels = { 0, 0, 0 };

    if (settings.mapPrices != 0) {
        levels.shown = SystemPriceLevels(sys, commodity);
        if (settings.mapDisasters != 0)
            SystemDisasterLevels(sys, commodity, &levels.raised, &levels.lowered);
    }
    return levels;
}

/* a nav stellar that counts as a port: inhabited and landable */
bool IsPort(short stellar)
{
    return stellar != -1
        && (stellarData[stellar].flags & kSpobUninhabited) == 0
        && StellarIsLandable(&stellarData[stellar]) != 0;
}

} // namespace

/* draws the selected system's panel and the route panel */
void MapInfoPanel::Draw()
{
    Handle item;
    short itemType;
    Rect info;
    Rect route;

    GetDialogItem(mapDialog, kMapInfoItem, &itemType, &item, &info);
    GetDialogItem(mapDialog, kMapRouteItem, &itemType, &item, &route);
    load.Line(route.left + 1, info.top, route.right - 2, info.top, UI::kBlack);
    short sel = selSystem;
    if (hypergateMapMode != 0
        && (selSystem == shipData->curSystem
            || selSystem == -1)) {
        GateHint(info);
    } else {
        Ports(sel, info, route);
        Hazards(sel, info);
    }
    Date(info);
    load.Line(route.left + 1, route.bottom - 1, route.right - 2, route.bottom - 1, UI::kBlack);
    RouteStatus(route);
    SystemFacts(sel, route);
}

/* hypergate mode with nothing chosen: the hint */
void MapInfoPanel::GateHint(const Rect &info)
{
    std::string text = IndString(kGameStrList, kStrGateHint);

    // BUG (all versions): box.left + box.right / 2 is not the box's middle; the text sits right of it
    load.Text(info.left + info.right / 2 - load.Measure(text, UI::Style::Small) / 2, info.top + kSecondLine, text,
              Light());
}

/* the system's ports, comma separated */
void MapInfoPanel::Ports(short sel, const Rect &info, const Rect &route)
{
    load.Text(info.left + kLabelLeft, info.top + kFirstLine, IndStringRaw(kGameStrList, kStrPorts), Light());
    load.Pen(info.left + kPortsLeft, info.top + kFirstLine);
    // BUG (all versions): a targeted link hidden since makes sel -1 on open, reading systemData[-1]
    if (systemData[sel].exploreLevel <= 0) {
        UnknownOrId(sel);
        return;
    }
    short count = 0;
    for (short i = 0; i < kNavSlots; i++) {
        if (IsPort(systemData[sel].navDefault[i]))
            count++;
    }
    if (count == 0) {
        load.Text(IndStringRaw(kGameStrList, kStrNone), White());
        return;
    }
    short drawn = 0;
    short xoff = 0;
    for (short i = 0; i < kNavSlots; i++) {
        if (!IsPort(systemData[sel].navDefault[i]))
            continue;
        std::string text = SpobName(systemData[sel].navDefault[i]);
        short sw = load.Measure(text, UI::Style::Small);
        // BUG (all versions): every wrap goes to the second line, so a third line overdraws it
        if (info.left + kPortsLeft + sw + xoff > route.right - kPortsWrapMargin) {
            load.Pen(info.left + kPortsLeft, info.top + kSecondLine);
            xoff = 0;
        } else {
            xoff += sw;
        }
        load.Text(text, White());
        drawn++;
        if (count > drawn) {
            load.Text(", ", White());
            xoff += load.Measure(", ", UI::Style::Small);
        }
    }
}

/* the Navigation Hazards line */
void MapInfoPanel::Hazards(short sel, const Rect &info)
{
    load.Text(info.left + kLabelLeft, info.top + kThirdLine, IndStringRaw(kGameStrList, kStrHazards), Light());
    load.Pen(info.left + kHazardsLeft, info.top + kThirdLine);
    if (systemData[sel].exploreLevel > 0)
        load.Text(HazardsText(sel), White());
    else
        UnknownOrId(sel);
}

/* gravity shear, asteroids, interference and murk, capitalised; None without any */
std::string MapInfoPanel::HazardsText(short sel)
{
    const SystRecord &sys = systemData[sel];
    std::string line;

    for (short j = 0; j < kNavSlots; j++) {
        if (sys.navDefault[j] != -1
            && stellarData[sys.navDefault[j]].gravity != 0) {
            line += IndString(kGameStrList, kStrGravityShear);
            if (sys.asteroidCount > 0
                || sys.interference > 0
                || sys.murk > 0)
                line += ", ";
            break;
        }
    }
    if (sys.asteroidCount > 0) {
        short roids = AsteroidReferenceCount(sys.asteroidCount);

        if (roids <= kAsteroidsSparse)
            line += IndString(kGameStrList, kStrAsteroidSparse);
        else if (roids <= kAsteroidsModerate)
            line += IndString(kGameStrList, kStrAsteroidSparse + 1);
        else
            line += IndString(kGameStrList, kStrAsteroidSparse + 2);
        line += " ";
        line += IndString(kGameStrList, kStrAsteroidField);
        if (sys.interference > 0
            || sys.murk > 0)
            line += ", ";
    }
    if (sys.interference > 0) {
        if (sys.interference <= kInterferenceLight)
            line += IndString(kGameStrList, kStrInterferenceLight);
        else if (sys.interference <= kInterferenceModerate)
            line += IndString(kGameStrList, kStrInterferenceLight + 1);
        else
            line += IndString(kGameStrList, kStrInterferenceLight + 2);
        line += " ";
        line += IndString(kGameStrList, kStrInterference);
        if (sys.murk > 0)
            line += ", ";
    }
    if (sys.murk > 0) {
        if (sys.murk <= kMurkReduced)
            line += IndString(kGameStrList, kStrMurkReduced);
        else if (sys.murk <= kMurkSeverely)
            line += IndString(kGameStrList, kStrMurkReduced + 1);
        else
            line += IndString(kGameStrList, kStrMurkReduced + 2);
        line += " ";
        line += IndString(kGameStrList, kStrVisibility);
    }
    if (line.empty())
        line = IndString(kGameStrList, kStrNone);
    if (!line.empty())
        line[0] = (char)toupper((unsigned char)line[0]);
    return line;
}

/* the game date right-aligned on the third line; cheats: the zoom */
void MapInfoPanel::Date(const Rect &info)
{
    std::string line;

    if (cheatsActive != 0)
        line = NumText(1.0 / mapZoom * 1000.0);
    else
        line = DateMedText(gameTime);
    load.Text(info.right - load.Measure(line, UI::Style::Small) - kDateMargin, info.top + kThirdLine, line,
              { UI::Style::Small, rgbDarkGrey });
}

/* Current, Selected, Destination or Hypergate Destination System */
void MapInfoPanel::RouteStatus(const Rect &route)
{
    load.Pen(route.left + kLabelLeft, route.top + kFirstLine);
    if (shipData->navTargetKind == kNavTargetLink) {
        /* a set target shows Destination whatever is selected */
        if (shipData->targetStellar != -1)
            load.Text(IndStringRaw(kGameStrList, kStrDestination), Light());
        else if (selSystem == shipData->curSystem)
            load.Text(IndStringRaw(kGameStrList, kStrCurrentSystem), Light());
        else
            load.Text(IndStringRaw(kGameStrList, kStrSelectedSystem), Light());
        return;
    }
    bool linked = false;
    if (hypergateMapMode != 0 && hypergateMapModeStellar >= 0
        && hypergateMapModeStellar < kMaxStellars) {
        for (short j = 0; j < kSpobHyperLinks; j++) {
            if (stellarData[hypergateMapModeStellar].hyperLinks[j] != -1
                && GateDestSystem(j) == selSystem) {
                linked = true;
                break;
            }
        }
    }
    if (selSystem == shipData->curSystem)
        load.Text(IndStringRaw(kGameStrList, kStrCurrentSystem), Light());
    else if (linked)
        load.Text(IndStringRaw(kGameStrList, kStrGateDestination), Light());
    else
        load.Text(IndStringRaw(kGameStrList, kStrSelectedSystem), Light());
}

/* the name, then government, legal status, goods and services of an inhabited system */
void MapInfoPanel::SystemFacts(short sel, const Rect &route)
{
    load.Pen(route.left + kValueLeft, route.top + kNameLine);
    // BUG (all versions): sel can be -1 here, reading systemData[-1]
    if (systemData[sel].exploreLevel <= 0) {
        UnknownOrId(sel);
        return;
    }
    if (cheatsActive != 0)
        load.Text(NumText(sel + kFirstResourceID), White());
    else
        load.Text(SystName(sel), White());
    if (SystemIsInhabited(sel) == 0) {
        load.Text(route.left + kLabelLeft, route.top + kGovernmentLabel, IndStringRaw(kGameStrList, kStrUninhabited),
                  White());
        return;
    }
    Government(sel, route);
    LegalStatus(sel, route);
    short goodsExtra = Goods(sel, route);
    Services(sel, route, goodsExtra);
}

/* Government: its name, Independent, or its ID under cheats */
void MapInfoPanel::Government(short sel, const Rect &route)
{
    load.Text(route.left + kLabelLeft, route.top + kGovernmentLabel, IndStringRaw(kGameStrList, kStrGovernment),
              Light());
    load.Pen(route.left + kValueLeft, route.top + kGovernmentLine);
    short govt = systemData[sel].govt;
    if (govt == -1) {
        load.Text(IndStringRaw(kGameStrList, kStrIndependent), White());
    } else if (cheatsActive != 0) {
        load.Text("ID ", White());
        load.Text(NumText(govt + kFirstResourceID), White());
    } else {
        load.Text(GovtName(govt), White());
    }
}

/* Legal Status: its text, or the raw record under cheats */
void MapInfoPanel::LegalStatus(short sel, const Rect &route)
{
    load.Text(route.left + kLabelLeft, route.top + kLegalLabel, IndStringRaw(kGameStrList, kStrLegalStatus), Light());
    load.Pen(route.left + kValueLeft, route.top + kLegalLine);
    if (cheatsActive != 0)
        load.Text(NumText(playerRecord[sel]), White());
    else
        load.Text(LegalStatusText(sel), White());
}

/* Goods Traded: commodities and special goods with price levels; the height past the goods' room */
short MapInfoPanel::Goods(short sel, const Rect &route)
{
    load.Text(route.left + kLabelLeft, route.top + kGoodsLabel, IndStringRaw(kGameStrList, kStrGoodsTraded), Light());
    if (systemData[sel].exploreLevel < 2) {
        load.Text(route.left + kValueLeft, route.top + kGoodsLine, IndStringRaw(kGameStrList, kStrUnknown), White());
        return 0;
    }
    short xoff = 0;
    for (short k = 0; k < kCommodities; k++) {
        if (SystemTradesGoods(sel, k) != 0)
            xoff += DrawGoodsLine(load, cargoName[k], CommodityLevels(sel, k), route,
                                  route.top + kGoodsLine + xoff);
    }
    if (settings.mapSpecialGoods != 0) {
        short junkLevels[kMaxJunks];
        SystemJunkLevels(sel, junkLevels);
        for (short k = 0; k < kMaxJunks; k++) {
            PriceLevels levels = { settings.mapPrices != 0 ? junkLevels[k] : (short)0, 0, 0 };

            if (junkLevels[k] != 0)
                xoff += DrawGoodsLine(load, JunkName(k), levels, route, route.top + kGoodsLine + xoff);
        }
    }
    if (xoff == 0)
        load.Text(route.left + kValueLeft, route.top + kGoodsLine, IndStringRaw(kGameStrList, kStrNone), White());
    return xoff > kGoodsHeight ? xoff - kGoodsHeight : 0;
}

/* Services, one per line below the goods */
void MapInfoPanel::Services(short sel, const Rect &route, short goodsExtra)
{
    load.Text(route.left + kLabelLeft, route.top + kServicesLabel + goodsExtra, IndStringRaw(kGameStrList, kStrServices),
              Light());
    short count = 0;
    for (short n = 0; n < kServiceKinds; n++) {
        if (SystemHasService(sel, n) != 0)
            count++;
    }
    if (count > 0) {
        if (systemData[sel].exploreLevel < 2) {
            load.Text(route.left + kValueLeft, route.top + kServicesLine + goodsExtra,
                      IndStringRaw(kGameStrList, kStrUnknown), White());
            return;
        }
        short xoff = 0;
        for (short j = 0; j < kServiceKinds; j++) {
            if (SystemHasService(sel, j) != 0) {
                load.Text(route.left + kValueLeft, route.top + kServicesLine + goodsExtra + xoff,
                          IndStringRaw(kGameStrList, j + kStrFirstService), White());
                xoff += kLineHeight;
            }
        }
        return;
    }
    // BUG (all versions): None Available and <Unknown> sit 1 px above where the services start
    if (systemData[sel].exploreLevel >= 2)
        load.Text(route.left + kValueLeft, route.top + kNoServicesLine + goodsExtra,
                  IndStringRaw(kGameStrList, kStrNoServices), White());
    else if (systemData[sel].exploreLevel >= 1)
        load.Text(route.left + kValueLeft, route.top + kNoServicesLine + goodsExtra,
                  IndStringRaw(kGameStrList, kStrUnknown), White());
}

/* an unexplored system: <Unknown>, or its resource ID under cheats */
void MapInfoPanel::UnknownOrId(short sel)
{
    if (cheatsActive != 0)
        load.Text(NumText(sel + kFirstResourceID), White());
    else
        load.Text(IndStringRaw(kGameStrList, kStrUnknown), White());
}
