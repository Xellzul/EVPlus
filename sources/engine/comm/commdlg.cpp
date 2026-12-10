/* commdlg.cpp -- the hail, haggle and plunder dialog object (tu-map O22, win 0x0047e470..0x004860f0). Notes: Research/notes/commdlg.md */

#include "ai.h"
#include "gameutil.h"
#include "missions.h"
#include "player.h"
#include "viewscale.h"
#include "render.h"
#include "ships.h"
#include "sound.h"
#include "space.h"
#include "stellar.h"
#include "crashlog.h"
#include "prototypes.h"
#include "game.h"
#include "endianswap.h"
#include "gamedialog.h"
#include "buttons.h"
#include "commitems.h"
#include "outfitmods.h"
#include "text.h"
#include "painter.h"
#include "gamerules.h"

DialogPtr commDialog;
DialogPtr haggleDialog;
DialogPtr plunderDialog;
short haggleMode;
short responseRandom;
short adviceRandom;
short adviceDisasterRandom;
short salvageType;
short salvageQty;
SalvageAmmo salvageAmmoType;
short salvageAmmoQty;
short salvageFuelQty;
short captureOdds;
short bribeRandom;
int32_t salvageCredits;
int32_t initialHaggleVal;
int32_t haggleVal;
float bribeFlux;
Boolean hatesPlayer;
Boolean willTakeBribe;
Boolean hasDemandedTribute;
Boolean commShipXeno;
Boolean releaseCommEscort;
Boolean canUpgradeEscort;
Boolean canSellEscort;
PicHandle commShipPic;
PicHandle commBackgroundPic;
PicHandle haggleBackgroundPic;
PicHandle plunderBackgroundPic;
ShipObj *commShip;
static std::string commResponseString;
static std::string adviceString;
static std::string stellarTypeStr;
std::string shipClassStr;
std::string shipGovtStr;
short commDialogMode;

#define kCommDlgID2      0x3ef
#define kCommPictID2     0x213f

/* the fields this dialog reads of the 0x8e6-byte mission record */

/* the fields this dialog reads of the 0x120-byte rank record */

/* plug-in STR id loaded over text: a resource shorter than its length byte keeps text's later bytes */
static Boolean LoadPluginStringOver(short id, std::string &text)
{
    Str255 work;

    memset(work, 0, sizeof work);
    ToPascal(text, work);
    if (!LoadPluginString(id, (void *)work))
        return 0;
    text = FromPascal(work);
    return 1;
}

namespace {

// FUNCTION: EVNOVA 0x0047e470
// MAC: _DoCommDialog i386 0x000956d5 ppc 0x000a1380
/* Hailing a ship: ask it for help (or pay it off), ask for advice, or release an escort. */
class CommDialog final : public GameDialog {
public:
    void Run(short shipIndex);

private:
    void Hit(short item) override;
    static Boolean Filter(DialogPtr unused, const DialogEvent &ev, short *itemHit);

    Boolean hasMission;     /* the ship escorts the player for a mission */
    Boolean isMissionShip;  /* its govt is not talkative */
    Boolean cantTalk;       /* its govt is silent */
    Boolean noBribe;        /* a warship of a plundering govt */
    Boolean canAskEscort;   /* an allied rank calls for assistance */
    Boolean canAskHelp;     /* repairs and refuels for free */
};

void CommDialog::Run(short shipIndex)
{
    short i;
    short n;
    short r;

    if (screenFaded)
        return;
    if (shipIndex < 0 || shipIndex >= kMaxShips)
        return;
    if (!shipData[shipIndex].active)
        return;
    commShip = &shipData[shipIndex];
    if (commShip->aiType == kAIEscort && commShip->parentShip == 0
        && commShip->specialMission == -1) {
        DoEscortDialog(commShip);
        return;
    }
    willTakeBribe = 0;
    hasDemandedTribute = 0;
    releaseCommEscort = 0;
    isMissionShip = 0;
    cantTalk = 0;
    noBribe = 0;
    if (commShip->govt == -1)
        willTakeBribe = 1;
    else {
        if (AIIsTrader(commShip->aiType)
            && (govtData[commShip->govt].flags & kGovtFreightersBribable) != 0)
            willTakeBribe = 1;
        if (AIIsCombat(commShip->aiType)
            && (govtData[commShip->govt].flags & kGovtWarshipsBribable) != 0)
            willTakeBribe = 1;
        if ((govtData[commShip->govt].flags2 & kGovtNotTalkative) != 0)
            isMissionShip = 1;
        if ((govtData[commShip->govt].flags2 & kGovtSilent) != 0)
            cantTalk = 1;
        if (shipClass[commShip->type].inherentGovtB != -1
            && (govtData[shipClass[commShip->type].inherentGovtB].flags2 & kGovtSilent) != 0)
            cantTalk = 1;
        if (AIIsCombat(commShip->aiType)
            && (govtData[commShip->govt].flags & kGovtPlunders) != 0)
            noBribe = 1;
    }
    responseRandom = Rand(5);
    bribeFlux = (Rand(41) + 80) * 0.01;
    if (Rand(5) == 0)
        bribeFlux -= 0.5;
    else if (Rand(5) == 0)
        bribeFlux += 0.5;
    r = (shipData->credits * 0.0000005);
    if (r <= 0)
        r = 1;
    initialHaggleVal = ((Rand(r) * 1000 + 3000) * bribeFlux);
    if (commShip->govt != -1
        && (govtData[commShip->govt].flags & kGovtGreedy) != 0) {
        r = (shipData->credits * 0.0001);
        if (r <= 0)
            r = 1;
        initialHaggleVal = ((Rand(r) * 1000 + 10000) * bribeFlux);
    }
    if (initialHaggleVal > shipData->credits * 0.333)
        initialHaggleVal = (shipData->credits * 0.333);
    initialHaggleVal /= 1000;
    initialHaggleVal *= 1000;
    if (initialHaggleVal > 20000)
        initialHaggleVal = 20000;
    if (initialHaggleVal < 1000)
        initialHaggleVal = 1000;
    commShipXeno = 0;
    if (commShip->govt != -1
        && (govtData[commShip->govt].flags & kGovtXenophobic) != 0)
        commShipXeno = 1;
    n = shipClass[commShip->type].shipyardPictID;
    if (commShip->persType != -1
        && personData[commShip->persType].hailPict >= kFirstResourceID)
        n = personData[commShip->persType].hailPict;
    Picture shipPic(commShipPic);
    shipPic.Load(n);
    if (commShip->govt != -1)
        shipGovtStr = govtShortNames[commShip->govt];
    else
        shipGovtStr.clear();
    shipClassStr = shipCommNames[commShip->type];
    PlaySound(beepSnd[4], 1, gSoundVolume, gSoundVolume);
    ShowTheCursor();
    hasMission = 0;
    if (commShip->specialMission != -1
        && currentMissionObjectives[commShip->specialMission].active != 0
        && currentMissions[commShip->specialMission].shipBehav == kMissionModeEscort)
        hasMission = 1;
    LoadAdvice();
    LoadResponse(0);
    if (commShip->specialMission != -1 && !commShip->IsDisabled() && !isMissionShip) {
        if (currentMissionObjectives[commShip->specialMission].active != 0) {
            n = currentMissions[commShip->specialMission].shipGoal;
            if (n == kMissionGoalDestroy)
                LoadResponse(2);
            else if (n == kMissionGoalEscort) {
                LoadResponse(8);
                commResponseString = UpToNul(commResponseString) + FromNameField(shipName) + ".";
            }
            if (currentMissions[commShip->specialMission].shipBehav == kMissionModeAttackPlayer)
                LoadResponse(2);
            if (currentMissions[commShip->specialMission].shipBehav == kMissionModeEscort)
                LoadResponse(4);
        }
    } else if (!commShip->IsDisabled() && !isMissionShip) {
        if (ExtendedIsThreatToPlayer(commShip))
            LoadResponse(2);
        else if (commShip->parentShip == 0) {
            if (commShip->aiType == kAIFighter)
                LoadResponse(5);
            if (commShip->aiType == kAIEscort)
                LoadResponse(4);
        } else if (AIDoesShipLikePlayer(commShip))
            LoadResponse(0);
        else
            LoadResponse(2);
    }
    Picture backdrop(commBackgroundPic);
    dialog.Open(kCommDlgID2, CommDialogUpdate, Filter, &commDialog);
    if (!dialog.IsOpen())
        return;
    canAskEscort = 0;
    canAskHelp = 0;
    for (i = 0; i < kMaxRanks; i++) {
        if (rankData[i].active != 0 && rankData[i].loaded != 0
            && GovtAllies(commShip->govt, rankData[i].govt)) {
            if ((rankData[i].flags & kRankCallsAssistance) != 0)
                canAskEscort = 1;
            if ((rankData[i].flags & kRankFreeRepair) != 0)
                canAskHelp = 1;
        }
    }
    if (commShip->govt != -1
        && (govtData[commShip->govt].flags2 & kGovtRoadsideAssistance) != 0)
        canAskHelp = 1;
    commDialogMode = 0;
    backdrop.Load(kCommPictID2);
    FlushEvents(1, 0); /* BUG: event kinds passed as masks: the Mac flushes no key events */
    FlushEvents(2, 0);
    FlushEvents(3, 0);
    FlushEvents(4, 0);
    FlushEvents(5, 0);
    FlushEvents(everyEvent - diskMask, 0);
    RedrawDialog(commDialog);
    CommDialogUpdate();

    Loop();

    PlaySound(beepSnd[2], 1, gSoundVolume, gSoundVolume);
    if (releaseCommEscort) {
        DestroyPartialFleetCargo(commShip->index);
        commShip->parentShip = -1;
        commShip->aiType = shipClass[commShip->type].inherentAI;
        commShip->boarded = 1;
        commShip->formerEscort = -1;
        AISetup(commShip);
        AIMakeShipLeave(commShip);
        statusRedraw[kRedrawCargo] = 1;
    }
    dialog.Close();
    backdrop.Release();
    shipPic.Release();
    gSpeedMult = 0;
    commShip->hailed = 1;
    commShip = NULL;
}

void CommDialog::Hit(short item)
{
    short r;
    Boolean missionPending;

    if (item == CommItem::kClose) {
        CommButtons().DrawOnDialog(-1);
        done = 1;
    }
    if (item == CommItem::kRequest) {
        PlaySound(beepSnd[1], 1, gSoundVolume, gSoundVolume);
        if (!commShip->IsDisabled()) {
            if (commShip->parentShip == 0 && commShip->aiType == kAIEscort
                       && !hasMission) {
                releaseCommEscort = 1;
                LoadResponse(0x26);
                RedrawDialog(commDialog);
                CommButtons().DrawOnDialog(-1);
            } else if (!cantTalk) {
                CommButtons().DrawOnDialog(-1);
                if (ExtendedIsThreatToPlayer(commShip)) {
                    missionPending = 0;
                    if (commShip->specialMission != -1
                        && currentMissionObjectives[commShip->specialMission].active != 0
                        && currentMissions[commShip->specialMission].shipBehav == kMissionModeAttackPlayer)
                        missionPending = 1;
                    if (!missionPending) {
                        if (commShip->defenseStellar != -1)
                            LoadResponse(0x13);
                        else if (commShip->persType == gameRules.ids.bountyHunterPers)
                            LoadResponse(0x13);
                        else if (willTakeBribe) {
                            if (bribeFlux < 0.8)
                                LoadResponse(0x17);
                            else if (bribeFlux > 1.2)
                                LoadResponse(0x18);
                            else
                                LoadResponse(0x12);
                            CommDialogUpdate();
                            r = DoShipCommPayment();
                            if (r == 1) {
                                LoadResponse(0x14);
                                AIMakeShipLeave(commShip);
                                commShip->aiType = kAIWimpyTrader;
                            } else if (r == 0) {
                                LoadResponse(0x1e);
                                AIMakeShipAttackPlayer(commShip);
                            } else if (r == -1)
                                LoadResponse(0xc);
                            RedrawDialog(commDialog);
                        } else
                            LoadResponse(0x13);
                    } else
                        LoadResponse(0x13);
                } else if (AIDoesShipLikePlayer(commShip) && !commShipXeno
                           && !noBribe) {
                    if (IsShipThreatened(commShip) || AIIsShipBusy(commShip)) {
                        if (IsRefuellingPlayer(commShip) || IsRepairingPlayer(commShip))
                            LoadResponse(0x1d);
                        else if (AIIsOwnAI(commShip->aiType))
                            LoadResponse(0x10);
                        else
                            LoadResponse(0x16);
                    } else if (IsPlayerThreatened()) {
                        if (IsPlayerThreatenedByMyEnemy(commShip)) {
                            if (canAskEscort) {
                                LoadResponse(0x1d);
                                AIFightEnemyThreatToPlayer(commShip);
                                AICallForReinforcements(commShip, 1);
                            } else if (commShipXeno)
                                LoadResponse(0x13);
                            else if (commShip->aiType == kAIWimpyTrader)
                                LoadResponse(0x11);
                            else if (commShip->aiType == kAIBraveTrader) {
                                if (commShip->index % 3 == 0
                                    && commShip->govt == -1) {
                                    if (bribeFlux < 0.8)
                                        LoadResponse(0x17);
                                    else if (bribeFlux > 1.2)
                                        LoadResponse(0x18);
                                    else
                                        LoadResponse(0x12);
                                    CommDialogUpdate();
                                    r = DoShipCommPayment();
                                    if (r == 1) {
                                        LoadResponse(0x1d);
                                        AIFightEnemyThreatToPlayer(commShip);
                                    } else if (r == 0)
                                        LoadResponse(0x1f);
                                    else if (r == -1)
                                        LoadResponse(0xc);
                                } else
                                    LoadResponse(0x11);
                            } else if (commShip->aiType == kAIWarship
                                       || commShip->aiType == kAIInterceptor) {
                                if (bribeFlux < 0.8)
                                    LoadResponse(0x17);
                                else if (bribeFlux > 1.2)
                                    LoadResponse(0x18);
                                else
                                    LoadResponse(0x12);
                                CommDialogUpdate();
                                r = DoShipCommPayment();
                                if (r == 1) {
                                    LoadResponse(0x1d);
                                    AIFightEnemyThreatToPlayer(commShip);
                                } else if (r == 0)
                                    LoadResponse(0x1f);
                                else if (r == -1)
                                    LoadResponse(0xc);
                            } else {
                                LoadResponse(0x1d);
                                AIFightThreatToPlayer(commShip);
                            }
                        } else
                            LoadResponse(0x13);
                    } else {
                        if ((shipData->fuel < gameRules.jump.fuelPerJump && shipData->FuelCapacity() > 0)
                            || shipData->IsDisabled()) {
                            if (commShipXeno)
                                LoadResponse(0x13);
                            else if (AIIsOwnAI(commShip->aiType)) {
                                if (bribeFlux < 0.8)
                                    LoadResponse(0x17);
                                else if (bribeFlux > 1.2)
                                    LoadResponse(0x18);
                                else
                                    LoadResponse(0x1c);
                                CommDialogUpdate();
                                r = 0;
                                if (canAskHelp)
                                    r = 1;
                                if (r != 1)
                                    r = DoShipCommPayment();
                                if (r == 1) {
                                    LoadResponse(0x1d);
                                    if (shipData->IsDisabled())
                                        AIMakeShipRepairPlayer(commShip);
                                    else
                                        AIMakeShipRefuelPlayer(commShip);
                                } else if (r == 0)
                                    LoadResponse(0x1f);
                                else if (r == -1)
                                    LoadResponse(0xc);
                            } else
                                LoadResponse(0x19);
                        } else
                            LoadResponse(0xe);
                    }
                } else
                    LoadResponse(0x13);
            }
        } else {
            if (!isMissionShip)
                LoadResponse(1);
        }
    }
    if (item == CommItem::kGreet) {
        PlaySound(beepSnd[1], 1, gSoundVolume, gSoundVolume);
        CommButtons().DrawOnDialog(-1);
        if (commShip->IsDisabled() || isMissionShip)
            LoadResponse(1);
        else if (ExtendedIsThreatToPlayer(commShip))
            LoadResponse(0xd);
        else if (AIDoesShipLikePlayer(commShip))
            commResponseString = UpToNul(adviceString);
        else
            LoadResponse(0xd);
    }
    if (item != -1) {
        RedrawDialog(commDialog);
    }
}

// FUNCTION: EVNOVA 0x0047fa40
// MAC: _CommFilter i386 0x000908ed ppc 0x0009c440
Boolean CommDialog::Filter(DialogPtr unused, const DialogEvent &ev, short *itemHit)
{
    Point where;
    DialogInput what;
    short govt;
    Boolean noRefuel;

    what = ev.what;
    if (what == DialogInput::Key) {
        if (ev.press.IsReturn() || ev.press.Shortcut('e') || ev.press.Is(Key::Escape)) {
            *itemHit = CommItem::kClose;
            return 1;
        }
        noRefuel = 0;
        if (commShip != NULL) {
            govt = commShip->govt;
            if (govt != -1) {
                if ((govtData[govt].flags2 & kGovtNotTalkative) != 0)
                    noRefuel = 1;
            }
        }
        if (!noRefuel) {
            if (ev.press.Shortcut('r')) {
                *itemHit = CommItem::kRequest;
                return 1;
            }
        }
        if (ev.press.Shortcut('g')) {
            *itemHit = CommItem::kGreet;
            return 1;
        }
    }
    if (what == DialogInput::Click) {
        where = ev.where;
        CommDialogUpdate();
        return ButtonItemHit(CommButtons().Track(where), itemHit);
    }
    return 0;
}

} // namespace

