/* entersystem.cpp -- the shared steps of every arrival in a new system in flight */

#include "ai.h"
#include "game.h"
#include "space.h"
#include "stellar.h"
#include "prototypes.h"
#include "gameutil.h"
#include "player.h"
#include "render.h"
#include "ships.h"
#include "crashlog.h"
#include "gamerules.h"

Boolean pendingMissionArrival;

namespace {

/* what differs between the kinds of arrival; everything else is the same for all */
struct ArrivalRules {
    short exploreLevel;            /* 0: nothing explored */
    bool dropMissionSound;         /* a sound queued by a set string (P) is not played */
    bool recalcPlayer;             /* cached ship values recomputed */
    bool dockReset;                /* no landing request pending */
    bool missionHook;              /* MissionHandlePlayerEnteredNewSystem */
    unsigned char shipsArriving;   /* SetupShipsInSystem arriving */
    bool escortsJumpIn;            /* escorts placed behind the player, as out of hyperspace */
    bool gateShips;                /* ships come through the gate or wormhole with the player */
    bool bountyHunter;
};

const ArrivalRules kArrivalRules[] = {
    /* Jump */     { 1, true,  true,  true,  true,  0, true,  false, true  },
    /* TakeOff */  { 0, false, true,  false, false, 1, false, false, true  },
    /* Gate */     { 1, false, true,  false, true,  0, false, true,  true  },
    /* Wormhole */ { 1, false, true,  false, true,  0, false, true,  true  },
    /* Pod */      { 1, false, false, true,  false, 1, false, false, false },
    /* Mission */  { 0, false, false, true,  true,  0, false, false, false },
};

/* -6 mission ships through a gate: escorts at once, attackers by govt taste, others stay */
void GateMissionShipDelays(Arrival kind)
{
    short m;
    short govt;
    short flags2;

    for (m = 0; m < kMaxActiveMissions; m++) {
        if (currentMissionObjectives[m].active != 0 &&
            currentMissions[m].shipSyst == -6 &&
            currentMissions[m].shipCount > 0) {
            if (currentMissions[m].shipBehav == kMissionModeEscort) {
                currentMissions[m].shipDelay = -1;
                currentMissions[m].specialShipsJumpedIn = 0;
            } else {
                currentMissions[m].shipDelay = 0x7fff;
                currentMissions[m].specialShipsJumpedIn = currentMissions[m].shipCount;
                if (currentMissions[m].shipBehav == kMissionModeAttackPlayer &&
                    currentMissions[m].shipDude >= 0 && currentMissions[m].shipDude < kMaxDudes &&
                    (govt = dudeData[currentMissions[m].shipDude].govt) != -1) {
                    flags2 = govtData[govt].flags2;
                    if (kind == Arrival::Gate && (flags2 & kGovtNoHypergates) == 0) {
                        if ((flags2 & kGovtPrefersHypergates) != 0 || Rand(2) == 0) {
                            currentMissions[m].shipDelay = 0;
                            currentMissions[m].specialShipsJumpedIn = 0;
                        }
                    } else if (kind == Arrival::Wormhole &&
                               ((flags2 & kGovtPrefersWormholes) != 0 || Rand(4) == 0)) {
                        currentMissions[m].shipDelay = 0;
                        currentMissions[m].specialShipsJumpedIn = 0;
                    }
                }
            }
        }
        if (currentMissions[m].auxShipSyst == -1)
            currentMissions[m].auxShipDelay = 0x7fff;
    }
}

/* the system's traffic, then the ships that came along out of the gate */
void GateShips(ShipObj *player, short viaStellar)
{
    short i;
    short m;

    EnterMoreShips(player->curSystem);
    for (m = 0; m < kMaxActiveMissions; m++) {
        if (currentMissionObjectives[m].active != 0 &&
            currentMissions[m].shipSyst == -6 &&
            currentMissions[m].shipCount > 0 &&
            currentMissions[m].shipBehav == kMissionModeAttackPlayer &&
            currentMissions[m].shipDelay == -1) {
            for (i = 1; i < kMaxShips; i++) {
                if (shipData[i].active != 0 && m == shipData[i].specialMission) {
                    shipData[i].vel.x = 0;
                    shipData[i].vel.y = 0;
                    shipData[i].accelMag = 0;
                    shipData[i].grudge = -1;
                    AIMakeShipEmergeFromHyperGate(&shipData[i], viaStellar);
                    shipData[i].pos.x = stellarData[viaStellar].pos.h;
                    shipData[i].pos.y = stellarData[viaStellar].pos.v;
                    shipData[i].heading = player->heading;
                    shipData[i].aiTimer = (Rand(0x32) + 100);
                }
            }
        }
    }
}

/* the escorts come out of the gate behind the player */
void GateEscorts(ShipObj *player, short viaStellar)
{
    short i;

    for (i = 1; i < kMaxShips; i++) {
        if (shipData[i].active != 0 && shipData[i].parentShip == 0) {
            AIMakeShipEmergeFromHyperGate(&shipData[i], viaStellar);
            shipData[i].pos.x = stellarData[viaStellar].pos.h;
            shipData[i].pos.y = stellarData[viaStellar].pos.v;
            shipData[i].heading = player->heading;
            shipData[i].aiTimer = (Rand(0x14) + 0xf);
        }
    }
}

/* explored state, map, what is left of the old system, stars, queued mission sound */
void BeforeShips(ShipObj *player, const ArrivalRules &rules)
{
    short sys = player->curSystem;
    short i;

    if (rules.exploreLevel > 0)
        AutoSetExploration(sys, 0, rules.exploreLevel);
    mapScroll.h = systemData[sys].pos.h;
    mapScroll.v = systemData[sys].pos.v;

    killShots = 1;
    killBoxes = 1;
    killExplods = 1;
    killSmoke = 1;
    ClearParticles(1);
    for (i = 0; i < gameRules.limits.maxBeams; i++) {
        if (beamData[i].state > -1)
            beamData[i].state = -1;
    }
    escortMenuOnscreen = 0;
    player->targetShip = -1;
    SWSetSpriteVisible(alertSprite, 0);
    alertSpritePending = 0;
    if (rules.dockReset) {
        dockTarget = -1;
        dockPermission = -1;
    }

    if (systemData[sys].murk < 0)
        ClearStarfield();
    else
        RandomizeStars();
    ScrollStarfield(0.0f, 0.0f);

    if (rules.dropMissionSound)
        missionSoundID = -1;
}

void Ships(ShipObj *player, Arrival kind, const ArrivalRules &rules, short viaStellar)
{
    float jumpTimer;

    if (rules.missionHook)
        MissionHandlePlayerEnteredNewSystem();
    if (rules.gateShips)
        GateMissionShipDelays(kind);

    /* SetupShipsInSystem places the escorts behind the player while jumpTimer is not 0 */
    jumpTimer = player->jumpTimer;
    player->jumpTimer = rules.escortsJumpIn ? -999.0f : 0.0f;
    SetupShipsInSystem(player->curSystem, rules.shipsArriving);
    player->jumpTimer = jumpTimer;
    if (rules.gateShips)
        GateShips(player, viaStellar);

    if (rules.bountyHunter)
        SpawnBountyHunter();
    if (rules.gateShips)
        GateEscorts(player, viaStellar);
}

/* asteroids, the player's look, planets and sprites */
void AfterShips(ShipObj *player, Arrival kind, const ArrivalRules &rules, short viaStellar)
{
    short i;

    /* after the ship setup: holds of escorts left behind no longer count */
    if (rules.recalcPlayer)
        ResetPlayerPrecalcedValues();
    else
        playerStats.effectiveMurk = -1;
    CreateAsteroids();

    if ((shipClass[player->type].shanFlags & kShanFoldingParts) != 0 &&
        (shipClass[player->type].shanFlags & kShanUnfoldsWhenFiring) != 0) {
        player->foldSet = shipClass[player->type].baseSets - 1;
        player->foldDir = 0;
    } else {
        player->foldSet = 0;
        player->foldDir = 1;
    }
    player->frameTimer = 0;
    player->engineGlow = 0;
    player->shieldGlow = 0;
    player->weapGlow = 0;

    SWHideAllSprites(gSpriteWorld);
    HandleStellarSystemVisibility();
    for (i = 0; i < kMaxStellars; i++) {
        stellarData[i].curFrame = 0;
        stellarData[i].nextFrame = 0;
    }
    if (kind == Arrival::Gate) {
        stellarData[viaStellar].curFrame = stellarData[viaStellar].numFrames - 1;
        stellarData[viaStellar].nextFrame = stellarData[viaStellar].curFrame;
        stellarData[viaStellar].frameTimer = -stellarData[viaStellar].animDelay;
    }
    PrepareAllSprites();
    RefreshSAT();
    statusRedraw[kRedrawRadar] = 1;
    statusRedraw[kRedrawTarg] = 1;
    statusRedraw[kRedrawWeap] = 1;
    statusRedraw[kRedrawNav] = 1;
    statusRedraw[kRedrawShield] = 1;
    statusRedraw[kRedrawCargo] = 1;
    statusRedraw[kRedrawFuel] = 1;
}

} // namespace

