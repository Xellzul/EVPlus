/* buttons.cpp -- the custom picture buttons every EV Nova dialog draws over its Dialog Manager items (win TU region 0x0049eef0..0x004a3aa0). Notes: Research/notes/buttons.md */
#include "uiscale.h"

#include "ai.h"
#include "dialogs.h"
#include "game.h"
#include "render.h"
#include "prototypes.h"
#include "buttons.h"
#include "captureitems.h"
#include "textitems.h"
#include "playerinfoitems.h"
#include "missionitems.h"
#include "baritems.h"
#include "tradeitems.h"
#include "commitems.h"
#include "canvas.h"
#include "painter.h"
#include "text.h"
#include "uiart.h"

#include <vector>

#define kButtonPictID         7500
#define kButtonMaskPictID     7600
#define kButtonPieceCount     9

/* button slots */
enum { kTradeDoneButton, kTradeBuyButton, kTradeSellButton };
enum { kMissionAcceptButton, kMissionOkButton };
enum { kMissionInfoDoneButton, kMissionInfoAbortButton };
enum { kHaggleYesButton, kHaggleNoButton };

/* the button object's globals; this file ends that object (the .CRT hook) */
TargetContainer buttonPort;
RGBColor buttonColor[3];
unsigned char buttonLabel[kButtonLabelCount][256];
unsigned char missionButtonLabel[kMissionButtonLabelCount][256];

/* one piece of the button art, PICT 7500 + n at its own size; rows of three are normal, pressed and dim, each a
   left end, a middle and a right end */
struct ButtonPiece {
    int width;
    int height;
    PlatImage *image;       /* NULL: draws nothing */
};
static ButtonPiece buttonPieces[kButtonPieceCount];

/* the up/down pair of a scrolling text: dim at an end, not drawn when nothing scrolls */
ButtonLook ScrollLook(bool canScroll)
{
    if (canScrollTextUp == 0 && canScrollTextDown == 0)
        return ButtonLook::Disabled;
    return canScroll ? ButtonLook::Normal : ButtonLook::Dim;
}

TradeButtons::TradeButtons() : ButtonBar(tradeDialog, 3, HitRule::LastWins) {}

void TradeButtons::Update(short)
{
    bool buy = CanBuyGoods(selTradeItem) != 0;
    bool sell = CanSellGoods(selTradeItem) != 0;

    Set(kTradeDoneButton, TradeItem::kDone, buttonLabel[kDoneButtonLabel]);
    Set(kTradeBuyButton, TradeItem::kBuy, buttonLabel[kBuyButtonLabel], Lit(buy));
    Set(kTradeSellButton, TradeItem::kSell, buttonLabel[kSellButtonLabel], Lit(sell));
    SetPress(kTradeBuyButton, true, buy);
    SetPress(kTradeSellButton, true, sell);
}

CapAssignButtons::CapAssignButtons() : ButtonBar(captureDialog, 2, HitRule::FirstWins) {}

void CapAssignButtons::Update(short)
{
    Set(0, CaptureItem::kFlagship, buttonLabel[kUseAsMyShipButtonLabel]);
    Set(1, CaptureItem::kEscort, buttonLabel[kUseAsEscortButtonLabel]);
}

CommButtons::CommButtons() : ButtonBar(commDialog, 3, HitRule::FirstWins) {}

void CommButtons::Update(short)
{
    bool quiet = commShip != 0 && commShip->govt != -1
                 && (govtData[commShip->govt].flags2 & kGovtNotTalkative) != 0;
    bool hasMission = commShip != 0 && commShip->specialMission != -1
                      && currentMissionObjectives[commShip->specialMission].active != 0
                      && currentMissions[commShip->specialMission].shipBehav == kMissionModeEscort;
    short middle = kRequestAssistButtonLabel;

    if (!quiet && commShip != 0) {
        if (ExtendedIsThreatToPlayer(commShip) != 0)
            middle = kBegMercyButtonLabel;
        else if (commShip->parentShip == 0 && commShip->aiType == kAIEscort && !hasMission)
            middle = kReleaseButtonLabel;
    }
    Set(0, CommItem::kClose, buttonLabel[kCloseChannelButtonLabel]);
    Set(1, quiet ? CommItem::kQuietRequest : CommItem::kRequest, buttonLabel[middle],
        quiet ? ButtonLook::Hidden : ButtonLook::Normal);
    Set(2, quiet ? CommItem::kQuietGreet : CommItem::kGreet, buttonLabel[kGreetingsButtonLabel]);
}

