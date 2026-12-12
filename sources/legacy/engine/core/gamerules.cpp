/* gamerules.cpp -- the one GameRules object; only the loader (rulesjson.cpp) writes it */
#include "gamerules.h"
#include "ai.h"

GameRules gRulesStore = kDefaultRules;
#ifndef EVPLUS_RULES_CONSTEXPR
const GameRules &gameRules = gRulesStore;
const AITuning &aiTune = gRulesStore.ai;
#endif
