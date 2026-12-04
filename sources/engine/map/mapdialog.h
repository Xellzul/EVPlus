/* mapdialog.h -- what the galaxy map's files share: DLOG 2000's items, the redraw and gate destinations */
#pragma once

/* DLOG 2000's items; 1 is kItemAccept and 3 kMapPictItem */
constexpr short kMapInfoItem = 2;           /* the selected system's panel */
constexpr short kMapZoomOutItem = 4;
constexpr short kMapZoomInItem = 5;
constexpr short kMapRouteItem = 6;          /* the destination and route panel */
constexpr short kMapCursorItem = 7;
constexpr short kMapClearRouteItem = 8;
constexpr short kMapBordersItem = 9;
constexpr short kMapSearchItem = 10;

/* the map dialog's update proc: the whole dialog redrawn */
void MapDialogUpdate(void);

/* hypergate mode: the gate's destinations into list (room for kSpobHyperLinks), each active system once, in the gate's
   order; returns their count, 0 outside hypergate mode */
short GateDestinations(short *list);
bool IsGateDestination(short sys);

/* the targeted link's active system, or -1 when no link is targeted or its system is hidden */
short TargetedLinkSystem(void);