PlanetCommButtons::PlanetCommButtons() : ButtonBar(commDialog, 3, HitRule::FirstWins) {}

void PlanetCommButtons::Update(short)
{
    static short lastLabel;     /* an always-dominated planet's dim button keeps the label drawn last */
    const SpobRecord &spob = stellarData[shipData[0].targetStellar];
    bool third = spob.dominated == 0 || (spob.flags2 & kSpobAlwaysDominated) == 0;

    if (third && Drawing())
        lastLabel = spob.dominated != 0 ? kReleaseButtonLabel : kDemandTributeButtonLabel;
    Set(0, PlanetCommItem::kClose, buttonLabel[kCloseChannelButtonLabel]);
    Set(1, PlanetCommItem::kGreet, buttonLabel[hatesPlayer != 0 ? kOfferBribeButtonLabel : kGreetingsButtonLabel]);
    Set(2, PlanetCommItem::kDemand, buttonLabel[lastLabel], Lit(third));
}

MissionButtons::MissionButtons() : ButtonBar(missionDialog, 2, HitRule::FirstWins) {}

void MissionButtons::Update(short)
{
    bool picked = selMissionListItem != -1;

    Set(kMissionAcceptButton, MissionItem::kAccept, buttonLabel[kAcceptButtonLabel], Lit(picked));
    Set(kMissionOkButton, MissionItem::kDone, buttonLabel[kLeaveButtonLabel]);
    SetPress(kMissionAcceptButton, picked, picked);
}

MissionInfoButtons::MissionInfoButtons() : ButtonBar(missionInfoDialog, 2, HitRule::LastWins) {}

void MissionInfoButtons::Update(short)
{
    bool picked = selMissionListItem != -1;

    Set(kMissionInfoDoneButton, MissionInfoItem::kDone, buttonLabel[kDoneButtonLabel]);
    Set(kMissionInfoAbortButton, MissionInfoItem::kAbort, buttonLabel[kAbortButtonLabel],
        Lit(picked && showAbortMissionButton != 0));
    SetPress(kMissionInfoAbortButton, picked, picked);
}

SingleMissionButtons::SingleMissionButtons() : ButtonBar(missionDialog, 4, HitRule::LastWins) {}

void SingleMissionButtons::Update(short)
{
    if (canRefuseMission != 0) {
        Set(0, SingleMissionItem::kAccept, missionButtonLabel[0]);
        Set(1, SingleMissionItem::kRefuse, missionButtonLabel[1]);
    } else {
        Rect none = { -1, -1, 0, 0 };
        Set(0, SingleMissionItem::kLoneAccept, missionButtonLabel[0]);
        SetBox(1, none, missionButtonLabel[1], ButtonLook::Hidden);
    }
    Set(2, SingleMissionItem::kScrollUp, buttonLabel[kScrollUpButtonLabel], ScrollLook(canScrollTextUp != 0));
    Set(3, SingleMissionItem::kScrollDown, buttonLabel[kScrollDownButtonLabel], ScrollLook(canScrollTextDown != 0));
}

PlayerInfoButtons::PlayerInfoButtons(short page) : ButtonBar(infoDialog, 6, HitRule::FirstWins), page(page) {}

