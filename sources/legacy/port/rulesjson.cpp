/* rulesjson.cpp -- GameBaseSettings.json into the GameRules object: one table of keys ("group.name"), each with its
   place, type and range. Whole-number fields take only JSON integers, float/double fields any number. A bad value
   keeps its default and logs one warning line (debuglog.txt and the SDL log). */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <type_traits>
#include <utility>
#include <SDL3/SDL_log.h>
#include "yyjson.h"
#include "burger.h"
#include "engine/core/log.hpp"
#include "gameconst.h"
#include "gamepaths.h"
#include "gamerules.h"
#include "platform.h"
#include "resources.h"

extern GameRules gRulesStore;   /* gamerules.cpp */

enum RulesType { kRuleShort, kRuleInt, kRuleInt32, kRuleFloat, kRuleDouble };

struct RulesField {
    const char *name;
    size_t offset;
    RulesType type;
    short count;    /* array length; 1 = a single value */
    short bias;     /* JSON value = stored value + bias (resource IDs over indexes) */
    double min;     /* range in JSON units */
    double max;
};

static size_t RuleSize(RulesType type)
{
    switch (type) {
    case kRuleShort:  return sizeof(short);
    case kRuleInt:    return sizeof(int);
    case kRuleInt32:  return sizeof(int32_t);
    case kRuleFloat:  return sizeof(float);
    default:          return sizeof(double);
    }
}

/* a field whose table type or length does not match its member fails to compile (not a constant expression) */
static void RuleTypeMismatch(void) {}
template <typename T>
constexpr RulesType CheckedRuleType(RulesType type, short count)
{
    using M = std::remove_reference_t<T>;
    using E = std::remove_all_extents_t<M>;
    constexpr bool isFloat = std::is_floating_point_v<E>;
    constexpr size_t length = std::is_array_v<M> ? std::extent_v<M> : 1;
    if (sizeof(E) == (type == kRuleShort ? sizeof(short) : type == kRuleFloat ? sizeof(float) :
                      type == kRuleDouble ? sizeof(double) : sizeof(int))
            && isFloat == (type == kRuleFloat || type == kRuleDouble)
            && length == (size_t)count)
        return type;
    RuleTypeMismatch();
    return type;
}
#define RULE_TYPE(member, type, n) CheckedRuleType<decltype(std::declval<GameRules &>().member)>(type, n)
#define RULE(name, member, type, lo, hi) { name, offsetof(GameRules, member), RULE_TYPE(member, type, 1), 1, 0, lo, hi }
#define RULE_ARR(name, member, type, n, lo, hi) \
    { name, offsetof(GameRules, member), RULE_TYPE(member, type, n), n, 0, lo, hi }
#define RULE_ID(name, member, tableSize) \
    { name, offsetof(GameRules, member), RULE_TYPE(member, kRuleShort, 1), 1, kFirstResourceID, kFirstResourceID, \
      kFirstResourceID + (tableSize) - 1 }

