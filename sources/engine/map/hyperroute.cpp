/* hyperroute.cpp -- the player's hyper route and the map's shift-click route edit */

#include "ships.h"
#include "game.h"
#include "stellar.h"
#include "dialogs.h"
#include "hyperroute.h"

HyperRoute hyperRoute;

/* after a jump: drops the next jump when its system was reached */
void HyperRoute::Spool()
{
    if (count == 0 || FindActiveCoLocatedSystem(systems[0]) != FindActiveCoLocatedSystem(shipData[0].curSystem))
        return;
    for (short i = 0; i < count - 1; i++)
        systems[i] = systems[i + 1];
    count--;
}

// FUNCTION: EVNOVA 0x004a8080
// MAC: _CueNextHyperRouteDest i386 0x0000e2dc ppc 0x00011a9c
/* targets the link to the route's next jump (targetStellar then holds a link index) */
void HyperRoute::Cue()
{
    short sys = Next();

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

void HyperRoute::Clear()
{
    count = 0;
}

/* a jump whose system mission bits have hidden goes to the visible system at the same map spot instead;
   with none there, the route ends before that jump */
void HyperRoute::RemapUnloaded()
{
    for (short i = 0; i < count; i++) {
        if (!systemData[systems[i]].loaded) {
            systems[i] = FindActiveCoLocatedSystem(systems[i]);
            if (systems[i] == -1) {
                count = i;
                break;
            }
        }
    }
}

/* shift-click on sys: cuts back to its group, drops the last jump at its position, or appends it; Full when it
   would have been appended but the route has no room */
RouteEdit HyperRoute::Edit(short sys)
{
    if (FindFirstCoLocatedSystem(shipData->curSystem) == FindFirstCoLocatedSystem(sys))
        count = 0;
    for (short i = 0; i < count; i++) {
        if (FindFirstCoLocatedSystem(systems[i]) == FindFirstCoLocatedSystem(sys)) {
            count = i;
            break;
        }
    }

    /* sys must be an active link of the route's end, and the end explored or sys known */
    short prev = shipData->curSystem;
    if (HasJumps()) {
        prev = Last();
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

    /* sys at the last jump's position: that jump goes */
    short end = count > 0 ? Last() : -1;
    if (end >= 0 && end < kMaxSystems && systemData[sys].pos.h == systemData[end].pos.h
        && systemData[sys].pos.v == systemData[end].pos.v) {
        count--;
        linked = false;
    }
    if (!linked)
        return RouteEdit::None;
    if (count >= kMaxHyperRoute)
        return RouteEdit::Full;
    systems[count++] = sys;
    return RouteEdit::Appended;
}