void DoCommDialog(short shipIndex)
{
    CommDialog().Run(shipIndex);
}

/*
 * A no raises the asking price by a thousand for next time, and -1 means the
 * player could not have paid it anyway.
 */
// FUNCTION: EVNOVA 0x0047f9c0
// MAC: _DoShipCommPayment i386 0x000920f3 ppc 0x0009dd38
short DoShipCommPayment(void)
{
    short answer;

    CommDialogUpdate();
    haggleVal = initialHaggleVal;
    answer = DoHaggleDialog(0, 0x23);
    if (shipData->credits >= haggleVal) {
        if (answer == 1) {
            shipData->credits -= haggleVal;
            statusRedraw[kRedrawCargo] = 1;
            return 1;
        }
        initialHaggleVal += 1000;
        return 0;
    }
    return -1;
}

// FUNCTION: EVNOVA 0x0047fb70
// MAC: _CommDialogUpdate i386 0x000903f5 ppc 0x0009c014
void CommDialogUpdate(void)
{
    Rect box;
    Rect textBox;
    const UI::TextSpec grey = { UI::Style::Small, rgbMedGrey };
    const UI::TextSpec white = { UI::Style::Small, UI::kWhite };

    UI::Painter p(UI::Surface::Load());

    p.Fill(DialogPortBox(commDialog), UI::kBlack);
    if (commBackgroundPic != NULL)
        p.Picture(commBackgroundPic, DialogPortBox(commDialog));
    CommButtons().Draw(p, -1);
    box = ItemBox(commDialog, CommItem::kPicture);
    if (commShipPic != NULL)
        p.Picture(commShipPic, box);
    box = ItemBox(commDialog, CommItem::kShipInfo);
    p.Fill(box, UI::kBlack);
    p.Text(box.left, (box.top + 12), IndStringRaw(kGameStrList, 0xc3), grey);
    p.Text((box.left + 0x23), (box.top + 12), shipClassStr, white);
    if (!shipGovtStr.empty()) {
        p.Text((box.left + 0x23), (box.top + 0x19), "(", white);
        p.Text(shipGovtStr, white);
        p.Text(")", white);
    }
    if (ExtendedIsThreatToPlayer(commShip)) {
        p.Text(box.left, (box.top + 0x28), IndStringRaw(kGameStrList, 0xc4), grey);
        p.Text("  ", grey);
        p.Text(IndStringRaw(kGameStrList, 0xae), { UI::Style::Small, redRGB, true });
    } else if (commShip->parentShip == 0 && releaseCommEscort == 0) {
        p.Text(box.left, (box.top + 0x28), IndStringRaw(kGameStrList, 0xc4), grey);
        p.Text((box.left + 0x23), (box.top + 0x28), IndStringRaw(kGameStrList, commShip->hired != 0 ? 0xa6 : 0xa8),
               { UI::Style::Small, brightGreen });
    }
    box = ItemBox(commDialog, CommItem::kResponse);
    InsetRect(&box, 1, 1);
    p.Fill(box, UI::kBlack);
    textBox = box;
    InsetRect(&textBox, 4, 2);
    CopyCField(briefingTextPtr, kLongTextSize, commResponseString.c_str(), commResponseString.size());
    MungeBriefing(0, -1);
    p.TextBox(textBox, briefingTextPtr, strlen(briefingTextPtr), white, UI::kBlack);
    LoadPageToDialog(commDialog);
}

/*
 * Which key reaches button 2 depends on whether the target hates the player;
 * button 3 is demand-tribute while the stellar is undominated and release once
 * it is, the release being refused outright for stellars carrying the second
 * flags2 bit.
 */

/* SpriteWorld's FrameRec, head only: the cel's rect sits at +0x22 */

/* SpriteWorld's SpriteRec, only the three fields the stellar scan reads */


