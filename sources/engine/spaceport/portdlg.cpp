/* portdlg.cpp -- the spaceport dialog, its preload and prices */

#include "game.h"
#include "stellar.h"
#include "gameutil.h"
#include "missions.h"
#include "player.h"
#include "render.h"
#include "ships.h"
#include "sound.h"
#include "ai.h"
#include "gamedialog.h"
#include "buttons.h"
#include "portitems.h"
#include "painter.h"
#include "text.h"

DialogPtr portDialog;
short planetPicId;
PicHandle portBackgroundPic;
Sound *planetSnd;
Boolean canDoMissions;
Boolean didOutfit;
Boolean didBuyShip;
Boolean onPlanet = 0;
uint32_t ambientNoiseDelay;
static PicHandle planetPic;

#define kPortDlogID         0x3e8
#define kLastPriceMult      1
#define kPortVenue          3
#define kMissionOfferSpread 30
#define kLandTimeSteps      3
#define kAllButtonsOff      -8

#define SpobHasTrade(s)     ((s)->flags & kSpobTradeCenter)
#define SpobHasOutfitter(s) ((s)->flags & kSpobHasOutfitter)
#define SpobAmbientLoop(s)  ((s)->flags2 & kSpobLoopSound)

#define kStellarBackdropPictID 0x2134

// FUNCTION: EVNOVA 0x0048e970
// MAC: _PreloadPortDialog i386 0x0004e5c7 ppc 0x000571c0
void PreloadPortDialog(SpobRecord *spob)
{
    if (portBackgroundPic != NULL)
        QDReleaseResource(portBackgroundPic);
    if (planetPic != NULL)
        QDReleaseResource(planetPic);
    portBackgroundPic = GetPicture(kStellarBackdropPictID);

    if (spob->customPict >= kFirstResourceID)
        planetPicId = spob->customPict;
    else
        planetPicId = spob->type + 10000;

    planetPic = GetPicture(planetPicId);
}