static constexpr RulesField kRulesFields[] = {
    RULE("jump.fuelPerJump",           jump.fuelPerJump,           kRuleInt,    1, 32000),
    RULE("jump.safeDistance",          jump.safeDistance,          kRuleInt32,  0, 30000),
    RULE("jump.arrivalDistance",       jump.arrivalDistance,       kRuleFloat,  0, 30000),
    RULE("jump.daysMassStep1",         jump.daysMassStep1,         kRuleShort,  0, 32767),
    RULE("jump.daysMassStep2",         jump.daysMassStep2,         kRuleShort,  0, 32767),
    RULE("jump.runUpTicks",            jump.runUpTicks,            kRuleShort,  -1, 32767),
    RULE("jump.runUpTicksFast",        jump.runUpTicksFast,        kRuleShort,  -1, 32767),
    RULE("landing.maxSpeed",           landing.maxSpeed,           kRuleDouble, 0.01, 1000),
    RULE("landing.rangeScale",         landing.rangeScale,         kRuleDouble, 0.1, 10),
    RULE("landing.rangeFallback",      landing.rangeFallback,      kRuleShort,  1, 32767),
    RULE("landing.autoClearRange",     landing.autoClearRange,     kRuleShort,  1, 32767),
    RULE("combat.repairInhibitFrames", combat.repairInhibitFrames, kRuleFloat,  0, 1000000),
    RULE("combat.nonStrictSpeedBonus", combat.nonStrictSpeedBonus, kRuleDouble, 0.1, 100),
    RULE("combat.afterburnerSpeed",    combat.afterburnerSpeed,    kRuleDouble, 0, 100),
    RULE("combat.afterburnerAccel",    combat.afterburnerAccel,    kRuleDouble, 1, 100),
    RULE("combat.fighterStatBonus",    combat.fighterStatBonus,    kRuleDouble, 0.1, 100),
    RULE("economy.priceMult",          economy.priceMult,          kRuleDouble, 0.1, 10),
    RULE("economy.priceMultBadRecord", economy.priceMultBadRecord, kRuleDouble, 0.1, 10),
    RULE("economy.priceMultDominated", economy.priceMultDominated, kRuleDouble, 0.1, 10),
    RULE("economy.minPrice",           economy.minPrice,           kRuleShort,  1, 32767),
    RULE("economy.tradeInShip",        economy.tradeInShip,        kRuleDouble, 0, 10),
    RULE("economy.tradeInOutfit",      economy.tradeInOutfit,      kRuleDouble, 0, 10),
    RULE("economy.outfitSellBack",     economy.outfitSellBack,     kRuleDouble, 0, 10),
    RULE("economy.escortHire",         economy.escortHire,         kRuleDouble, 0, 10),
    RULE("economy.escortDailyPay",     economy.escortDailyPay,     kRuleDouble, 0, 10),
    RULE("economy.maxHiredEscorts",    economy.maxHiredEscorts,    kRuleShort,  0, 63),
    RULE("economy.captureOddsMax",     economy.captureOddsMax,     kRuleShort,  0, 100),
    RULE("legal.spreadFactor",         legal.spreadFactor,         kRuleDouble, 0, 1),
    RULE_ARR("legal.statusSteps",      legal.statusSteps,          kRuleInt32, 7, 1, 65536),
    RULE_ARR("legal.combatRatingKills", legal.combatRatingKills,   kRuleInt32, 9, 1, 2147483647),
    RULE("legal.dominateKills",        legal.dominateKills,        kRuleInt32,  0, 2147483647),
    RULE("legal.missionSpill",         legal.missionSpill,         kRuleDouble, 0, 2),
    RULE("legal.failDivisor",          legal.failDivisor,          kRuleInt,    1, 32767),
    RULE("legal.abortFactor",          legal.abortFactor,          kRuleInt,    0, 20),
    RULE("mission.takesFuel",          mission.takesFuel,          kRuleFloat,  0, 32000),
    RULE("time.escapePodDaysMin",      time.escapePodDaysMin,      kRuleShort,  0, 16383),
    RULE("time.escapePodDaysRange",    time.escapePodDaysRange,    kRuleShort,  1, 16384),
    RULE_ID("ids.bountyHunterPers",     ids.bountyHunterPers,      kMaxPersons),
    RULE_ID("ids.antiEscortFleetLight", ids.antiEscortFleetLight,  kMaxFleets),
    RULE_ID("ids.antiEscortFleetHeavy", ids.antiEscortFleetHeavy,  kMaxFleets),
    RULE("ids.antiEscortCargoLight",   ids.antiEscortCargoLight,   kRuleShort,  1, 32767),
    RULE("ids.antiEscortCargoHeavy",   ids.antiEscortCargoHeavy,   kRuleShort,  1, 32767),
    RULE("ids.escapePodText",          ids.escapePodText,          kRuleShort,  kFirstResourceID, 32767),
    RULE("spawn.spawnOdds",            spawn.spawnOdds,            kRuleShort,  1, 32767),
    RULE("spawn.inFlightFleetOdds",    spawn.inFlightFleetOdds,    kRuleShort,  2, 32767),
    RULE("spawn.bountyHunterOddsOne",  spawn.bountyHunterOddsOne,  kRuleShort,  1, 32767),
    RULE("spawn.bountyHunterOddsMany", spawn.bountyHunterOddsMany, kRuleShort,  1, 32767),
    RULE("limits.maxShots",            limits.maxShots,            kRuleShort,  kDefaultMaxShots, 32767),
    RULE("limits.maxBeams",            limits.maxBeams,            kRuleShort,  kDefaultMaxBeams, 32767),
    RULE("limits.maxExplosions",       limits.maxExplosions,       kRuleShort,  kDefaultMaxExplosions, 32767),
    RULE("limits.maxSmoke",            limits.maxSmoke,            kRuleShort,  kDefaultMaxSmoke, 32767),
    RULE("ai.respawnDelayTicks",       ai.respawnDelayTicks,       kRuleInt,    0, 1000000),
    RULE("ai.scanRange",               ai.scanRange,               kRuleFloat,  0, 30000),
    RULE("ai.scanChance",              ai.scanChance,              kRuleInt,    0, 100),
    RULE("ai.escortRange",             ai.escortRange,             kRuleInt,    0, 30000),
    RULE("ai.boardCashInDelay",        ai.boardCashInDelay,        kRuleFloat,  0, 1000000),
    RULE("ai.backOffDelay",            ai.backOffDelay,            kRuleFloat,  0, 1000000),
    RULE("ai.escortRangeSq",           ai.escortRangeSq,           kRuleDouble, 302500, 1e10),
    RULE("ai.playFieldLimit",          ai.playFieldLimit,          kRuleInt,    0, 32767),
    RULE("ai.rangeMargin",             ai.rangeMargin,             kRuleDouble, 0, 10),
    RULE("ai.rangeScale",              ai.rangeScale,              kRuleDouble, 0, 100),
    RULE("ai.rangeSlack",              ai.rangeSlack,              kRuleInt,    0, 1000),
    RULE("ai.minShieldWeight",         ai.minShieldWeight,         kRuleDouble, 0, 2),
    RULE("ai.maxShieldWeight",         ai.maxShieldWeight,         kRuleDouble, 0, 2),
    RULE("ai.cloakDistance",           ai.cloakDistance,           kRuleFloat,  0, 30000),
    RULE("ai.killsPerStrength",        ai.killsPerStrength,        kRuleInt,    1, 65536),
    RULE("ai.formDeadband",            ai.formDeadband,            kRuleFloat,  0, 1000),
    RULE("ai.formAccelScale",          ai.formAccelScale,          kRuleDouble, 0, 1000),
    RULE("ai.formDampCap",             ai.formDampCap,             kRuleDouble, 0, 1),
    RULE("ai.rangePad",                ai.rangePad,                kRuleFloat,  0, 1000),
    RULE("ai.dockRange",               ai.dockRange,               kRuleFloat,  0, 30000),
    RULE("ai.jumpDistance",            ai.jumpDistance,            kRuleInt32,  0, 30000),
};
#define kRulesFieldCount (sizeof(kRulesFields) / sizeof(kRulesFields[0]))

