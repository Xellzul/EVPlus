/* gamerules.h -- gameplay numbers a scenario may change; EV Nova's values by default, GameBaseSettings.json in the
   game's folder overrides them (rulesjson.cpp). Each field keeps the type of the number it stands for. */
#pragma once
#include <stdint.h>
#include <string>
#include "gameconst.h"

/* AI tuning numbers (ai.cpp) */
struct AITuning {
    int respawnDelayTicks = 45;           /* AIDispatch: ticks after the last shot before parts fold back; display refolds at 45 */
    float scanRange = 100.0F;             /* ScanPlayer: scan distance on each axis; the approach is a fixed 100 */
    int scanChance = 75;                  /* ScanPlayer: Rand(100) above this skips the scan */
    int escortRange = 0x4e2;              /* BraveTraderAI: axis distance within which a grudge is fought, else flee */
    float boardCashInDelay = 100.0f;      /* PirateWarshipAI: aiTimer after boarding */
    float backOffDelay = 120.0f;          /* PirateWarshipAI: aiTimer when backing off */
    double escortRangeSq = 408375.0;      /* EscortAI: squared target-to-leader distance; past it the target is dropped */
    int playFieldLimit = 0x3e8;           /* SelectRandomStellarDest: stellar pos limit */
    double rangeMargin = 0.95;            /* AIFireMissile: distance squared times this, against range squared */
    double rangeScale = 2.5;              /* AIFireGun: proxRadius multiplier */
    int rangeSlack = 32;                  /* AIInGunRange: added to weapon range */
    double minShieldWeight = 0.25;        /* AIShipFriendStrength: ratio clamp */
    double maxShieldWeight = 1.0;
    float cloakDistance = 165.0f;         /* AIHandleCloaking: axis distance to stay cloaked */
    int killsPerStrength = 0x1900;        /* AICalculateOddsAgainst */
    float formDeadband = 8.0f;            /* AIMaintainFormation */
    double formAccelScale = 10.0;
    double formDampCap = 0.8;
    float rangePad = 32.0f;               /* FireAIShipWeapon: added to turret weapon range */
    float dockRange = 16.0f;              /* AIShipIsDockedWithShip: axis distance; only self-destruct uses it */
    int32_t jumpDistance = 1000;          /* HighLevelAIHandler: distance from the centre before a jump */
};

