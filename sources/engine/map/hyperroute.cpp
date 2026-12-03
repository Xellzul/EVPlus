/* hyperroute.cpp -- the hyper route's array operations and the map's shift-click route edit */

#include "ships.h"
#include "game.h"
#include "gameutil.h"
#include "player.h"
#include "stellar.h"
#include "dialogs.h"
#include "hyperroute.h"

// FUNCTION: EVNOVA 0x004a7e80
// MAC: _CompactHyperRoute i386 0x0000e16a ppc 0x000118c0
/* drops an empty start; a route without hops becomes empty */
void HyperRoute::Compact()
{
    if (hyperRoute[0] == -1) {
        for (short i = 0; i < kMaxHyperRoute - 1; i++)
            hyperRoute[i] = hyperRoute[i + 1];
        hyperRoute[kMaxHyperRoute - 1] = -1;
    }
    if (hyperRoute[1] == -1) {
        for (short i = 0; i < kMaxHyperRoute; i++)
            hyperRoute[i] = -1;
    }
}

// FUNCTION: EVNOVA 0x004a7fc0
// MAC: _SpoolNextHyperRouteDest i386 0x00012103 ppc 0x00015adc
/* after a jump: drops the start when the next hop was reached; a route without a next hop is cleared */
void HyperRoute::Spool()
{
    short group = hyperRoute[1] != -1 ? FindActiveCoLocatedSystem(hyperRoute[1]) : -1;

    if (group == FindActiveCoLocatedSystem(shipData[0].curSystem)) {
        hyperRoute[0] = -1;
        Compact();
    } else if (hyperRoute[1] == -1) {
        for (short i = 0; i < kMaxHyperRoute; i++)
            hyperRoute[i] = -1;
    }
}

// FUNCTION: EVNOVA 0x004a8080
// MAC: _CueNextHyperRouteDest i386 0x0000e2dc ppc 0x00011a9c
/* targets the link to the route's next hop (targetStellar then holds a link index) */
void HyperRoute::Cue()
{
    short sys = hyperRoute[1];

    if (sys == -1)
        return;
    short target = FindActiveCoLocatedSystem(sys);
    for (short i = 0; i < kMaxSystemLinks; i++) {
        if (systemData[shipData[0].curSystem].links[i] != -1) {
            short found = FindActiveCoLocatedSystem(systemData[shipData[0].curSystem].links[i]);
            if (found == target) {
                shipData[0].navTargetKind = kNavTargetLink;
                shipData[0].targetStellar = i;
                statusRedraw[kRedrawNav] = 1;
                break;
            }
        }
    }
}

/* the length as the map opens: up to the first empty hop */
void HyperRoute::Measure()
{
    // BUG (all versions): a full route measures 1, so clicks pick hops from the current system
    len = 1;
    for (short i = 1; i < kMaxHyperRoute; i++) {
        if (hyperRoute[i] == -1) {
            len = i;
            break;
        }
    }
}

/* only the current system left */
void HyperRoute::Clear()
{
    for (short i = 1; i < kMaxHyperRoute; i++)
        hyperRoute[i] = -1;
    hyperRoute[0] = shipData->curSystem;
    len = 1;
}

bool HyperRoute::HasHops() const
{
    for (short i = 1; i < kMaxHyperRoute; i++) {
        if (hyperRoute[i] != -1)
            return true;
    }
    return false;
}

/* shift-click on sys: cuts back to its group, drops the last hop at its position, or appends it; true if appended */
bool HyperRoute::Edit(short sys)
{
    Compact();
    len = -1;
    if (FindFirstCoLocatedSystem(shipData->curSystem) == FindFirstCoLocatedSystem(sys)) {
        for (short i = 0; i < kMaxHyperRoute; i++)
            hyperRoute[i] = -1;
    }
    for (short i = 1; i < kMaxHyperRoute; i++) {
        if (hyperRoute[i] == -1)
            break;
        if (FindFirstCoLocatedSystem(hyperRoute[i]) == FindFirstCoLocatedSystem(sys)) {
            for (short j = i; j < kMaxHyperRoute; j++)
                hyperRoute[j] = -1;
            break;
        }
    }
    for (short i = 1; i < kMaxHyperRoute; i++) {
        if (hyperRoute[i] == -1) {
            len = i;
            break;
        }
    }
    // BUG (all versions): a full route gets len 1, so the appended hop overwrites hyperRoute[1]
    if (len == -1) {
        if (hyperRoute[0] == -1)
            hyperRoute[0] = shipData->curSystem;
        len = 1;
    }

    /* sys must be an active link of the route's end, and the end explored or sys known */
    short prev = shipData->curSystem;
    if (len > 1) {
        prev = hyperRoute[len - 1];
        short active = FindActiveCoLocatedSystem(prev);
        if (active != prev && active != -1)
            prev = active;
    }
    bool linked = false;
    if (systemData[prev].exploreLevel > 0
        || systemData[sys].known != 0) {
        for (short i = 0; i < kMaxSystemLinks; i++) {
            if (systemData[prev].links[i] != -1
                && FindActiveCoLocatedSystem(systemData[prev].links[i]) == sys) {
                linked = true;
                break;
            }
        }
    }

    /* sys at the last hop's position: that hop goes */
    if (len > 0) {
        short last = len - 1;
        short end = hyperRoute[last];
        if (end >= 0 && end < kMaxSystems
            && systemData[sys].pos.h == systemData[end].pos.h
            && systemData[sys].pos.v == systemData[end].pos.v) {
            hyperRoute[last] = -1;
            len--;
            linked = false;
        }
    }
    if (!linked)
        return false;
    if (len != -1) {
        if (hyperRoute[0] == -1)
            hyperRoute[0] = shipData->curSystem;
        hyperRoute[len] = sys;
        len++;
    } else {
        // BUG (all versions): dead branch, len is never -1 here
        hyperRoute[0] = shipData->curSystem;
        hyperRoute[1] = sys;
        len = 2;
    }
    return true;
}

void CompactHyperRoute(void)
{
    HyperRoute::Compact();
}

void SpoolNextHyperRouteDest(void)
{
    HyperRoute::Spool();
}

void CueNextHyperRouteDest(void)
{
    HyperRoute::Cue();
}