void PlayerInfoButtons::Update(short)
{
    static constexpr short kLabels[5] = { kDoneButtonLabel, kGeneralButtonLabel, kCargoButtonLabel,
                                          kExtrasButtonLabel, kHonorsButtonLabel };
    bool jettison = page == 2 && PlayerHasJettisonableCargo() != 0;

    for (short i = 0; i < 5; i++)
        Set(i, i + 1, buttonLabel[kLabels[i]]);
    Set(5, PlayerInfoItem::kJettison, buttonLabel[kJettisonButtonLabel],
        jettison ? ButtonLook::Normal : ButtonLook::Hidden);
    if (page >= 0 && page < 6)
        buttons[page].latched = true;
}

EscortButtons::EscortButtons() : ButtonBar(commDialog, 4, HitRule::FirstWins) {}

void EscortButtons::Update(short)
{
    bool upgrading = commShip != 0 && commShip->upgradeOnLanding != 0;
    bool selling = commShip != 0 && commShip->sellOnLanding != 0;

    Set(0, EscortItem::kClose, buttonLabel[kCloseChannelButtonLabel]);
    Set(1, EscortItem::kRelease, buttonLabel[kReleaseButtonLabel]);
    Set(2, EscortItem::kUpgrade, buttonLabel[upgrading ? kCancelUpgradeButtonLabel : kUpgradeEscortButtonLabel],
        Lit(canUpgradeEscort != 0));
    Set(3, EscortItem::kSell, buttonLabel[selling ? kCancelSaleButtonLabel : kSellEscortButtonLabel],
        Lit(canSellEscort != 0));
}

HaggleButtons::HaggleButtons() : ButtonBar(haggleDialog, 2, HitRule::LastWins) {}

void HaggleButtons::Update(short)
{
    bool paying = haggleMode == 1;

    Set(kHaggleYesButton, HaggleItem::kAccept,
        buttonLabel[paying ? kAcceptPaymentButtonLabel : kAcceptPriceButtonLabel]);
    Set(kHaggleNoButton, HaggleItem::kCounter,
        buttonLabel[paying ? kDemandMoreButtonLabel : kLowerPriceButtonLabel]);
}

PlunderButtons::PlunderButtons() : ButtonBar(plunderDialog, 6, HitRule::LastWins) {}

void PlunderButtons::Update(short)
{
    static constexpr short kItems[6] = { PlunderItem::kLeave, PlunderItem::kCargo, PlunderItem::kCredits,
                                         PlunderItem::kAmmo, PlunderItem::kFuel, PlunderItem::kCapture };
    static constexpr short kLabels[6] = { kAbortButtonLabel, kPlunderCargoButtonLabel, kCreditsButtonLabel,
                                          kAmmoButtonLabel, kFuelButtonLabel, kCaptureShipButtonLabel };
    bool enabled[6] = { true, salvageType != -1, salvageCredits > 0, (short)salvageAmmoType != -1,
                        salvageFuelQty > 0, captureOdds > 0 };

    for (short i = 0; i < 6; i++) {
        Set(i, kItems[i], buttonLabel[kLabels[i]], Lit(enabled[i]));
        SetPress(i, enabled[i], enabled[i]);
    }
}

BarButtons::BarButtons() : ButtonBar(barDialog, 6, HitRule::LastWins) {}

void BarButtons::Update(short)
{
    Set(0, BarItem::kLeave, buttonLabel[kLeaveButtonLabel]);
    Set(1, BarItem::kRace, buttonLabel[kGambleButtonLabel]);
    Set(2, BarItem::kNews, buttonLabel[kHolovidButtonLabel]);
    Set(3, BarItem::kSpare1, buttonLabel[0], ButtonLook::Dim);
    Set(4, BarItem::kHire, buttonLabel[kHireEscortButtonLabel], Lit(CanHireEscorts() != 0));
    Set(5, BarItem::kSpare2, buttonLabel[0], ButtonLook::Dim);
}

TextButtons::TextButtons() : ButtonBar(textDialog, 3, HitRule::LastWins) {}