static char gRulesFile[256];   /* the file name, for the warnings */

/* one warning line; "" key = the whole file */
static void RulesWarn(const std::string &key, const char *what)
{
    char line[300];

    if (key.empty())
        snprintf(line, sizeof(line), "%s: %s", gRulesFile, what);
    else
        snprintf(line, sizeof(line), "%s: %s: %s", gRulesFile, key.c_str(), what);
    Log(line);
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "%s", line);
}

static const RulesField *FindRule(const std::string &name)
{
    size_t i;

    for (i = 0; i < kRulesFieldCount; i++)
        if (name == kRulesFields[i].name)
            return &kRulesFields[i];
    return NULL;
}

/* a group name: the part before the dot of some key */
static bool IsRuleGroup(const std::string &name)
{
    size_t i;

    for (i = 0; i < kRulesFieldCount; i++)
        if (strncmp(kRulesFields[i].name, name.c_str(), name.size()) == 0 && kRulesFields[i].name[name.size()] == '.')
            return true;
    return false;
}

static bool IsWholeRule(RulesType type)
{
    return type == kRuleShort || type == kRuleInt || type == kRuleInt32;
}

/* one value into element `index' of a field; false = wrong type or out of range */
static bool ReadRuleValue(const RulesField *f, short index, yyjson_val *v, const std::string &key)
{
    char *at;
    char what[120];
    int64_t n;
    double d;

    at = (char *)&gRulesStore + f->offset;
    if (IsWholeRule(f->type)) {
        if (yyjson_is_sint(v)) {
            n = yyjson_get_sint(v);
        } else if (yyjson_is_uint(v)) {
            if (yyjson_get_uint(v) > (uint64_t)f->max)
                n = (int64_t)f->max + 1;
            else
                n = (int64_t)yyjson_get_uint(v);
        } else {
            RulesWarn(key, "not a whole number, default kept");
            return false;
        }
        if (n < (int64_t)f->min || n > (int64_t)f->max) {
            snprintf(what, sizeof(what), "out of range (%.0f..%.0f), default kept", f->min, f->max);
            RulesWarn(key, what);
            return false;
        }
        n -= f->bias;
        if (f->type == kRuleShort)
            ((short *)at)[index] = (short)n;
        else if (f->type == kRuleInt)
            ((int *)at)[index] = (int)n;
        else
            ((int32_t *)at)[index] = (int32_t)n;
        return true;
    }
    if (!yyjson_is_num(v)) {
        RulesWarn(key, "not a number, default kept");
        return false;
    }
    d = yyjson_get_num(v);
    if (!(d >= f->min && d <= f->max)) {
        snprintf(what, sizeof(what), "out of range (%g..%g), default kept", f->min, f->max);
        RulesWarn(key, what);
        return false;
    }
    if (f->type == kRuleFloat)
        ((float *)at)[index] = (float)d;
    else
        ((double *)at)[index] = d;
    return true;
}