void RollSystemChances(void)
{
    short i;

    lastMissionStellar = -1;
    bribeRandom = -1;
    adviceRandom = Rand(0x800);
    weapLawFlag = 0;
    smuggleFlag = 0;
    newbieFlag = 0x7fff;
    antiEscortDelay = Rand(0x1e) + 0x1e;
    for (i = 0; i < kMaxMissions; i++)
        missionRandom[i] = Rand(kDailyRollRange) + 1;
}

void CancelJumpCharge(void)
{
    if (shipData->jumpTimer <= 0.0f)
        return;
    shipData->jumpTimer = 0.0f;
    if (ST_IsSoundPlaying(warpUpSnd[0]))
        ST_HaltSound(warpUpSnd[0]);
    if (ST_IsSoundPlaying(warpUpSnd[1]))
        ST_HaltSound(warpUpSnd[1]);
    warpSoundDone = 0;
}

void EnterSystem(Arrival kind, short viaStellar)
{
    ShipObj *player = shipData;
    const ArrivalRules &rules = kArrivalRules[(int)kind];
    short sys;

    /* an M in a set string run from here on asks for its own arrival */
    pendingMissionArrival = 0;

    BeforeShips(player, rules);
    Ships(player, kind, rules, viaStellar);
    AfterShips(player, kind, rules, viaStellar);

    sys = FindFirstCoLocatedSystem(player->curSystem);
    crashlog_print("entering system ");
    crashlog_print_num(sys + kFirstResourceID);
    crashlog_print(" (");
    crashlog_print_pstr(systemData[sys].name);
    crashlog_print(")\n");
}