namespace {

// FUNCTION: EVNOVA 0x00491f30
// MAC: _DoPortDialog i386 0x0005f911 ppc 0x000675a4
/* The spaceport: refuelling, the trade center, outfitter, shipyard, mission computer and bar. */
class PortDialog final : public GameDialog {
public:
    void Run(SpobRecord *spob, short stellar);

private:
    void Hit(short item) override;
    static Boolean Filter(DialogPtr unused, const DialogEvent &ev, short *itemHit);
};

void PortDialog::Run(SpobRecord *spob, short stellar)
{
    short i;
    short j;
    unsigned short vol;

    if (screenFaded != 0)
        return;
    onPlanet = 1;
    dockedPort = spob;
    didOutfit = didBuyShip = 0;
    strncpy(descTextPtr, "", 5);
    LoadDescription(descTextPtr, stellar + kFirstResourceID);
    for (i = 0; i <= kLastPriceMult; i++)
        priceFluxMult[i] = 1.0f;
    if (spob->govt != -1) {
        for (i = 0; i < kMaxRanks; i++) {
            if (rankData[i].active != 0 && rankData[i].loaded != 0
                    && GovtAllies(spob->govt, rankData[i].govt)) {
                for (j = 0; j <= kLastPriceMult; j++)
                    priceFluxMult[j] *= (float)rankData[i].priceMod
                                        * kPortPriceScale;
            }
        }
    }
    dialog.Open(kPortDlogID, PortDialogUpdate, Filter, &portDialog);
    if (!dialog.IsOpen())
        return;
    if (spob->customSound >= kFirstResourceID && settings.ambientSounds != 0) {
        planetSnd = ST_LoadSndResource(spob->customSound);
        planetSoundSpec.sound = planetSnd;
        vol = gSoundVolume;
        planetSoundSpec.leftLevel = vol;
        planetSoundSpec.rightLevel = vol;
        ambientNoiseDelay = 0;
    } else {
        planetSnd = NULL;
    }
    if (SpobUninhabited(dockedPort) != 0)
        canDoMissions = 0;
    else
        canDoMissions = 1;
    FlushEvents(everyEvent - diskMask, 0);
    RedrawDialog(portDialog);
    PortDialogUpdate();
    DrawStatusRadar(1);
    DrawStatusCargo();
    UpdateAllPortDialogs();
    MissionLandCheck();
    HandleStellarSystemVisibility();
    DrawStatusCargo();
    UpdateAllPortDialogs();
    missionsOutside = kPortVenue;
    offeringFromShip = 0;
    missionOfferTime = ReadTick() + Rand(kMissionOfferSpread)
                       + kMissionOfferSpread;
    OfferMissionFromPort(kPortVenue);
    Loop();
    DoEscortLand();
    if (planetSnd != NULL)
        ST_HaltSound(planetSnd);
    if (didOutfit != 0)
        IncrementGameTime();
    if (didBuyShip != 0) {
        for (i = 0; i <= kLandTimeSteps; i++)
            IncrementGameTime();
    }
    if (didOutfit != 0 || didBuyShip != 0) {
        shipData->targetShip = -1;
        statusRedraw[kRedrawWeap] = 1;
    }
    dialog.Close();
    if (planetPic != NULL) {
        QDReleaseResource(planetPic);
        planetPic = NULL;
    }
    if (portBackgroundPic != NULL) {
        QDReleaseResource(portBackgroundPic);
        portBackgroundPic = NULL;
    }
    if (planetSnd != NULL) {
        ST_DisposeSound(planetSnd);
        planetSnd = NULL;
    }
    onPlanet = 0;
}

void PortDialog::Hit(short item)
{
    Boolean uninhabited;
    short savedStellar;
    short savedRoute;
    short n;

    if (gQuit)
        done = 1;
    if (item == PortItem::kLeave) {
        done = 1;
    } else if (item == PortItem::kPlayerInfo) {
        PlayerInfoFromDialog(portDialog);
    } else if (item == PortItem::kMap) {
        MapFromDialog(portDialog);
    } else if (item == PortItem::kRecharge) {
        uninhabited = SpobUninhabited(dockedPort);
        if (uninhabited == 0) {
            n = shipData->FuelCapacity();
            shipData->fuel = (short)shipData->fuel;
            n -= shipData->fuel;
            if (dockedPort->dominated == 0) {
                if (n > shipData->credits)
                    n = shipData->credits;
                shipData->credits -= n;
            }
            shipData->fuel += n;
            statusRedraw[kRedrawFuel] = 1;
            statusRedraw[kRedrawCargo] = 1;
            gSpriteWorld->fastBlit = 1;
            DrawStatus();
            gSpriteWorld->fastBlit = 0;
        }
        RedrawDialog(portDialog);
    } else if (item == PortItem::kPicture) {
        if (planetSnd != NULL
                && SpobAmbientLoop(dockedPort) == 0)
            ST_PlaySoundParam(&planetSoundSpec);
    } else if (item == PortItem::kTrade) {
        if (SpobHasTrade(dockedPort) != 0) {
            PlanetButtons().DrawOnDialog(kAllButtonsOff);
            DoTradeDialog();
            statusRedraw[kRedrawCargo] = 1;
            DrawStatus();
            RedrawDialog(portDialog);
        }
    } else if (item == PortItem::kOutfit) {
        if (SpobHasOutfitter(dockedPort) != 0) {
            RedrawDialog(portDialog);
            UpdateAllPortDialogs();
            DoOutfitDialog();
            statusRedraw[kRedrawCargo] = 1;
            DrawStatus();
            RedrawDialog(portDialog);
        }
    } else if (item == PortItem::kShipyard) {
        if (SpobHasShipyard(dockedPort) != 0) {
            RedrawDialog(portDialog);
            UpdateAllPortDialogs();
            shipBuyMode = 0;
            DoShipyardDialog();
            statusRedraw[kRedrawCargo] = 1;
            RedrawDialog(portDialog);
        }
    } else if (item == PortItem::kMissionBBS) {
        if (canDoMissions != 0) {
            savedStellar = shipData->targetStellar;
            savedRoute = shipData->navTargetKind;
            RedrawDialog(portDialog);
            UpdateAllPortDialogs();
            reenterMissionDialog = 0;
            do {
                DoMissionDialog();
                statusRedraw[kRedrawCargo] = 1;
                statusRedraw[kRedrawNav] = 1;
                DrawStatus();
            } while (reenterMissionDialog != 0);
            RedrawDialog(portDialog);
            shipData->targetStellar = savedStellar;
            shipData->navTargetKind = savedRoute;
            statusRedraw[kRedrawCargo] = 1;
            statusRedraw[kRedrawNav] = 1;
            DrawStatus();
        }
    } else if (item == PortItem::kBar) {
        RedrawDialog(portDialog);
        UpdateAllPortDialogs();
        if (SpobHasBar(dockedPort) != 0) {
            DoBarDialog();
            DrawStatusCargo();
            RedrawDialog(portDialog);
        }
    } else if (item == PortItem::kMissions) {
        MissionInfoFromDialog(portDialog);
    } else if (item == PortItem::kOffer) {
        OfferFromDialog(kPortVenue, portDialog);
    }
}

#define kAmbientPeriod   480


#define kNameBaseline 0x12

constexpr KeyItem kPortKeys[] = {
    { 'r', PortItem::kRecharge }, { 'f', PortItem::kRecharge }, { 'c', PortItem::kTrade }, { 't', PortItem::kTrade },
    { 'o', PortItem::kOutfit }, { 's', PortItem::kShipyard }, { 'n', PortItem::kMissionBBS }, { 'b', PortItem::kBar },
};
constexpr short kPortSlotItems[] = { PortItem::kLeave, PortItem::kRecharge, PortItem::kTrade, PortItem::kOutfit,
                                     PortItem::kShipyard, PortItem::kMissionBBS, PortItem::kBar };

/*
 * A click inside the planet image (PortItem::kPicture) reports the image rather than
 * whatever button the tracker thought it was over.
 */
// FUNCTION: EVNOVA 0x004928a0
// MAC: _PortFilter i386 0x0004f041 ppc 0x00057c18
Boolean PortDialog::Filter(DialogPtr unused, const DialogEvent &ev, short *itemHit)
{
    Rect box;
    Point where;
    short button;

    *itemHit = -1;
    if (LeaveRequested(PortItem::kLeave, itemHit))
        return 1;
    if (SpobUninhabited(dockedPort))
        canDoMissions = 0;
    else
        canDoMissions = 1;
    if (planetSnd != NULL) {
        if ((dockedPort->flags2 & kSpobLoopSound) != 0) {
            if (ST_IsSoundPlaying(planetSnd) == 0)
                ST_PlaySoundParam(&planetSoundSpec);
        } else if (ReadTick() >= ambientNoiseDelay) {
            ST_PlaySoundParam(&planetSoundSpec);
            ambientNoiseDelay = ReadTick() + kAmbientPeriod + Rand(kAmbientPeriod);
        }
    }
    *itemHit = -1;
    if (ev.what == DialogInput::Key) {
        if (ev.press.IsBinding(keyPrefs.map) && mapDialog == NULL) {
            *itemHit = PortItem::kMap;
            return 1;
        }
        if (ev.press.IsBinding(keyPrefs.playerInfo) && infoDialog == NULL) {
            *itemHit = PortItem::kPlayerInfo;
            return 1;
        }
        if (ev.press.IsBinding(keyPrefs.missions) && missionInfoDialog == NULL) {
            *itemHit = PortItem::kMissions;
            return 1;
        }
        if (ev.press.IsReturn() || ev.press.Is(Key::Escape)) {
            *itemHit = PortItem::kLeave;
            return 1;
        }
        if (KeyItemHit(ev.press, kPortKeys, itemHit))
            return 1;
    }
    if (ev.what == DialogInput::Click) {
        where = ev.where;
        PortDialogUpdate();
        button = PlanetButtons().Track(where);
        box = ItemBox(portDialog, PortItem::kPicture);
        if (PtInRectPoint(where, &box)) {
            *itemHit = PortItem::kPicture;
            return 1;
        }
        return ButtonItemHit(button, kPortSlotItems, itemHit);
    }
    return 0;
}

} // namespace