#define kCommDlogID      0x3f1
#define kCommPictID      0x2140
#define kGovtNameList    0x44c
#define kTributeList     0xbba

namespace {

// FUNCTION: EVNOVA 0x00480030
// MAC: _DoPlanetCommDialog i386 0x00096949 ppc 0x000a25ac
/* Hailing a planet: bribe it for landing, demand tribute, or release it once dominated. */
class PlanetCommDialog final : public GameDialog {
public:
    void Run();

private:
    void Hit(short item) override;
    static Boolean Filter(DialogPtr unused, const DialogEvent &ev, short *itemHit);
};

void PlanetCommDialog::Run()
{
    short n;

    if (screenFaded)
        return;
    if (shipData->targetStellar == -1)
        return;
    if ((stellarData[shipData->targetStellar].flags & kSpobUninhabited) != 0) {
        PlaySound(beepSnd[3], 1, gSoundVolume, gSoundVolume);
        return;
    }
    responseRandom = Rand(5);
    adviceRandom = adviceDisasterRandom = -1;
    commShip = NULL;
    n = (shipData->credits * 0.000001);
    if (n <= 0)
        n = 1;
    initialHaggleVal = Rand(n) * 1000 + 3000;
    if (stellarData[shipData->targetStellar].govt != -1
        && (govtData[stellarData[shipData->targetStellar].govt].flags & kGovtGreedy) != 0)
        initialHaggleVal *= 1.5;
    if (initialHaggleVal > shipData->credits * 0.333)
        initialHaggleVal = (shipData->credits * 0.333);
    initialHaggleVal /= 1000;
    initialHaggleVal *= 1000;
    if (initialHaggleVal > 900000)
        initialHaggleVal = 900000;
    if (initialHaggleVal < 1000)
        initialHaggleVal = 1000;
    hasDemandedTribute = 0;
    if (!LoadPluginStringOver(stellarData[shipData->targetStellar].type + 7000, stellarTypeStr))
        stellarTypeStr = IndStringRaw(kGovtNameList, stellarData[shipData->targetStellar].type + 1);
    PlaySound(beepSnd[4], 1, gSoundVolume, gSoundVolume);
    ShowTheCursor();
    Picture backdrop(commBackgroundPic);
    dialog.Open(kCommDlogID, PlanetCommDialogUpdate, Filter, &commDialog);
    if (!dialog.IsOpen())
        return;
    if (stellarData[shipData->targetStellar].minStatus == 0x7fff)
        hatesPlayer = 1;
    else if (playerRecord[shipData->curSystem] >= stellarData[shipData->targetStellar].minStatus
             || stellarData[shipData->targetStellar].minStatus == (short)0x8001)
        hatesPlayer = 0;
    else
        hatesPlayer = 1;
    if (hatesPlayer && stellarData[shipData->targetStellar].govt != -1) {
        if (PlayerBlessedByGovt(stellarData[shipData->targetStellar].govt, 1))
            hatesPlayer = 0;
        else if (govtData[stellarData[shipData->targetStellar].govt].iffScrambled != 0)
            hatesPlayer = 0;
    }
    willTakeBribe = 0;
    if (bribeRandom < 0)
        bribeRandom = Rand(100);
    if (bribeRandom > 30) {
        if (stellarData[shipData->targetStellar].govt == -1)
            willTakeBribe = 1;
        else if ((govtData[stellarData[shipData->targetStellar].govt].flags & kGovtPlanetsBribable) != 0)
            willTakeBribe = 1;
    }
    if (stellarData[shipData->targetStellar].govt != -1
        && (govtData[stellarData[shipData->targetStellar].govt].flags & kGovtGreedy) != 0)
        willTakeBribe = 1;
    if ((stellarData[shipData->targetStellar].flags & kSpobUninhabited) != 0)
        LoadResponse(1);
    else if (!hatesPlayer || stellarData[shipData->targetStellar].dominated != 0) {
        LoadStellarResponse(0);
        commResponseString = UpToNul(commResponseString) + SpobName(shipData->targetStellar) + ".";
    } else
        LoadResponse(2);
    commDialogMode = 1;
    backdrop.Load(kCommPictID);
    FlushEvents(1, 0); /* BUG: event kinds passed as masks: the Mac flushes no key events */
    FlushEvents(2, 0);
    FlushEvents(3, 0);
    FlushEvents(4, 0);
    FlushEvents(5, 0);
    FlushEvents(everyEvent - diskMask, 0);
    RedrawDialog(commDialog);
    PlanetCommDialogUpdate();

    Loop();

    PlaySound(beepSnd[2], 1, gSoundVolume, gSoundVolume);
    dialog.Close();
    backdrop.Release();
    gSpeedMult = 0;
    RedrawStatus(1);
}

void PlanetCommDialog::Hit(short item)
{
    std::string text;
    short i;
    short n;

    if (item == PlanetCommItem::kClose)
        done = 1;
    if (item == PlanetCommItem::kGreet || item == PlanetCommItem::kDemand) {
        PlanetCommButtons().DrawOnDialog(-1);
        LoadResponse(1);
        PlaySound(beepSnd[1], 1, gSoundVolume, gSoundVolume);
        if (item == PlanetCommItem::kGreet) {
            if (hatesPlayer
                && stellarData[shipData->targetStellar].dominated == 0) {
                if (willTakeBribe != 0) {
                    LoadStellarResponse(8);
                    PlanetCommDialogUpdate();
                    haggleVal = initialHaggleVal;
                    i = DoHaggleDialog(0, 0x23);
                    PlaySound(beepSnd[1], 1, gSoundVolume,
                              gSoundVolume);
                    if (shipData->credits >= haggleVal) {
                        if (i == 1) {
                            dockPermission = 0x2ef;
                            dockTarget = shipData->targetStellar;
                            shipData->aiTimer = 0;
                            text = FromNameField(shipName);
                            text += ", ";
                            if ((stellarData[shipData->targetStellar].flags
                                 & kSpobIsStation) != 0)
                                text += IndString(kGameStrList, 0x5f);
                            else
                                text += IndString(kGameStrList, 0x62);
                            text += " ";
                            text += IndString(kGameStrList, 0x64);
                            DisplayComm(text, 0xfa);
                            shipData->credits -= haggleVal;
                            statusRedraw[kRedrawCargo] = 1;
                            willTakeBribe = 0;
                            done = 1;
                        } else {
                            willTakeBribe = 0;
                            bribeRandom = 0;
                            initialHaggleVal += 1000;
                            LoadStellarResponse(6);
                            PlanetCommDialogUpdate();
                        }
                    } else {
                        LoadStellarResponse(4);
                        PlanetCommDialogUpdate();
                    }
                    RedrawDialog(commDialog);
                } else {
                    LoadStellarResponse(9);
                    PlanetCommDialogUpdate();
                }
            } else {
                if (!hatesPlayer)
                    LoadResponse(9);
                else
                    LoadStellarResponse(4);
                RedrawDialog(commDialog);
            }
        }
        if (item == PlanetCommItem::kDemand) {
            if ((stellarData[shipData->targetStellar].flags2 & kSpobAlwaysDominated) == 0) {
                if (stellarData[shipData->targetStellar].dominated != 0) {
                    if ((stellarData[shipData->targetStellar].flags & kSpobIsStation) != 0)
                        commResponseString = IndStringRaw(kTributeList, 0x25);
                    else
                        commResponseString = IndStringRaw(kTributeList, 0x24);
                    dockPermission = 0;
                    dockTarget = -1;
                    stellarData[shipData->targetStellar].dominated = 0;
                    if (stellarData[shipData->targetStellar].defCount > 1000) {
                        if (stellarData[shipData->targetStellar].defCount > 10000)
                            stellarData[shipData->targetStellar].defWaveSize =
                                stellarData[shipData->targetStellar].defCount / 10 - 1000;
                        else
                            stellarData[shipData->targetStellar].defWaveSize =
                                stellarData[shipData->targetStellar].defCount / 10 - 100;
                    } else
                        stellarData[shipData->targetStellar].defWaveSize = stellarData[shipData->targetStellar].defCount;
                    if (playerRecord[shipData->curSystem]
                            >= stellarData[shipData->targetStellar].minStatus
                        && stellarData[shipData->targetStellar].minStatus > (short)0x8001
                        && stellarData[shipData->targetStellar].minStatus != 0x7fff)
                        playerRecord[shipData->curSystem] =
                            stellarData[shipData->targetStellar].minStatus - 1;
                    crashlog_mission_bit_set(
                        "releasing stellar",
                        (char *)stellarData[shipData->targetStellar].name, 1, shipData->targetStellar + kFirstResourceID,
                        stellarData[shipData->targetStellar].onRelease);
                    EvalMissionBitSetString(stellarData[shipData->targetStellar].onRelease);
                    RedrawDialog(commDialog);
                } else {
                    hatesPlayer = 1;
                    if (playerRecord[shipData->curSystem]
                            >= stellarData[shipData->targetStellar].minStatus
                        && stellarData[shipData->targetStellar].minStatus > (short)0x8001
                        && stellarData[shipData->targetStellar].minStatus != 0x7fff)
                        playerRecord[shipData->curSystem] =
                            stellarData[shipData->targetStellar].minStatus - 1;
                    SlapWithPenalty(shipData->curSystem,
                                 stellarData[shipData->targetStellar].govt, 3, -1);
                    if (playerKills < gameRules.legal.dominateKills && !cheatsActive) {
                        LoadStellarResponse(1);
                        RedrawDialog(commDialog);
                    } else if (hasDemandedTribute
                               || stellarData[shipData->targetStellar].defWaveSize > 0
                               || stellarData[shipData->targetStellar].defenseActive != 0) {
                        LoadStellarResponse(2);
                        RedrawDialog(commDialog);
                        if (stellarData[shipData->targetStellar].defenseActive == 0) {
                            for (i = 0; i <= 4; i++)
                                SlapWithPenalty(shipData->curSystem,
                                             stellarData[shipData->targetStellar].govt, 3, -1);
                            if (stellarData[shipData->targetStellar].defCount <= 1000) {
                                n = stellarData[shipData->targetStellar].defWaveSize;
                                stellarData[shipData->targetStellar].defWaveSize = 0;
                            } else {
                                stellarData[shipData->targetStellar].defWaveSize -=
                                    stellarData[shipData->targetStellar].defCount % 10;
                                n = stellarData[shipData->targetStellar].defCount % 10;
                                if (stellarData[shipData->targetStellar].defWaveSize < 0) {
                                    n += stellarData[shipData->targetStellar].defWaveSize;
                                    stellarData[shipData->targetStellar].defWaveSize = 0;
                                }
                            }
                            for (i = 0; i < n; i++)
                                SpawnStellarDefenseShip(shipData->targetStellar);
                        }
                    } else {
                        for (i = 0; i <= 4; i++)
                            SlapWithPenalty(shipData->curSystem,
                                         stellarData[shipData->targetStellar].govt, 3, -1);
                        if ((stellarData[shipData->targetStellar].flags & kSpobIsStation) != 0)
                            commResponseString = IndStringRaw(kTributeList, 0x1b);
                        else
                            commResponseString = IndStringRaw(kTributeList, 0x1a);
                        dockPermission = 0;
                        dockTarget = -1;
                        ((char *)personData)[0x1e46f8] = 1;
                        stellarData[shipData->targetStellar].dominated = 1;
                        stellarData[shipData->targetStellar].daysDominated = 0;
                        crashlog_mission_bit_set(
                            "dominating stellar",
                            (char *)stellarData[shipData->targetStellar].name, 1, shipData->targetStellar + kFirstResourceID,
                            stellarData[shipData->targetStellar].onDominate);
                        EvalMissionBitSetString(stellarData[shipData->targetStellar].onDominate);
                        RedrawDialog(commDialog);
                    }
                    hasDemandedTribute = 1;
                }
            }
        }
        RedrawDialog(commDialog);
    }
}

// FUNCTION: EVNOVA 0x00481140
// MAC: _PlanetCommFilter i386 0x000911a9 ppc 0x0009cc58
Boolean PlanetCommDialog::Filter(DialogPtr unused, const DialogEvent &ev, short *itemHit)
{
    Point where;
    DialogInput what;

    what = ev.what;
    if (what == DialogInput::Key) {
        if (ev.press.IsReturn() || ev.press.Shortcut('e') || ev.press.Is(Key::Escape)) {
            *itemHit = PlanetCommItem::kClose;
            return 1;
        }
        if (ev.press.Shortcut('o') || ev.press.Shortcut('b')) {
            if (hatesPlayer != 0) {
                *itemHit = PlanetCommItem::kGreet;
                return 1;
            }
        }
        if (ev.press.Shortcut('g')) {
            if (hatesPlayer == 0) {
                *itemHit = PlanetCommItem::kGreet;
                return 1;
            }
        }
        if (ev.press.Shortcut('d') || ev.press.Shortcut('t')) {
            if (stellarData[shipData->targetStellar].dominated == 0) {
                *itemHit = PlanetCommItem::kDemand;
                return 1;
            }
        }
        if (ev.press.Shortcut('r')) {
            if (stellarData[shipData->targetStellar].dominated != 0 &&
                (stellarData[shipData->targetStellar].flags2 & kSpobAlwaysDominated) == 0) {
                *itemHit = PlanetCommItem::kDemand;
                return 1;
            }
        }
    }
    if (what == DialogInput::Click) {
        where = ev.where;
        PlanetCommDialogUpdate();
        return ButtonItemHit(PlanetCommButtons().Track(where), itemHit);
    }
    return 0;
}

} // namespace