static void ReadRule(const RulesField *f, yyjson_val *v, const std::string &key)
{
    char what[60];
    short i;

    if (f->count == 1) {
        ReadRuleValue(f, 0, v, key);
        return;
    }
    if (!yyjson_is_arr(v) || yyjson_arr_size(v) != (size_t)f->count) {
        snprintf(what, sizeof(what), "not an array of %d numbers, defaults kept", f->count);
        RulesWarn(key, what);
        return;
    }
    char saved[sizeof(GameRules)];
    char *at = (char *)&gRulesStore + f->offset;
    size_t bytes = RuleSize(f->type) * f->count;

    memcpy(saved, at, bytes);
    for (i = 0; i < f->count; i++) {
        if (!ReadRuleValue(f, i, yyjson_arr_get(v, i), key + "[" + std::to_string(i) + "]")) {
            memcpy(at, saved, bytes);
            RulesWarn(key, "a bad element, whole array kept at its defaults");
            return;
        }
    }
}

static void ReadRuleObject(yyjson_val *obj, const std::string &prefix)
{
    yyjson_obj_iter iter;
    yyjson_val *key;
    yyjson_val *val;
    const RulesField *f;
    std::string name;

    yyjson_obj_iter_init(obj, &iter);
    while ((key = yyjson_obj_iter_next(&iter)) != NULL) {
        val = yyjson_obj_iter_get_val(key);
        name = prefix + yyjson_get_str(key);
        f = prefix.empty() ? NULL : FindRule(name);
        if (f != NULL)
            ReadRule(f, val, name);
        else if (prefix.empty() && IsRuleGroup(name)) {
            if (yyjson_is_obj(val))
                ReadRuleObject(val, name + ".");
            else
                RulesWarn(name, "not an object, defaults kept");
        } else
            RulesWarn(name, "unknown key, ignored");
    }
}

