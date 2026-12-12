/* mapdialog.h -- what the galaxy map's files share: DLOG 2000's items (mapitems.h), the redraw and gate destinations */
#pragma once

#include "mapitems.h"

/* hypergate mode: the gate's destinations into list (room for kSpobHyperLinks), each active system once, in the gate's
   order; returns their count, 0 outside hypergate mode */
short GateDestinations(short *list);
bool IsGateDestination(short sys);

/* the targeted link's active system, or -1 when no link is targeted or its system is hidden */
short TargetedLinkSystem(void);