void DoPlanetCommDialog(short stellar)
{
    PlanetCommDialog().Run();
}

// FUNCTION: EVNOVA 0x004812c0
// MAC: _PlanetCommDialogUpdate i386 0x00090a98 ppc 0x0009c618
void PlanetCommDialogUpdate(void)
{
    Rect box;
    Rect textBox;
    RGBColor rgbGold;
    short i;
    short spriteWidth;
    short spriteHeight;
    const UI::TextSpec grey = { UI::Style::Small, rgbMedGrey };
    const UI::TextSpec white = { UI::Style::Small, UI::kWhite };

    rgbGold = { 0xff, 0x66, 0 };

    UI::Painter p(UI::Surface::Load());

    p.Fill(DialogPortBox(commDialog), UI::kBlack);
    if (commBackgroundPic != NULL)
        p.Picture(commBackgroundPic, DialogPortBox(commDialog));
    PlanetCommButtons().Draw(p, -1);
    box = ItemBox(commDialog, PlanetCommItem::kResponse);
    InsetRect(&box, 1, 1);
    p.Fill(box, UI::kBlack);
    textBox = box;
    InsetRect(&textBox, 4, 2);
    p.TextBox(textBox, UpToNul(commResponseString), white, UI::kBlack);
    box = ItemBox(commDialog, PlanetCommItem::kPicture);
    for (i = 0; i < kStellarSprites; i++) {
        if (stellarSprite[i]->isVisible != 0 &&
            stellarSprite[i]->userData == shipData->targetStellar) {
            spriteWidth = GetSpriteXSize(stellarSprite[i]);
            spriteHeight = GetSpriteYSize(stellarSprite[i]);
            break;
        }
    }
    if (i < kStellarSprites) {      /* no sprite shows this stellar: no picture */
        textBox.left = textBox.right = (box.left + box.right) / 2;
        textBox.top = textBox.bottom = (box.top + box.bottom) / 2;
        InsetRect(&textBox, -spriteWidth / 2, -spriteHeight / 2);
        {
            UI::Painter work{UI::Surface(View::UIWork())};

            work.Copy(UI::Surface::Load(), textBox, textBox);
            work.Sprite(BlitPixieRLEDrawProc, stellarSprite[i]->curFrameP, stellarSprite[i]->curFrameP->frameRect,
                        textBox);
        }
        p.Copy(UI::Surface(View::UIWork()), textBox, textBox);
    }
    box = ItemBox(commDialog, PlanetCommItem::kPlanetInfo);
    p.Text(box.left, (box.top + 12), FromPascal(stellarData[shipData->targetStellar].name), white);
    p.Text(box.left, (box.top + 0x1a), stellarTypeStr, grey);
    if (stellarData[shipData->targetStellar].flags & kSpobUninhabited) {
        p.Text(box.left, (box.top + 0x2a), IndStringRaw(kGameStrList, 0xc4), grey);
        p.Text("  ", grey);
        p.Text(IndStringRaw(kGameStrList, 0xaa), { UI::Style::Small, rgbLightGrey });
    } else if (stellarData[shipData->targetStellar].dominated != 0) {
        p.Text(box.left, (box.top + 0x2a), IndStringRaw(kGameStrList, 0xc4), grey);
        p.Text("  ", grey);
        p.Text(IndStringRaw(kGameStrList,
                            stellarData[shipData->targetStellar].flags2 & kSpobAlwaysDominated ? 0xab : 0xac),
               { UI::Style::Small, brightGreen });
    } else if (hatesPlayer != 0) {
        p.Text(box.left, (box.top + 0x2a), IndStringRaw(kGameStrList, 0xc4), grey);
        p.Text("  ", grey);
        if (playerRecord[shipData->curSystem] >= 0)
            p.Text(IndStringRaw(kGameStrList, 0xad), { UI::Style::Small, rgbGold, true });
        else
            p.Text(IndStringRaw(kGameStrList, 0xae), { UI::Style::Small, redRGB, true });
    }
    LoadPageToDialog(commDialog);
}

#define kAdviceNone         175
#define kAdviceWants        176
#define kAdviceCheap        177
#define kAdviceDear         178
#define kAdviceHeard        179
#define kAdviceDestroyed    180
#define kAdviceThe          60
#define kAdviceRunningOut   181
#define kAdviceSoon         182
#define kAdviceRising       185
#define kAdviceFalling      186

#define kResponseStrings    3000
#define kResponseAdvice     46
#define kGovtStrings        7000
#define kGovtStride         10
#define kGovtPluginLow      10010
#define kGovtPluginHigh     10015
#define kGovtAdviceLow      1
#define kGovtAdviceHigh     6

#define kDudeStrings        7500
#define kDudeStringMask     0x0fff
#define kPersPlugin         15000
#define kPersStrings        7100

/* the price levels CalcPortDemand reports as kDemandLow or kDemandHigh, so a
   stellar with none of them set can never produce a price tip */
#define kSpobDemandExtremes (kSpobDemandLow0 | kSpobDemandHigh0 | \
                             kSpobDemandLow1 | kSpobDemandHigh1 | \
                             kSpobDemandLow2 | kSpobDemandHigh2 | \
                             kSpobDemandLow3 | kSpobDemandHigh3 | \
                             kSpobDemandLow4 | kSpobDemandHigh4 | \
                             kSpobDemandLow5 | kSpobDemandHigh5)

#define kNewsCount          0x100
#define kAdviceVariants     3