struct GameRules {
    struct Jump {
        int fuelPerJump = 100;            /* fuel one jump costs; also the AI's minimum shïp fuel */
        int32_t safeDistance = 1000;      /* player: distance from the centre before a jump, before outfit mods */
        float arrivalDistance = 1350.0f;  /* arrival distance from the system's centre */
        short daysMassStep1 = 100;        /* ship mass from which a jump takes one more day */
        short daysMassStep2 = 200;        /* ship mass from which it takes one more again */
        short runUpTicks = -1;            /* hyperspace run-up in ticks before mobility; -1 = snd 128's length */
        short runUpTicksFast = -1;        /* the same in double time; -1 = snd 129's length */
    } jump;
    struct Landing {
        double maxSpeed = 0.75;           /* top speed on each axis to land */
        double rangeScale = 1.75;         /* landing range: stellar sprite width times this */
        short rangeFallback = 75;         /* landing range of a stellar without a sprite */
        short autoClearRange = 250;       /* axis distance at which a granted request becomes clearance */
    } landing;
    struct Combat {
        float repairInhibitFrames = 300.0f;  /* frames after being disabled before self-repair */
        double nonStrictSpeedBonus = 1.5;    /* player and escort speed factor without strict play */
        double afterburnerSpeed = 1.8;       /* top speed factor with the afterburner on */
        double afterburnerAccel = 2.75;      /* acceleration factor with the afterburner on */
        double fighterStatBonus = 1.333;     /* bay fighter shield, shield recharge and armour factor */
    } combat;
    struct Economy {
        double priceMult = 1.25;          /* commodity price factor for low and high prices, and junk */
        double priceMultBadRecord = 1.1;  /* the same with a bad legal record (govt stellars) */
        double priceMultDominated = 1.5;  /* the same at a dominated stellar */
        short minPrice = 5;               /* lowest commodity price */
        double tradeInShip = 0.25;        /* trade-in share of the ship's cost */
        double tradeInOutfit = 0.5;       /* trade-in share of the outfits' cost */
        double outfitSellBack = 0.5;      /* share of the cost for an outfit owned when the outfitter opened */
        double escortHire = 0.1;          /* share of the ship's cost to hire it */
        double escortDailyPay = 0.01;     /* share of the ship's base cost a hired escort is paid per day */
        short maxHiredEscorts = 6;        /* hired (and captured) escorts at most */
        short captureOddsMax = 75;        /* capture odds at most, percent */
    } economy;
    struct Legal {
        double spreadFactor = 0.65;       /* share of a penalty passed on to each linked system */
        int32_t statusSteps[7] = { 1, 4, 16, 64, 256, 1024, 4096 };  /* crimeTol factors of the status names; display only */
        int32_t combatRatingKills[9] = { 100, 200, 400, 800, 1600, 3200, 6400, 12800, 25600 };  /* rating names; display only */
        int32_t dominateKills = 12800;    /* kills before a stellar takes a demand seriously */
        double missionSpill = 0.5;        /* share of a mission's reward for allies and enemies */
        int failDivisor = 2;              /* a failed mission costs its reward divided by this */
        int abortFactor = 5;              /* misn flag 0x0040: a manual abort costs the reward times this */
    } legal;
    struct Mission {
        float takesFuel = 100.0f;         /* misn flag 0x0008: fuel needed for the offer, taken on auto-abort */
    } mission;
    struct Time {
        short escapePodDaysMin = 15;      /* days an escape pod flight takes at least */
        short escapePodDaysRange = 30;    /* plus 0 up to this less one */
    } time;
    struct Ids {
        short bountyHunterPers = 1022;    /* përs index (resource ID 1150) */
        short antiEscortFleetLight = 0xfe; /* flët index (382) against a light escort cargo */
        short antiEscortFleetHeavy = 0xff; /* flët index (383) against a heavy one */
        short antiEscortCargoLight = 50;  /* trader escorts' cargo space for the light fleet */
        short antiEscortCargoHeavy = 200; /* the same for the heavy one */
        short escapePodText = 13999;      /* dësc ID of the escape pod text */
    } ids;
    struct Spawn {
        short spawnOdds = 7;              /* 1 in this: a person, else 1 in this: a fleet */
        short inFlightFleetOdds = 500;    /* per frame below avgShips: 1 in this a fleet, another 1 in this a ship */
        short bountyHunterOddsOne = 10;   /* 1 in this: a bounty hunter, one stellar dominated */
        short bountyHunterOddsMany = 5;   /* the same, more than one dominated */
    } spawn;
    struct Limits {
        short maxShots = kDefaultMaxShots;           /* shotData slots; read once at startup */
        short maxBeams = kDefaultMaxBeams;           /* beamData slots */
        short maxExplosions = kDefaultMaxExplosions;    /* explodData slots */
        short maxSmoke = kDefaultMaxSmoke;          /* smokeData slots */
    } limits;
    AITuning ai;
};

inline constexpr GameRules kDefaultRules{};

#ifdef EVPLUS_RULES_CONSTEXPR
inline constexpr GameRules gameRules{};   /* check build: the defaults as constants */
#else
extern const GameRules &gameRules;
#endif

/* the rules from a JSON file: a missing file keeps the defaults, a bad value keeps its default and logs a warning */
void RulesJsonLoad(const std::string &path);
/* every key with its default value, for scenario makers */
void RulesJsonWriteReference(const std::string &path);