void RulesJsonLoad(const std::string &path)
{
    FILE *file;
    char *text;
    uint32_t length;
    yyjson_doc *doc;
    yyjson_read_err err;
    yyjson_val *root;
    char what[200];

    file = PlatFileOpen(path.c_str(), "rb");
    if (file == NULL)
        return;
    snprintf(gRulesFile, sizeof(gRulesFile), "%s", PathTail(path.c_str()));
    text = (char *)LoadAFileFP(file, &length);
    if (text == NULL) {
        RulesWarn("", "empty or not readable, all defaults kept");
        return;
    }
    doc = yyjson_read_opts(text, length, YYJSON_READ_ALLOW_BOM, NULL, &err);
    DeallocAPointer(text);
    if (doc == NULL) {
        snprintf(what, sizeof(what), "not valid JSON at byte %u (%s), all defaults kept", (unsigned)err.pos, err.msg);
        RulesWarn("", what);
        return;
    }
    root = yyjson_doc_get_root(doc);
    if (yyjson_is_obj(root))
        ReadRuleObject(root, "");
    else
        RulesWarn("", "not a JSON object, all defaults kept");
    yyjson_doc_free(doc);
}

static yyjson_mut_val *RuleValueJson(yyjson_mut_doc *doc, const RulesField *f, short index)
{
    const char *at;

    at = (const char *)&kDefaultRules + f->offset;
    switch (f->type) {
    case kRuleShort:
        return yyjson_mut_sint(doc, ((const short *)at)[index] + f->bias);
    case kRuleInt:
        return yyjson_mut_sint(doc, ((const int *)at)[index] + f->bias);
    case kRuleInt32:
        return yyjson_mut_sint(doc, ((const int32_t *)at)[index] + f->bias);
    case kRuleFloat:
        return yyjson_mut_real(doc, ((const float *)at)[index]);
    default:
        return yyjson_mut_real(doc, ((const double *)at)[index]);
    }
}

void RulesJsonWriteReference(const std::string &path)
{
    yyjson_mut_doc *doc;
    yyjson_mut_val *root;
    yyjson_mut_val *group;
    yyjson_mut_val *val;
    const RulesField *f;
    const char *dot;
    char *text;
    size_t length;
    size_t i;
    short j;

    doc = yyjson_mut_doc_new(NULL);
    if (doc == NULL)
        return;
    root = yyjson_mut_obj(doc);
    yyjson_mut_doc_set_root(doc, root);
    for (i = 0; i < kRulesFieldCount; i++) {
        f = &kRulesFields[i];
        dot = strchr(f->name, '.');
        group = yyjson_mut_obj_getn(root, f->name, (size_t)(dot - f->name));
        if (group == NULL) {
            group = yyjson_mut_obj(doc);
            yyjson_mut_obj_add(root, yyjson_mut_strncpy(doc, f->name, (size_t)(dot - f->name)), group);
        }
        if (f->count == 1) {
            val = RuleValueJson(doc, f, 0);
        } else {
            val = yyjson_mut_arr(doc);
            for (j = 0; j < f->count; j++)
                yyjson_mut_arr_append(val, RuleValueJson(doc, f, j));
        }
        yyjson_mut_obj_add_val(doc, group, dot + 1, val);
    }
    text = yyjson_mut_write(doc, YYJSON_WRITE_PRETTY_TWO_SPACES | YYJSON_WRITE_NEWLINE_AT_END, &length);
    if (text != NULL) {
        SaveWholeFile(path.c_str(), text, (uint32_t)length);
        free(text);
    }
    yyjson_mut_doc_free(doc);
}