// FUNCTION: EVNOVA 0x004819d0
// MAC: _LoadAdvice i386 0x0009133c ppc 0x0009ce20
void LoadAdvice(void)
{
    std::string advice;
    std::string entry;
    short cargo;
    short which;
    short i;
    short count;
    short strCount = 0;
    short demand;
    short d;
    Handle h;

    adviceString = IndStringRaw(kGameStrList, kAdviceNone);
    which = -1;
    if (commShip->dude != -1
        && (dudeData[commShip->dude].adviceFlags & kDudeInfoAny) != 0) {
        for (;;) {
            which = Rand(4);
            if (which == 0
                && (dudeData[commShip->dude].adviceFlags & kDudeInfoPrices) != 0)
                break;
            else if (which == 1
                     && (dudeData[commShip->dude].adviceFlags & kDudeInfoDisasters) != 0)
                break;
            else if (which == 2
                     && (dudeData[commShip->dude].adviceFlags & kDudeInfoAdvice) != 0)
                break;
            else if (which == 3
                     && (dudeData[commShip->dude].adviceFlags & kDudeInfoGovtHail) != 0)
                break;
        }
    }
    if (commShip->persType != -1
        && (personData[commShip->persType].flags & kPersShowsDisasters) != 0
        && personData[commShip->persType].commQuote == -1)
        which = 1;

    if (which == 0) {
        count = 0;
        for (i = 0; i < kMaxStellars; i++) {
            if (stellarData[i].loaded != 0
                && (stellarData[i].flags & (kSpobCanLand | kSpobTradeCenter)) != 0
                && (stellarData[i].flags & kSpobUninhabited) == 0
                && (stellarData[i].flags & kSpobDemandExtremes) != 0)
                count++;
        }
        if (count > 0) {
            do {
                cargo = Rand(kCargoTypes);
                i = Rand(kMaxStellars);
                if (stellarData[i].loaded != 0
                    && (stellarData[i].flags & (kSpobCanLand | kSpobTradeCenter)) != 0
                    && (stellarData[i].flags & kSpobUninhabited) == 0) {
                    d = CalcPortDemand(cargo, stellarData[i].flags);
                    if (d != kDemandLow && d != kDemandHigh)
                        i = -1;
                } else
                    i = -1;
            } while (i == -1);
            if (stellarData[i].loaded != 0
                && (stellarData[i].flags & (kSpobCanLand | kSpobTradeCenter)) != 0
                && (stellarData[i].flags & kSpobUninhabited) == 0) {
                demand = CalcPortDemand(cargo, stellarData[i].flags);
                advice = TextF("%s %s %s %s.", SpobName(i).c_str(), IndString(kGameStrList, kAdviceWants).c_str(),
                               IndString(kGameStrList, demand == kDemandLow ? kAdviceCheap : kAdviceDear).c_str(),
                               UpToNul(lcCargoName[cargo]).c_str());
                adviceString = advice;
            }
        } else {
            adviceString = IndStringRaw(kGameStrList, kAdviceNone);
        }
    }

    if (which == 1) {
        count = 0;
        for (i = 0; i < kNewsCount; i++) {
            if (disasterData[i].countdown > 1)
                count++;
        }
        i = -1;
        if (count == 1) {
            for (i = 0; i < kNewsCount; i++) {
                if (disasterData[i].countdown > 1)
                    break;
            }
        } else if (count > 1) {
            do {
                i = Rand(kNewsCount);
            } while (disasterData[i].countdown <= 1);
        }
        if (i != -1) {
            if (disasterData[i].stellarID >= 0
                && disasterData[i].stellarID < kMaxStellars) {
                advice = TextF("%s %s %s, %s %s %s %s.", IndString(kGameStrList, kAdviceHeard).c_str(),
                               IndString(kGameStrList, (stellarData[disasterData[i].stellarID].flags & kSpobIsStation)
                                                           ? kAdviceDestroyed : kAdviceThe).c_str(),
                               SpobName(disasterData[i].stellarID).c_str(),
                               IndString(kGameStrList, kAdviceRunningOut).c_str(),
                               UpToNul(TableEntry(lcCargoName, disasterData[i].commodity)).c_str(),
                               IndString(kGameStrList, Rand(kAdviceVariants) + kAdviceSoon).c_str(),
                               IndString(kGameStrList, disasterData[i].amount < 0 ? kAdviceRising
                                                                                  : kAdviceFalling).c_str());
                adviceString = advice;
            } else {
                adviceString = IndStringRaw(kGameStrList, kAdviceNone);
            }
        }
    }

    if (which == 2) {
        h = GetResource(kStringListType,
                        ((dudeData[commShip->dude].adviceFlags
                                 & kDudeStringMask) + kDudeStrings));
        if (h != NULL) {
            LockAHandle(h);
            strCount = SwapEndianShort((const unsigned short *)*h);
            ReleaseResource(h);
        }
        if (strCount > 0) {
            entry = IndStringRaw((dudeData[commShip->dude].adviceFlags & kDudeStringMask) + kDudeStrings,
                                 Rand((adviceRandom % strCount + 1)) + 1);
            if (!entry.empty()) {
                /* the entry's bytes, then two NULs (one when it fills 255) */
                memcpy(parseBuffer, entry.data(), entry.size());
                parseBuffer[entry.size()] = 0;
                if (entry.size() < 255)
                    parseBuffer[entry.size() + 1] = 0;
                ParseTextDescription();
                adviceString.assign(parseBuffer, strnlen(parseBuffer, kLongTextSize));
            } else {
                adviceString = IndStringRaw(kGameStrList, kAdviceNone);
            }
        }
    }

    if (which == 3) {
        if (AIIsTrader(commShip->aiType)) {
            if (!LoadPluginStringOver((commShip->govt * kGovtStride
                                              + kGovtPluginLow + responseRandom),
                                      adviceString))
                adviceString = IndStringRaw(kGovtStrings + commShip->govt, responseRandom + kGovtAdviceLow);
        } else {
            if (!LoadPluginStringOver((commShip->govt * kGovtStride
                                              + kGovtPluginHigh + responseRandom),
                                      adviceString))
                adviceString = IndStringRaw(kGovtStrings + commShip->govt, responseRandom + kGovtAdviceHigh);
        }
    }

    /* marked with '*', or too short: empty, or a NUL as its first or second character */
    if (adviceString.empty() || adviceString[0] == '*' || adviceString[0] == '\0'
        || (adviceString.size() >= 2 && adviceString[1] == '\0'))
        adviceString = IndStringRaw(kResponseStrings, responseRandom + kResponseAdvice);

    if (commShip->persType != -1
        && personData[commShip->persType].commQuote >= 1
        && !LoadPluginStringOver((personData[commShip->persType].commQuote
                                         + kPersPlugin),
                                 adviceString))
        adviceString = IndStringRaw(kPersStrings, personData[commShip->persType].commQuote);
}


#define kHaggleMission   0
#define kHaggleTrade     1
#define kHaggleCapture   2
#define kHaggleTradeStr  0xbd
#define kHaggleCaptureA  0xbb
#define kHaggleCaptureB  0xbc
#define kTextInsetH      4
#define kTextBaseline    0xc

#define kHaggleDlogID     0x3f0
#define kHagglePictID    0x2142
#define kHaggleRaise          1
#define kHaggleLower          2
#define kHaggleChanceMax    100
#define kHaggleRound        100

namespace {

// FUNCTION: EVNOVA 0x00482280
// MAC: _DoHaggleDialog i386 0x00091e67 ppc 0x0009d9e4
/* The haggle dialog: the price can be haggled once if the opening roll allowed it. */
class HaggleDialog final : public GameDialog {
public:
    short Run(Boolean raise, short chance);

private:
    void Hit(short item) override;
    static Boolean Filter(DialogPtr unused, const DialogEvent &ev, short *itemHit);

    Boolean canHaggle = 0;  /* the one haggle is still allowed */
    short result = 0;       /* 1 accepted, 2 the haggle was refused */
};

short HaggleDialog::Run(Boolean raise, short chance)
{
    if (raise != 0)
        haggleMode = kHaggleRaise;
    else
        haggleMode = kHaggleLower;
    if (Rand(kHaggleChanceMax) <= chance)
        canHaggle = 1;
    else
        canHaggle = 0;

    Picture backdrop(haggleBackgroundPic);
    dialog.Open(kHaggleDlogID, HaggleDialogUpdate, Filter, &haggleDialog);
    if (!dialog.IsOpen())
        return 0;

    backdrop.Load(kHagglePictID);
    HaggleDialogUpdate();
    FlushEvents(everyEvent - diskMask, 0);
    Loop();

    dialog.Close();
    backdrop.Release();
    return result;
}

void HaggleDialog::Hit(short item)
{
    int32_t conv;

    if (item == HaggleItem::kAccept) {
        HaggleButtons().DrawOnDialog(-1);
        if (result != 2)
            result = 1;
        done = 1;
    }
    if (item == HaggleItem::kCounter) {
        if (canHaggle != 0) {
            if (haggleMode == kHaggleRaise)
                haggleVal *= 1.33;
            if (haggleMode == kHaggleLower)
                haggleVal *= 0.75;
            conv = haggleVal;
            conv *= 0.01;
            haggleVal = conv * kHaggleRound;
            HaggleDialogUpdate();
            canHaggle = 0;
            result = 1;
        } else {
            result = 2;
            done = 1;
        }
        HaggleButtons().DrawOnDialog(-1);
    }
}

constexpr KeyItem kHaggleKeys[] = { { 'a', HaggleItem::kAccept }, { 'l', HaggleItem::kCounter } };

// FUNCTION: EVNOVA 0x004825d0
// MAC: _HaggleFilter i386 0x00091d9d ppc 0x0009d8e8
Boolean HaggleDialog::Filter(DialogPtr unused, const DialogEvent &ev, short *itemHit)
{
    Point where;

    if (ev.what == DialogInput::Key) {
        if (ev.press.IsReturn()) {
            *itemHit = HaggleItem::kAccept;
            return 1;
        }
        if (KeyItemHit(ev.press, kHaggleKeys, itemHit))
            return 1;
    }
    if (ev.what == DialogInput::Click) {
        where = ev.where;
        HaggleDialogUpdate();
        return ButtonItemHit(HaggleButtons().Track(where), itemHit);
    }
    return 0;
}

} // namespace

short DoHaggleDialog(Boolean raise, short chance)
{
    return HaggleDialog().Run(raise, chance);
}

// FUNCTION: EVNOVA 0x004826a0
// MAC: _HaggleDialogUpdate i386 0x00091b65 ppc 0x0009d6ac
void HaggleDialogUpdate(void)
{
    Rect box;
    const UI::TextSpec white = { UI::Style::Small, UI::kWhite };

    UI::Painter p(UI::Surface::Load());

    p.Fill(DialogPortBox(haggleDialog), UI::kBlack);
    if (haggleBackgroundPic != NULL)
        p.Picture(haggleBackgroundPic, DialogPortBox(haggleDialog));
    box = ItemBox(haggleDialog, HaggleItem::kText);
    p.Pen(box.left + kTextInsetH, box.top + kTextBaseline);
    if (haggleMode == kHaggleMission) {
        p.Text("The pay for having completed this mission is ", white);
    } else if (haggleMode == kHaggleTrade) {
        p.Text(IndStringRaw(kGameStrList, kHaggleTradeStr), white);
        p.Text(" ", white);
    } else if (haggleMode == kHaggleCapture) {
        if (shipData->targetShip != -1)
            p.Text(IndStringRaw(kGameStrList, kHaggleCaptureA), white);
        else
            p.Text(IndStringRaw(kGameStrList, kHaggleCaptureB), white);
        p.Text(" ", white);
    }
    p.Text(CommaNumber(haggleVal), white);
    p.Text(" ", white);
    if (haggleVal > 1)
        p.Text(creditsString, white);
    else
        p.Text(creditString, white);
    p.Text(".", white);
    HaggleButtons().Draw(p, -1);
    LoadPageToDialog(haggleDialog);
}

/*
 * The two STR# fetches behind the haggle dialog (win 0x004828c0
 * and 0x00482910).
 *
 * Each haggler owns five consecutive strings in its list, so an index scales
 * by five against a per-game base. The first fetch splits at 0x25 because the
 * greetings ran past one STR#'s 255 entries and continue in the next.
 */

#define kHaggleStride       5
#define kHaggleSplit        0x25
#define kHaggleGreetHigh    (kResponseStrings + 1)
#define kHaggleHighBias     -0xbd

// FUNCTION: EVNOVA 0x004828c0
// MAC: _LoadResponse i386 0x00090a0b ppc 0x0009c590
void LoadResponse(short which)
{
    if (which <= kHaggleSplit)
        commResponseString = IndStringRaw(kResponseStrings, which * kHaggleStride + responseRandom + 1);
    else
        commResponseString = IndStringRaw(kHaggleGreetHigh, which * kHaggleStride + responseRandom + kHaggleHighBias);
}

// FUNCTION: EVNOVA 0x00482910
// MAC: _LoadStellarResponse i386 0x00090a65 ppc 0x0009c5ec
void LoadStellarResponse(short which)
{
    commResponseString = IndStringRaw(kTributeList, which * kHaggleStride + responseRandom + 1);
}

/*
 * Note the fifth button reports 6, not 5, so the mapping is a chain of
 * explicit tests rather than an offset.
 */