void TextButtons::Update(short)
{
    Set(0, TextItem::kOk, buttonLabel[kOkButtonLabel]);
    Set(1, TextItem::kScrollUp, buttonLabel[kScrollUpButtonLabel], ScrollLook(canScrollTextUp != 0));
    Set(2, TextItem::kScrollDown, buttonLabel[kScrollDownButtonLabel], ScrollLook(canScrollTextDown != 0));
}

RaceButtons::RaceButtons() : ButtonBar(raceDialog, 6, HitRule::FirstWins) {}

void RaceButtons::Update(short hilited)
{
    Set(0, RaceItem::kDone, buttonLabel[raceWinner == -1 && raceCount == 0 ? kCancelButtonLabel : kDoneButtonLabel]);
    Set(1, RaceItem::kHelp, buttonLabel[kHelpButtonLabel]);
    for (short i = 0; i < 4; i++) {
        short frame = raceWinner == i ? 2 : raceWinner != -1 ? 3 : hilited == i + 2 ? 1 : 0;
        Set(i + 2, i + 3, buttonLabel[0], ButtonLook::Picture).pic = raceButtonPic[i][frame];
    }
}


/* piece n from its picture, 12 x 24 black when it is missing; the ends are clear where their mask is not black,
   the mask stretched to the picture's size */
static void LoadButtonPiece(short n)
{
    ButtonPiece &piece = buttonPieces[n];
    PicHandle art = GetPicture(kButtonPictID + n);
    std::vector<uint32_t> pixels;

    piece.width = art != NULL ? (int)art->Width : 12;
    piece.height = art != NULL ? (int)art->Height : 24;
    if (art == NULL || !UI::Art::Pixels(art, false, pixels))
        pixels.assign((size_t)piece.width * piece.height, 0xff000000);
    if (art != NULL)
        QDReleaseResource(art);
    if (n % 3 != 1) {
        PicHandle mask = GetPicture(kButtonMaskPictID + n);
        std::vector<uint32_t> through;

        if (mask != NULL) {
            if (UI::Art::PicturePixels(mask, piece.width, piece.height, through))
                for (size_t i = 0; i < pixels.size(); i++)
                    if ((through[i] & 0x00f8f8f8) != 0)
                        pixels[i] = 0;
            QDReleaseResource(mask);
        }
    }
    piece.image = PlatImageCreate32(piece.width, piece.height, pixels.data(), piece.width * 4);
}

// FUNCTION: EVNOVA 0x004a2f50
// MAC: _InitButtons i386 0x00025aa1 ppc 0x0002a1e0
void InitButtons(void)
{
    short n;

    for (n = 0; n < kButtonPieceCount; n++)
        LoadButtonPiece(n);
    for (n = 0; (int32_t)n < kButtonLabelCount; n++)
        GetIndString(buttonLabel[n], kButtonStrList, n + 1);
    buttonColor[0] = RGBColor::Grey(0xff);
    buttonColor[1] = RGBColor::Grey(0x80);
    buttonColor[2] = RGBColor::Grey(0x80);
    CreateButtonPort();
}

/* the port buttons are put together in, for the UI scale in use */
void CreateButtonPort(void)
{
    Rect bounds;

    SetRect(&bounds, 0, 0, 500, 75);
    if (UI::Enabled())
        SetRect(&bounds, 0, 0, UI::ScreenWidth(), UI::ScreenHeight());     /* buttons drawn where they lie */
    CreateTargetContainer(&buttonPort, bounds);
}

// FUNCTION: EVNOVA 0x004a3300
// MAC: _DisposeButtons i386 0x00025e67 ppc 0x0002a55c
void DisposeButtons(void)
{
    if (buttonPort.port != 0)
        DisposeTargetContainer(&buttonPort);
    UI::Canvas::FlushAll();             /* draws waiting may show the pieces */
    for (ButtonPiece &piece : buttonPieces) {
        PlatImageDestroy(piece.image);
        piece.image = NULL;
    }
}