void DoPortDialog(SpobRecord *spob, short stellar)
{
    PortDialog().Run(spob, stellar);
}

// FUNCTION: EVNOVA 0x00492c40
// MAC: _PortDialogUpdate i386 0x0004ebbd ppc 0x00057884
void PortDialogUpdate(void)
{
    Rect box;

    UI::Painter p(UI::Surface::Load());

    p.Fill(DialogPortBox(portDialog), UI::kBlack);
    if (portBackgroundPic != NULL)
        p.Picture(portBackgroundPic, DialogPortBox(portDialog));
    box = ItemBox(portDialog, PortItem::kName);
    p.Fill(box, UI::kBlack);
    p.Text(box.left, box.right, box.top + kNameBaseline, FromPascal(dockedPort->name),
           { UI::Style::Title, UI::kWhite }, UI::Align::Center);
    box = ItemBox(portDialog, PortItem::kPicture);
    if (planetPic != NULL)
        p.Picture(planetPic, box);
    box = ItemBox(portDialog, PortItem::kDesc);
    p.TextBox(box, descTextPtr, strlen(descTextPtr), { UI::Style::Small, UI::kWhite }, UI::kBlack);
    PlanetButtons().Draw(p, -8);
    LoadPageToDialog(portDialog);
}

// FUNCTION: EVNOVA 0x00497430
// MAC: _UpdateAllPortDialogs i386 0x000598a6 ppc 0x000619d8
void UpdateAllPortDialogs(void)
{
    if (portDialog != NULL)
        PortDialogUpdate();
    if (shipyardDialog != NULL)
        ShipyardDialogUpdate();
    if (outfitDialog != NULL)
        OutfitDialogUpdate();
    if (missionDialog != NULL) {
        if (missionsOutside != 0)
            SingleMissionDialogUpdate();
        else if (portDialog != NULL)
            MissionDialogUpdate();
    }
    if (portDialog != NULL || shipyardDialog != NULL || outfitDialog != NULL
            || missionDialog != NULL)
        nv_UpdateDialogWindow(1);
}

