/* shipyardbuttons.cpp -- the head of the buttons TU (win 0x0049eef0..0x0049fbb0): the map's, the shipyard's and the outfitter's buttons. Notes: Research/notes/shipyardbuttons.md */
#include "dialogs.h"
#include "player.h"
#include "stellar.h"
#include "buttons.h"
#include "shopitems.h"
#include "mapitems.h"

/* button slots */
enum { kMapDoneButton, kMapZoomOutButton, kMapZoomInButton, kMapClearRouteButton,
       kMapInfluenceButton, kMapSearchButton };
enum { kShipyardDoneButton, kShipyardBuyButton, kShipyardInfoButton, kShipyardUpButton,
       kShipyardDownButton };
enum { kOutfitDoneButton, kOutfitBuyButton, kOutfitSellButton, kOutfitUpButton,
       kOutfitDownButton };

namespace {

/* Buy is hit-tested before Done */
constexpr short kShipyardHitOrder[5] = { kShipyardBuyButton, kShipyardDoneButton, kShipyardInfoButton,
                                         kShipyardUpButton, kShipyardDownButton };

} // namespace

MapButtons::MapButtons() : ButtonBar(mapDialog, 6, HitRule::LastWins) {}

void MapButtons::Update(short)
{
    Set(kMapDoneButton, MapItem::kDone, buttonLabel[kDoneButtonLabel]);
    Set(kMapZoomOutButton, MapItem::kZoomOut, buttonLabel[kMinusButtonLabel], Lit(canZoomOut != 0));
    Set(kMapZoomInButton, MapItem::kZoomIn, buttonLabel[kPlusButtonLabel], Lit(canZoomIn != 0));
    Set(kMapClearRouteButton, MapItem::kClearRoute, buttonLabel[kClearRouteButtonLabel],
        Lit(showClearRouteButton != 0));
    Set(kMapInfluenceButton, MapItem::kBorders,
        buttonLabel[settings.showMapBorders != 0 ? kHideBordersButtonLabel : kShowBordersButtonLabel]);
    Set(kMapSearchButton, MapItem::kSearch, buttonLabel[kFindButtonLabel]);
    SetPress(kMapZoomOutButton, canZoomOut != 0, canZoomOut != 0);
    SetPress(kMapZoomInButton, canZoomIn != 0, canZoomIn != 0);
    SetPress(kMapClearRouteButton, showClearRouteButton != 0, showClearRouteButton != 0);
}

ShipyardButtons::ShipyardButtons() : ButtonBar(shipyardDialog, 5, HitRule::LastWins, kShipyardHitOrder) {}

void ShipyardButtons::Update(short)
{
    bool enabled[5] = { true, canBuy != 0, selShipyardItem != -1, ShipyardGrid().CanScrollUp(),
                        ShipyardGrid().CanScrollDown() };

    Set(kShipyardDoneButton, ShipyardItem::kDone, buttonLabel[kDoneButtonLabel], Lit(enabled[0]));
    Set(kShipyardBuyButton, ShipyardItem::kBuy,
        buttonLabel[shipBuyMode == 0 ? kBuyShipButtonLabel : kHireEscortButtonLabel], Lit(enabled[1]));
    Set(kShipyardInfoButton, ShipyardItem::kInfo, buttonLabel[kInfoButtonLabel], Lit(enabled[2]));
    Set(kShipyardUpButton, ShipyardItem::kScrollUp, buttonLabel[kScrollUpButtonLabel], Lit(enabled[3]));
    Set(kShipyardDownButton, ShipyardItem::kScrollDown, buttonLabel[kScrollDownButtonLabel], Lit(enabled[4]));
    for (short i = 0; i < 5; i++)
        SetPress(i, enabled[i], enabled[i]);
}

OutfitButtons::OutfitButtons() : ButtonBar(outfitDialog, 5, HitRule::LastWins) {}

void OutfitButtons::Update(short)
{
    bool enabled[5] = { true, canBuy != 0, canSell != 0, OutfitGrid().CanScrollUp(), OutfitGrid().CanScrollDown() };

    Set(kOutfitDoneButton, OutfitItem::kDone, buttonLabel[kDoneButtonLabel], Lit(enabled[0]));
    Set(kOutfitBuyButton, OutfitItem::kBuy, buttonLabel[kBuyButtonLabel],
        portBuysNoOutfits != 0 ? ButtonLook::Hidden : Lit(enabled[1]));
    Set(kOutfitSellButton, OutfitItem::kSell, buttonLabel[kSellButtonLabel], Lit(enabled[2]));
    Set(kOutfitUpButton, OutfitItem::kScrollUp, buttonLabel[kScrollUpButtonLabel], Lit(enabled[3]));
    Set(kOutfitDownButton, OutfitItem::kScrollDown, buttonLabel[kScrollDownButtonLabel], Lit(enabled[4]));
    for (short i = 0; i < 5; i++)
        SetPress(i, true, enabled[i]);
}