/* --- DrawButton (0x004a3340) --- */


#define kGlyphCaret 0x5e
#define kGlyphAmp   0x26
#define kGlyphPlus  0x2b
#define kGlyphMinus 0x2d

/* A button's face over `box': its left and right ends, and the middle stretched between them; each piece drawn
   from its own size by ImageScaled */
static void DrawButtonFace(UI::Painter &face, short mode, const Rect &box)
{
    const ButtonPiece *piece = &buttonPieces[mode * 3];
    Rect left, middle, right;

    SetRect(&left, box.left, box.top, box.left + piece[0].width, box.bottom);
    SetRect(&right, box.right - piece[2].width, box.top, box.right, box.bottom);
    SetRect(&middle, left.right, box.top, right.left, box.bottom);
    face.ImageScaled(piece[0].image, piece[0].width, piece[0].height, left, UI::Blit::Over);
    face.ImageScaled(piece[2].image, piece[2].width, piece[2].height, right, UI::Blit::Over);
    face.ImageScaled(piece[1].image, piece[1].width, piece[1].height, middle, UI::Blit::Over);
}

/* one picture button: built in buttonPort over the load page's backdrop; a label ^ & + - is drawn as its sign */
// FUNCTION: EVNOVA 0x004a3340
// MAC: _DrawButton i386 0x00025ea8 ppc 0x0002a5dc
void DrawButton(UI::Painter &p, const Rect &bounds, const unsigned char *label, short state, short selected,
                PicHandle pic)
{
    Rect box;
    short mode;
    short size;
    short midH;
    short midV;
    uint32_t glyph;

    if (state == 0) {
        if (selected == 0)
            mode = 0;
        else
            mode = 1;
    } else
        mode = 2;
    if (state == kButtonPicture) {
        {
            UI::Painter load(UI::Surface::Load());
            load.Picture(pic, bounds);
        }
        p.Copy(UI::Surface::Load(), bounds, bounds);
        return;
    }
    UI::Painter face{UI::Surface(buttonPort)};
    box = bounds;
    if (!UI::Enabled())
        OffsetRect(&box, -box.left, -box.top);
    face.Copy(UI::Surface::Load(), bounds, box);
    if (state == 0 || state == kButtonDim) {
        const RGBColor &colour = buttonColor[mode];

        DrawButtonFace(face, mode, box);
        midH = (box.left + box.right) / 2;
        midV = (box.bottom + box.top) / 2;
        glyph = label[1];
        if (glyph == kGlyphCaret) {
            size = (box.bottom - box.top) / 10;
            face.Line(midH, midV - size, midH - size * 2, midV - size + size * 2, colour, 2);
            face.Line(midH, midV - size, midH + size * 2, midV - size + size * 2, colour, 2);
        } else if (glyph == kGlyphAmp) {
            size = (box.bottom - box.top) / 10;
            face.Line(midH, midV + size, midH - size * 2, midV + size - size * 2, colour, 2);
            face.Line(midH, midV + size, midH + size * 2, midV + size - size * 2, colour, 2);
        } else if (glyph == kGlyphPlus) {
            size = (box.bottom - box.top) / 8;
            face.Line(midH - size, midV, midH - size + size * 2, midV, colour, 2);
            face.Line(midH, midV - size, midH, midV - size + size * 2, colour, 2);
        } else if (glyph == kGlyphMinus) {
            size = (box.bottom - box.top) / 9;
            face.Line(midH - size, midV, midH - size + size * 2, midV, colour, 2);
        } else {
            UI::TextSpec spec = { UI::Style::Button, colour };
            std::string text = FromPascal(label);
            short h = (short)((box.left + box.right) / 2 - face.Measure(text, spec) / 2);
            face.TextCapsCentered(h, box.top, box.bottom, text, spec);
        }
    }
    p.Copy(UI::Surface(buttonPort), box, bounds);
}
