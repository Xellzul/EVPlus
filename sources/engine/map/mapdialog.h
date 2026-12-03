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

/* the map dialog's update proc: the whole dialog, or only the map while partialMapDialogUpdate is set */
void MapDialogUpdate(void);

/* the active system of the gate's hyperLinks[link] destination, or -1 */
short GateDestSystem(short link);