#define kMinShipCredits      1000
#define kOddsJitter            11
#define kOddsJitterMid          5

/* only the plunder-class word is read here; stride from the mac's dudeData */

#define kPlunderDlogID 0x3f3
#define kPlunderPictID 0x2143

namespace {

// FUNCTION: EVNOVA 0x00482940
// MAC: _DoPlunderDialog i386 0x0009302b ppc 0x0009ef7c
/* Plundering a disabled ship. Each take raises the risk, and the hit after a take can blow the ship up. */
class PlunderDialog final : public GameDialog {
public:
    void Run();

private:
    void Hit(short item) override;
    static Boolean Filter(DialogPtr unused, const DialogEvent &ev, short *itemHit);

    short risk;             /* percent chance the hit after a take blows the ship up */
    Boolean risky = 0;      /* the last hit took something */
};

void PlunderDialog::Run()
{
    short pers;
    char c;
    short avail;
    short count;
    short j;
    short i;
    short qty;
    short outfit;
    std::string text;

    risk = Rand(26) + 15;
    SetPlunderValues();

    pers = shipData[shipData->targetShip].persType;
    if (pers != -1 && personData[pers].grantClass > 0 && personData[pers].grantProb > 0
        && personData[pers].grantCount > 0
        && Rand(100) + 1 <= personData[pers].grantProb) {
        count = 0;
        for (i = 0; i < kMaxOutfits; i++) {
            if (outfitSystem[i].itemClass == personData[pers].grantClass
                && HasMaxOfItem(i, 0, 0) == 0)
                count++;
        }
        if (count > 0) {
            do {
                outfit = Rand(kMaxOutfits);
            } while (outfitSystem[outfit].itemClass != personData[pers].grantClass
                     || HasMaxOfItem(outfit, 0, 0) != 0);
            qty = ((Rand(51) + 50) * personData[pers].grantCount / 100.0);
            if (qty <= 0)
                qty = 1;
            ShipStatsToSystemInfo();
            avail = ShipFreeMass();
            while (qty > 0 && outfitSystem[outfit].mass * qty > avail)
                qty--;
            if (qty > 0) {
                for (j = 0; j < qty; j++)
                    GrantOutfitItem(outfit);
                SystemInfoToShipStats();
                text = IndString(kGameStrList, 0x6a);
                if (qty == 1) {
                    c = tolower((unsigned char)lcOutfitName[outfit][0]);
                    if (c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u')
                        text += IndString(kGameStrList, 0x18a);
                    else
                        text += IndString(kGameStrList, 0x189);
                } else if (qty >= 2 && qty <= 10) {
                    text += IndString(kOrdinalsSTR, qty + kOrdinalsBase);
                } else {
                    text += NumText(qty);
                }
                text += " ";
                if (qty > 1)
                    text += lcPluralOutfitName[outfit];
                else
                    text += lcOutfitName[outfit];
                text += " ";
                text += IndString(kGameStrList, 0x6c);
                PlaySound(beepSnd[2], 1, gSoundVolume, gSoundVolume);
                DisplayComm(text, kCommFrames);
            }
        }
    }

    ShowTheCursor();
    Picture backdrop(plunderBackgroundPic);
    dialog.Open(kPlunderDlogID, PlunderDialogUpdate, Filter, &plunderDialog);
    if (!dialog.IsOpen())
        return;
    backdrop.Load(kPlunderPictID);
    PlunderDialogUpdate();
    FlushEvents(everyEvent - diskMask, 0);
    Loop();
    dialog.Close();
    backdrop.Release();
    ResetPlayerPrecalcedValues();
}

void PlunderDialog::Hit(short item)
{
    short i;
    short qty;
    short fuelSpace;
    short found;
    short govt;
    short type;
    CaptureUse use;
    Boolean ok2;
    std::string text;
    std::string initial;

    if (item == PlunderItem::kLeave) {
        risk = -1;
        risky = 0;
        PlunderDialogUpdate();
        PlaySound(beepSnd[2], 1, gSoundVolume, gSoundVolume);
        done = 1;
    }
    if (risky != 0 && Rand(100) <= risk) {
        shipData[shipData->targetShip].shield = 0;
        shipData[shipData->targetShip].armor = 0;
        shipData[shipData->targetShip].deathTimer = 0;
        PlaySound(beepSnd[2], 1, gSoundVolume, gSoundVolume);
        DisplayComm(IndString(kGameStrList, 0x71), kCommFrames);
        done = 1;
        return;
    }
    risky = 0;
    if (item == PlunderItem::kCargo) {
        PlunderDialogUpdate();
        if (salvageType != -1) {
            if (salvageQty > TotalFleetHolds() - TotalCargo(shipData))
                salvageQty = TotalFleetHolds() - TotalCargo(shipData);
            if (salvageQty <= 0) {
                PlaySound(beepSnd[2], 1, gSoundVolume, gSoundVolume);
                DisplayComm(IndString(kGameStrList, 0x72), kCommFrames);
            } else {
                text = TextF("%s %d%s%s %s %s", IndString(kGameStrList, 0x73).c_str(), salvageQty,
                             UpToNul(salvageQty == 1 ? tonString : tonsString).c_str(),
                             IndString(kGameStrList, 0x187).c_str(), UpToNul(lcCargoName[salvageType]).c_str(),
                             IndString(kGameStrList, 0x6c).c_str());
                PlaySound(beepSnd[2], 1, gSoundVolume, gSoundVolume);
                DisplayComm(text, kCommFrames);
                shipData->cargo[salvageType] += salvageQty;
                statusRedraw[kRedrawCargo] = 1;
                salvageQty = 0;
                salvageType = -1;
                RedrawDialog(plunderDialog);
            }
            salvageType = -1;
            risk *= 2.0;
            risky = 1;
        } else {
            PlaySound(beepSnd[3], 1, gSoundVolume, gSoundVolume);
        }
    }
    if (item == PlunderItem::kCredits) {
        PlunderDialogUpdate();
        if (salvageCredits > 0) {
            PlaySound(beepSnd[2], 1, gSoundVolume, gSoundVolume);
            text = TextF("%s %s %s", IndString(kGameStrList, 0x74).c_str(),
                         FromField(creditsCString, sizeof creditsCString).c_str(),
                         IndString(kGameStrList, 0x6c).c_str());
            DisplayComm(text, kCommFrames);
            shipData->credits += salvageCredits;
            risk *= 1.25;
            risky = 1;
            statusRedraw[kRedrawCargo] = 1;
            DrawStatus();
            salvageCredits = 0;
            RedrawDialog(plunderDialog);
        } else {
            PlaySound(beepSnd[3], 1, gSoundVolume, gSoundVolume);
        }
    }
    if (item == PlunderItem::kAmmo) {
        PlunderDialogUpdate();
        ShipStatsToSystemInfo();
        found = -1;
        if (salvageAmmoType != (SalvageAmmo)-1) {
            for (i = 0; i < kMaxOutfits; i++) {
                if (outfitSystem[i].modType[0] == OutfMod::Ammo
                    && salvageAmmoType == (SalvageAmmo)outfitSystem[i].modVal[0]) {
                    found = i;
                    break;
                }
            }
        }
        if (found != -1) {
            qty = 0;
            for (;;) {
                if (!(ShipFreeMass() >= outfitSystem[found].mass
                      && qty < salvageAmmoQty
                      && HasMaxOfItem(found, 0, 0) == 0))
                    break;
                shipData->weap[(short)salvageAmmoType].ammo++;
                qty++;
                ShipStatsToSystemInfo();
            }
            if (qty > 0) {
                text = IndString(kGameStrList, 0x73);
                text += " ";
                text += OrdinalText(qty, false);
                text += " ";
                if (qty > 1)
                    text += lcPluralOutfitName[found];
                else
                    text += lcOutfitName[found];
                text += " ";
                text += IndString(kGameStrList, 0x6c);
                PlaySound(beepSnd[2], 1, gSoundVolume, gSoundVolume);
                DisplayComm(text, kCommFrames);
            } else {
                PlaySound(beepSnd[2], 1, gSoundVolume, gSoundVolume);
                DisplayComm(IndString(kGameStrList, 0x75), kCommFrames);
            }
            statusRedraw[kRedrawWeap] = 1;
            risk *= 2.0;
            risky = 1;
            salvageAmmoQty = 0;
            salvageAmmoType = -1;
            RedrawDialog(plunderDialog);
        } else {
            PlaySound(beepSnd[3], 1, gSoundVolume, gSoundVolume);
        }
    }
    if (item == PlunderItem::kFuel) {
        PlunderDialogUpdate();
        if (salvageFuelQty > 0) {
            PlaySound(beepSnd[2], 1, gSoundVolume, gSoundVolume);
            fuelSpace = (shipData->FuelCapacity() - shipData->fuel);
            if (fuelSpace > salvageFuelQty)
                fuelSpace = salvageFuelQty;
            if (fuelSpace > 0) {
                shipData->fuel = shipData->fuel + fuelSpace;
                if (shipData->fuel >= shipData->FuelCapacity())
                    DisplayComm(fuelString[1], kCommFrames);
                else
                    DisplayComm(fuelString[2], kCommFrames);
            } else {
                DisplayComm(fuelString[3], kCommFrames);
            }
            statusRedraw[kRedrawFuel] = 1;
            DrawStatus();
            risk *= 1.5;
            risky = 1;
            salvageFuelQty = 0;
            RedrawDialog(plunderDialog);
        } else {
            PlaySound(beepSnd[3], 1, gSoundVolume, gSoundVolume);
        }
    }
    if (item == PlunderItem::kCapture) {
        PlunderDialogUpdate();
        govt = shipData[shipData->targetShip].govt;
        if (govt != -1 && (govtData[govt].flags & kGovtAlwaysDisabled) != 0)
            captureOdds = -1;
        if ((Rand(100) <= captureOdds || cheatsActive != 0)
            && captureOdds > 0) {
            if (Rand(10) == 0) {
                done = 1;
                shipData[shipData->targetShip].shield = 0;
                shipData[shipData->targetShip].armor = 0;
                shipData[shipData->targetShip].deathTimer = 0;
                DisplayComm(IndString(kGameStrList, 0x71), kCommFrames);
            } else {
                PlaySound(beepSnd[2], 1, gSoundVolume, gSoundVolume);
                if (CanHireEscorts() != 0) {
                    if (shipClass[shipData->type].crew > 0)
                        use = DoCapturedShipAssignmentDialog();
                    else
                        use = CaptureUse::Escort;
                    if (use == CaptureUse::Flagship) {
                        done = 1;
                        type = shipData[shipData->targetShip].type;
                        initial = FromPascal(shipClass[type].name, sizeof shipClass[type].name);
                        initial += ' ';
                        initial += (char)(Rand(9) + '1');
                        initial += (char)(Rand(9) + '1');
                        initial += (char)(Rand(9) + '1');
                        ok2 = EVTextInputDialog(IndStringRaw(kGameStrList, 0x77), initial, 0x40);
                        if (ok2 != 0) {
                            ToPascal(textInputString, shipName);
                            DoShipCapture(&shipData[shipData->targetShip], 0);
                            LoadIntfResource();
                        } else {
                            DisplayComm(IndString(kGameStrList, 0x7a), kCommFrames);
                        }
                    } else if (use == CaptureUse::Escort) {
                        done = 1;
                        type = shipData[shipData->targetShip].type;
                        crashlog_mission_bit_set("capturing",
                                                 (char *)shipClass[type].name, 1,
                                                 type + kFirstResourceID, shipClass[type].onCapture);
                        EvalMissionBitSetString(shipClass[shipData[shipData->targetShip].type].onCapture);
                        shipData[shipData->targetShip].aiType = kAIEscort;
                        shipData[shipData->targetShip].parentShip = 0;
                        shipData[shipData->targetShip].hired = 0;
                        shipData[shipData->targetShip].armor =
                            shipData[shipData->targetShip].ArmorCapacity() * 0.5;
                        shipData[shipData->targetShip].govt = -1;
                        shipData[shipData->targetShip].persType = -1;
                        shipData[shipData->targetShip].targetShip = -1;
                        shipData[shipData->targetShip].boarded = 1;
                        shipData[shipData->targetShip].cloakDir = 0;
                        shipData[shipData->targetShip].cloak = 0;
                        shipData[shipData->targetShip].defenseStellar = -1;
                        shipData[shipData->targetShip].grudge = 0;
                        shipData[shipData->targetShip].targetShip = -1;
                        shipData[shipData->targetShip].sellOnLanding = 0;
                        shipData[shipData->targetShip].upgradeOnLanding = 0;
                        shipData[shipData->targetShip].fuelRegenState = -1;
                        AISetup(&shipData[shipData->targetShip]);
                        AIShipCapturedByPlayer(&shipData[shipData->targetShip]);
                        for (i = 0; i < 4; i++)
                            shipData[shipData->targetShip].jamming[i] = -1;
                        DisplayComm(IndString(kGameStrList, 0x7b), kCommFrames);
                        statusRedraw[kRedrawCargo] = 1;
                    } else {
                        done = 1;
                    }
                } else {
                    PlaySound(beepSnd[3], 1, gSoundVolume, gSoundVolume);
                    DisplayComm(IndString(kGameStrList, 0x7c), kCommFrames);
                }
            }
        } else {
            done = 1;
            PlaySound(beepSnd[3], 1, gSoundVolume, gSoundVolume);
            DisplayComm(IndString(kGameStrList, 0x7d), kCommFrames);
        }
    }
    if (done == 0) {
        PlunderDialogUpdate();
        HandleComm();
    }
}

constexpr short kPlunderSlotItems[] = { PlunderItem::kLeave, PlunderItem::kCargo, PlunderItem::kCredits,
                                        PlunderItem::kAmmo, PlunderItem::kFuel, PlunderItem::kCapture };

// FUNCTION: EVNOVA 0x00484c20
// MAC: _PlunderFilter i386 0x00092f20 ppc 0x0009ee40
Boolean PlunderDialog::Filter(DialogPtr unused, const DialogEvent &ev, short *itemHit)
{
    Point where;

    if (ev.what == DialogInput::Key) {
        if (ev.press.IsReturn() || ev.press.Is(Key::Escape)) {
            *itemHit = PlunderItem::kLeave;
            return 1;
        }
    }
    if (ev.what == DialogInput::Click) {
        where = ev.where;
        PlunderDialogUpdate();
        return ButtonItemHit(PlunderButtons().Track(where), kPlunderSlotItems, itemHit);
    }
    return 0;
}

} // namespace

void DoPlunderDialog(void)
{
    PlunderDialog().Run();
}

// FUNCTION: EVNOVA 0x00484230
// MAC: _SetPlunderValues i386 0x00092219 ppc 0x0009debc
void SetPlunderValues(void)
{
    short creditsK;
    short ammoTypes;
    short flags;
    short dude;
    short pers;
    short n;
    short i;
    short fuel;
    int32_t myStrength;
    int32_t myCrew;
    MarineTotals marines;
    Boolean ok;

    dude = shipData[shipData->targetShip].dude;
    if (dude != -1)
        flags = dudeData[dude].flags;
    else
        flags = 0;

    if ((flags & kDudeCarriesMoney) != 0) {
        creditsK = shipClass[shipData[shipData->targetShip].type].cost / 1000;
        if (creditsK * 0.025 > 2.0)
            salvageCredits = ((Rand(creditsK * 0.025) + creditsK * 0.025) * 1000.0);
        else
            salvageCredits = (creditsK * 0.025 * 1000.0);
        if (salvageCredits < kMinShipCredits)
            salvageCredits = kMinShipCredits;
    } else {
        pers = shipData[shipData->targetShip].persType;
        if (pers != -1) {
            creditsK = personData[pers].credits / 1000;
            if (creditsK * 0.5 > 2.0)
                salvageCredits = ((Rand(creditsK * 0.5) + creditsK * 0.5) * 1000.0);
            else
                salvageCredits = (creditsK * 0.5 * 1000.0);
        } else {
            salvageCredits = -1;
        }
    }
    if (salvageCredits <= 0)
        salvageCredits = -1;

    if ((flags & (kDudeCargoMask | 0x80 | 0xff00)) != 0) {
        ok = 0;
        while (ok == 0) {
            salvageType = Rand(7);
            ok = 0;
            if (salvageType == 0 && (flags & 0x01) != 0)
                ok = 1;
            if (salvageType == 1 && (flags & 0x02) != 0)
                ok = 1;
            if (salvageType == 2 && (flags & 0x04) != 0)
                ok = 1;
            if (salvageType == 3 && (flags & 0x08) != 0)
                ok = 1;
            if (salvageType == 4 && (flags & 0x10) != 0)
                ok = 1;
            if (salvageType == 5 && (flags & 0x20) != 0)
                ok = 1;
        }
        if (shipClass[shipData[shipData->targetShip].type].cargo > 0) {
            salvageQty = Rand(shipClass[shipData[shipData->targetShip].type].cargo / 2)
                         + shipClass[shipData[shipData->targetShip].type].cargo / 2;
        } else {
            salvageQty = 0;
            salvageType = -1;
        }
    } else {
        salvageType = -1;
    }
    if (salvageQty <= 0)
        salvageType = -1;
    if (salvageType == -1)
        salvageQty = 0;

    ammoTypes = 0;
    for (i = 0; i < kMaxWeapTypes; i++) {
        if (shipData[shipData->targetShip].weap[i].ammo > 0
            && weaponStats[i].guidance != kGuidanceBay
            && PlayerCanUseAmmoType(i) != 0)
            ammoTypes++;
    }
    if (ammoTypes > 0) {
        do {
            n = Rand(kMaxWeapTypes);
        } while (shipData[shipData->targetShip].weap[n].ammo <= 0
                 || weaponStats[n].guidance == kGuidanceBay
                 || PlayerCanUseAmmoType(n) == 0);
        salvageAmmoType = n;
        salvageAmmoQty = shipData[shipData->targetShip].weap[n].ammo;
    } else {
        salvageAmmoType = -1;
    }

    fuel = shipClass[shipData[shipData->targetShip].type].fuel;
    if (fuel > 0)
        salvageFuelQty = Rand(fuel / 10) * 10;
    else
        salvageFuelQty = 0;

    myStrength = shipClass[shipData->type].strength;
    myCrew = shipClass[shipData->type].crew;
    for (i = 1; i < kMaxShips; i++) {
        if (shipData[i].active != 0 && shipData[i].parentShip == 0
            && shipData[i].aiType == kAIEscort && shipData[i].specialMission == -1
            && AIIsCombat(shipClass[shipData[i].type].inherentAI)) {
            myStrength += shipClass[shipData[i].type].strength * 0.1;
            myCrew += shipClass[shipData[i].type].crew * 0.1;
        }
    }

    marines = PlayerMarines();
    myCrew += marines.crew;

    captureOdds = (myCrew
                          / (shipClass[shipData[shipData->targetShip].type].crew * 10.0)
                          * 100.0);
    captureOdds += marines.captureBonus;
    if (myStrength > shipClass[shipData[shipData->targetShip].type].strength * 5)
        captureOdds += 10;
    captureOdds += kOddsJitterMid - Rand(kOddsJitter);
    if (captureOdds < 1)
        captureOdds = 1;
    if (captureOdds > gameRules.economy.captureOddsMax)
        captureOdds = gameRules.economy.captureOddsMax;

    if (shipData[shipData->targetShip].govt != -1
        && (govtData[shipData[shipData->targetShip].govt].flags & kGovtAlwaysDisabled) != 0)
        captureOdds = 0;
    if (CanHireEscorts() == 0)
        captureOdds = 0;
}

// FUNCTION: EVNOVA 0x00484d30
// MAC: _PlunderDialogUpdate i386 0x000928b4 ppc 0x0009e884
void PlunderDialogUpdate(void)
{
    Rect box;
    std::string text;
    short i;
    short j;
    Boolean found;
    const UI::TextSpec light = { UI::Style::Small, rgbLightGrey };
    const UI::TextSpec grey = { UI::Style::Small, rgbMedGrey };
    const UI::TextSpec white = { UI::Style::Small, UI::kWhite };

    UI::Painter p(UI::Surface::Load());

    p.Fill(DialogPortBox(plunderDialog), UI::kBlack);
    if (plunderBackgroundPic != NULL)
        p.Picture(plunderBackgroundPic, DialogPortBox(plunderDialog));
    box = ItemBox(plunderDialog, PlunderItem::kText);
    p.Fill(box, UI::kBlack);
    p.Text(box.left, (box.top + 12), IndStringRaw(kGameStrList, 0x6d), light);
    p.Text(box.left, (box.top + 0x1c), IndStringRaw(kGameStrList, 0x6e), light);
    text = creditsString;
    if (!text.empty())
        text[0] = (char)toupper((unsigned char)text[0]);
    p.Text(box.left, (box.top + 0x2a), text, light);
    p.Text(":", light);
    p.Text(box.left, (box.top + 0x38), IndStringRaw(kGameStrList, 0x6f), light);
    if (salvageType != -1) {
        p.Text((box.left + 0x32), (box.top + 0x1c), NumText(salvageQty), white);
        p.Text(" ", white);
        if (salvageQty > 1)
            p.Text(tonsString, white);
        else
            p.Text(tonString, white);
        p.Text(" ", white);
        p.Text(IndStringRaw(kGameStrList, 0x187), white);
        p.Text(" ", white);
        p.Text(lcCargoName[salvageType], white);
    } else {
        p.Text((box.left + 0x32), (box.top + 0x1c), IndStringRaw(kGameStrList, 0x14f), grey);
    }
    if (salvageCredits > 0)
        p.Text((box.left + 0x32), (box.top + 0x2a), CommaNumber(salvageCredits), white);
    else
        p.Text((box.left + 0x32), (box.top + 0x2a), IndStringRaw(kGameStrList, 0x14f), grey);
    if (salvageAmmoType != (SalvageAmmo)-1) {
        p.Text((box.left + 0x32), (box.top + 0x38), NumText(salvageAmmoQty), white);
        p.Text(" ", white);
        found = 0;
        for (i = 0; i < kMaxOutfits; i++) {
            for (j = 0; j < kOutfMods; j++) {
                if (outfitSystem[i].modType[j] == OutfMod::Ammo &&
                    salvageAmmoType == (SalvageAmmo)outfitSystem[i].modVal[j]) {
                    if (salvageAmmoQty == 1)
                        p.Text(lcOutfitName[i], white);
                    else
                        p.Text(lcPluralOutfitName[i], white);
                    found = 1;
                    break;
                }
            }
            if (found)
                break;
        }
    } else {
        p.Text((box.left + 0x32), (box.top + 0x38), IndStringRaw(kGameStrList, 0x14f), grey);
    }
    p.Text((box.left + 1), (box.top + 0x46), fuelString[4], light);
    if (salvageFuelQty > 0)
        p.Text((box.left + 0x32), (box.top + 0x46), CommaNumber(salvageFuelQty), white);
    else
        p.Text((box.left + 0x32), (box.top + 0x46), IndStringRaw(kGameStrList, 0x14f), grey);
    p.Text((box.left + 0x78), (box.top + 0x46), IndStringRaw(kGameStrList, 0x70), light);
    p.Text((box.left + 0xc3), (box.top + 0x46), NumText(captureOdds), white);
    p.Text("%", white);
    PlunderButtons().Draw(p, -1);
    LoadPageToDialog(plunderDialog);
}

/*
 * Shares commDialog/commShip/commBackgroundPic/commShipPic/canUpgradeEscort/
 * canSellEscort with the comm dialog (same global slots, one dialog open at a
 * time) and reuses beepSnd[2] for its own close sound.
 */

#define kEscortDialogID 0x3fe
#define kEscortPictID   0x2141

namespace {

// FUNCTION: EVNOVA 0x004853a0
// MAC: _DoEscortDialog i386 0x000951ee ppc 0x000a0eb4
/* Orders to an escort: release it, or upgrade or sell it on landing. */
class EscortDialog final : public GameDialog {
public:
    void Run(ShipObj *ship);

private:
    void Hit(short item) override;
    static Boolean Filter(DialogPtr unused, const DialogEvent &ev, short *itemHit);
};

void EscortDialog::Run(ShipObj *ship)
{
    if (ship == NULL)
        return;

    commShip = ship;
    shipClassStr = shipCommNames[commShip->type];
    PlaySound(beepSnd[4], 1, gSoundVolume, gSoundVolume);
    Picture shipPic(commShipPic);
    shipPic.Load(shipClass[commShip->type].shipyardPictID);
    ShowTheCursor();

    Picture backdrop(commBackgroundPic);
    dialog.Open(kEscortDialogID, EscortDialogUpdate, Filter, &commDialog);
    if (!dialog.IsOpen())
        return;

    backdrop.Load(kEscortPictID);

    canUpgradeEscort = 0;
    canSellEscort = 0;
    if (commShip->hired == 0)
        canSellEscort = 1;

    if (shipClass[commShip->type].upgradeTo >= 0 && shipClass[commShip->type].upgradeTo < kMaxShipTypes) {
        if (EvalMissionBitTestString(shipClass[shipClass[commShip->type].upgradeTo].availability))
            canUpgradeEscort = 1;
    }

    commDialogMode = 2;

    FlushEvents(everyEvent - diskMask, 0);
    RedrawDialog(commDialog);
    EscortDialogUpdate();

    FlushEvents(1, 0); /* BUG: event kinds passed as masks: the Mac flushes no key events */
    FlushEvents(2, 0);
    FlushEvents(3, 0);
    FlushEvents(4, 0);
    FlushEvents(5, 0);

    Loop();

    PlaySound(beepSnd[2], 1, gSoundVolume, gSoundVolume);

    if (releaseCommEscort) {
        DestroyPartialFleetCargo(commShip->index);
        commShip->parentShip = -1;
        commShip->aiType = shipClass[commShip->type].inherentAI;
        AIMakeShipLeave(commShip);
        AIDispatch(commShip, 1);
        statusRedraw[kRedrawCargo] = 1;
    }

    dialog.Close();
    shipPic.Release();
    commShip = NULL;
    gSpeedMult = 0;
    backdrop.Release();
}

void EscortDialog::Hit(short item)
{
    if (item == EscortItem::kClose) {
        done = 1;
    } else if (item == EscortItem::kRelease) {
        DestroyPartialFleetCargo(commShip->index);
        commShip->parentShip = -1;
        commShip->formerEscort = -1;
        commShip->boarded = 1;
        commShip->aiType = shipClass[commShip->type].inherentAI;
        AISetup(commShip);
        AIMakeShipLeave(commShip);
        statusRedraw[kRedrawCargo] = 1;
        done = 1;
    } else if (item == EscortItem::kUpgrade) {
        if (canUpgradeEscort) {
            commShip->upgradeOnLanding = (commShip->upgradeOnLanding == 0);
            if (commShip->upgradeOnLanding)
                commShip->sellOnLanding = 0;
        }
    } else if (item == EscortItem::kSell) {
        if (canSellEscort) {
            commShip->sellOnLanding = (commShip->sellOnLanding == 0);
            if (commShip->sellOnLanding)
                commShip->upgradeOnLanding = 0;
        }
    }

    RedrawDialog(commDialog);
}

constexpr KeyItem kEscortKeys[] = { { 'u', EscortItem::kUpgrade }, { 's', EscortItem::kSell },
                                    { 'r', EscortItem::kRelease }, { 'c', EscortItem::kClose } };

// FUNCTION: EVNOVA 0x00485840
// MAC: _EscortFilter i386 0x000950e9 ppc 0x000a0d7c
Boolean EscortDialog::Filter(DialogPtr unused, const DialogEvent &ev, short *itemHit)
{
    Point where;
    DialogInput what;

    what = ev.what;
    if (what == DialogInput::Key) {
        if (ev.press.IsReturn() || ev.press.Is(Key::Escape)) {
            *itemHit = EscortItem::kClose;
            return 1;
        }
        if (KeyItemHit(ev.press, kEscortKeys, itemHit))
            return 1;
    }
    if (what == DialogInput::Click) {
        where = ev.where;
        EscortDialogUpdate();
        return ButtonItemHit(EscortButtons().Track(where), itemHit);
    }
    return 0;
}

} // namespace

void DoEscortDialog(ShipObj *ship)
{
    EscortDialog().Run(ship);
}

// FUNCTION: EVNOVA 0x00485970
// MAC: _EscortDialogUpdate i386 0x00094a1b ppc 0x000a06c0
void EscortDialogUpdate(void)
{
    std::string subtitle;
    Rect box;
    const UI::TextSpec light = { UI::Style::Small, rgbLightGrey };
    const UI::TextSpec grey = { UI::Style::Small, rgbMedGrey };
    const UI::TextSpec white = { UI::Style::Small, UI::kWhite };

    UI::Painter p(UI::Surface::Load());

    p.Fill(DialogPortBox(commDialog), UI::kBlack);
    if (commBackgroundPic != NULL)
        p.Picture(commBackgroundPic, DialogPortBox(commDialog));
    EscortButtons().Draw(p, -1);
    box = ItemBox(commDialog, EscortItem::kPicture);
    p.Picture(commShipPic, box);
    box = ItemBox(commDialog, EscortItem::kShipInfo);
    p.Fill(box, UI::kBlack);
    p.Text(box.left, (box.top + 12), IndStringRaw(kGameStrList, commShip->hired != 0 ? 0xa6 : 0xa7), grey);
    p.Text(":", grey);
    p.Text((box.left + 3), (box.top + 0x1b), shipClassStr, white);
    subtitle = FromNameField(shipClass[commShip->type].subtitle);
    if (!subtitle.empty())
        p.Text((box.left + 3), (box.top + 0x29), subtitle, white);
    box = ItemBox(commDialog, EscortItem::kStatus);
    p.Fill(box, UI::kBlack);
    if (canUpgradeEscort) {
        if (commShip->upgradeOnLanding != 0) {
            p.Text(box.left, (box.top + 12), IndStringRaw(kGameStrList, 0x124), light);
        } else {
            p.Text(box.left, (box.top + 12), IndStringRaw(kGameStrList, 0x125), grey);
            p.Text(" ", grey);
            p.Text((box.left + 0x46), (box.top + 12), CommaNumber(shipClass[commShip->type].escUpgradeCost), white);
            p.Text(" ", white);
            if (shipClass[commShip->type].escUpgradeCost == 1)
                p.Text(creditString, white);
            else
                p.Text(creditsString, white);
        }
    } else {
        p.Text(box.left, (box.top + 12), IndStringRaw(kGameStrList, 0x126), light);
    }
    if (canSellEscort) {
        if (commShip->sellOnLanding != 0) {
            p.Text(box.left, (box.top + 0x1c), IndStringRaw(kGameStrList, 0x127), light);
        } else {
            p.Text(box.left, (box.top + 0x1c), IndStringRaw(kGameStrList, 0x128), grey);
            p.Text(" ", grey);
            p.Text((box.left + 0x46), (box.top + 0x1c), CommaNumber(shipClass[commShip->type].tradeIn), white);
            p.Text(" ", white);
            if (shipClass[commShip->type].tradeIn == 1)
                p.Text(creditString, white);
            else
                p.Text(creditsString, white);
        }
    }
    if (commShip->hired != 0) {
        p.Text(box.left, (box.top + 0x2a), IndStringRaw(kGameStrList, 0x129), grey);
        p.Text(" ", grey);
        p.Text((box.left + 0x1e), (box.top + 0x2a), CommaNumber((shipClass[commShip->type].cost * gameRules.economy.escortDailyPay)), white);
        p.Text(" ", white);
        if (shipClass[commShip->type].cost * gameRules.economy.escortDailyPay == 1.0)
            p.Text(creditString, white);
        else
            p.Text(creditsString, white);
        p.Text(" ", white);
        p.Text(IndStringRaw(kGameStrList, 0x10b), white);
    }
    LoadPageToDialog(commDialog);
}