void RedrawAfterSubDialog(DialogPtr self)
{
    UpdateAllPortDialogs();
    RedrawDialog(self);
}

void OpenMapKeepingNav(void)
{
    short savedStellar = shipData->targetStellar;
    short savedRoute = shipData->navTargetKind;

    hypergateMapMode = 0;
    DoSystemMap();
    shipData->targetStellar = savedStellar;
    shipData->navTargetKind = savedRoute;
}

void MapFromDialog(DialogPtr self)
{
    OpenMapKeepingNav();
    RedrawAfterSubDialog(self);
}

void PlayerInfoFromDialog(DialogPtr self)
{
    DoPlayerInfoDialog();
    RedrawAfterSubDialog(self);
}

Boolean AnyMissionShown(void)
{
    short i;

    for (i = 0; i < kMaxActiveMissions; i++) {
        if (currentMissionObjectives[i].active != 0
            && (currentMissionObjectives[i].flags & kMissionHidden) == 0)
            return 1;
    }
    return 0;
}

void MissionInfoFromDialog(DialogPtr self)
{
    if (AnyMissionShown()) {
        DoMissionInfoDialog();
        RedrawAfterSubDialog(self);
    }
}

void OfferFromDialog(short venue, DialogPtr self)
{
    if (OfferMissionFromPort(venue))
        RedrawAfterSubDialog(self);
}

Boolean LeaveRequested(short leaveItem, short *itemHit)
{
    if (absquatulateStr.empty())
        return 0;
    *itemHit = leaveItem;
    return 1;
}

Boolean OfferDue(short offerItem, short *itemHit)
{
    if (ReadTick() < missionOfferTime)
        return 0;
    *itemHit = offerItem;
    missionOfferTime = ReadTick() + Rand(30) + 30;
    return 1;
}

/* the map, info and missions bindings: pressed (press) or held (no press), as QuickKeyCheck allows them */
static bool QuickKeyOn(const KeyPress *press, ScanCode bound)
{
    if (press == nullptr)
        return QuickKeyCheck(bound) != 0;
    return press->IsBinding(bound) && QuickKeyAllowed(bound);
}

Boolean QuickKeyHit(const KeyPress *press, short mapItem, short infoItem, short missionsItem, short *itemHit)
{
    QuickKeyCheckHandler();
    if (mapItem != -1 && QuickKeyOn(press, keyPrefs.map) && mapDialog == NULL) {
        *itemHit = mapItem;
        return 1;
    }
    if (infoItem != -1 && QuickKeyOn(press, keyPrefs.playerInfo) && infoDialog == NULL) {
        *itemHit = infoItem;
        return 1;
    }
    if (missionsItem != -1 && QuickKeyOn(press, keyPrefs.missions) && missionInfoDialog == NULL) {
        *itemHit = missionsItem;
        return 1;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x0049d640
// MAC: _ApplyPriceAndTechnologyFlux i386 0x0004e6cd ppc 0x000572e4
int32_t ApplyPriceAndTechnologyFlux(int32_t cost, float multiplier, short itemTech, short portTech)
{
    int32_t price;

    if (cost <= 0)
        return 0;

    price = cost;
    if (itemTech <= 5 && portTech <= 5 && itemTech < portTech && price >= 100)
        price *= (100 - (portTech - itemTech) * 3) * kPortPriceScale;

    price *= multiplier;

    if (price > 100000) {
        price = price / 1000;
        price = price * 1000;
    } else if (price > 10000) {
        price = price / 100;
        price = price * 100;
    } else if (price > 100) {
        price = price / 10;
        price = price * 10;
    }

    if (cost > 0 && price <= 0)
        price = 1;

    return price;
}
