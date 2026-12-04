/* stellar.h -- systems, stellar objects, governments and the map. Notes: Research/notes/stellar.md */
#ifndef STELLAR_H
#define STELLAR_H
#include "shipobj.h"

#define kMissionSystMax     32          /* missionSyst[]: the systems with a red mission arrow */

/* the stellar the player is docked at, or landed on */
extern SpobRecord *dockedPort;

extern void CompactHyperRoute(void);
extern void AutoSetExploration(short sys, short maxDepth, short level);
extern short CalcPortDemand(short commodity, uint32_t flags);
extern void SpoolNextHyperRouteDest(void);
extern void DrawMapInFloatingFrame(void);
extern void ColorCodeShip(ShipObj *ship, RGBColor *color);
extern void ColorCodeStellar(SpobRecord *spob, RGBColor *color);
extern void ColorCodeSystem(short sys, RGBColor *color);
extern short nagCount;
extern void DisplayMessage(short id);
extern void DisposeDialogs(void);
extern void DoSystemMap(void);
extern void DrawEscortMenuInFrame(void);
extern short EscapeStellarSearch(short system);
extern void FadeScreenIn(void);
extern void FadeScreenOut(void);
extern short FindActiveCoLocatedSystem(short sys);
/* sys's next link slot after from (back: the previous) whose system is shown, wrapping, so the only one can be from;
   from -1 or out of range starts at the first (back: the last); -1 when none; count gets how many are shown */
extern short NextShownLink(short sys, short from, bool back, short *count = nullptr);
extern short FindNearestStellar(ShipObj *ship);
extern short FindNearestThreatToPlayer(void);
extern void HandleStatus(void);
extern void HandleStellarSystemVisibility(void);
extern void SetupDialogs(void);
extern void InitStatus(void);
extern float RandomSkillLevel(short type);
extern void RecalcMissionSystsForMap(void);
void RecursiveAutoExplore(short sys, short depth, short level);
short RecursiveEscapeStellarSearch(short sys);
extern void ShowEscortMenu(void);
extern Boolean SetupPortAvailableItems(SpobRecord *spob);
extern void SetupPortAvailableShipTypes(SpobRecord *port);
extern bool PortOffersTech(const SpobRecord *port, short techLevel);
extern void ShowFloatingMap(void);
/* the in-flight map's system under the mouse: -1 the current one, a link slot, or -2 none */
extern short FloatingMapClick(void);
extern Boolean StellarsAreDistant(short a, short b);
extern Boolean StellarsAreIdentical(short a, short b);
extern Boolean SystemHasService(short sysID, short kind);
extern Boolean SystemIsInhabited(short sys);
extern Boolean SystemTradesGoods(short sysID, short commodity);
extern short SystemPriceLevels(short sysID, short commodity);
extern void SystemDisasterLevels(short sysID, short commodity, short *raised, short *lowered);
extern short PortJunk(short stellar, bool buys);
extern void SystemJunkLevels(short sysID, short *levels);  /* levels: kMaxJunks entries */
extern Boolean ValidAuxShipSystem(short sys, short mission);
extern Boolean canZoomIn;
extern Boolean canZoomOut;
extern RGBColor *cyanColor;
extern short maxAutoExploreJumps;
extern RGBColor floatingBorderColor;
extern double floatingMapZoom;
extern short hypergateMapModeStellar;
extern PicHandle mapBackgroundPic;
extern PicHandle nebulaPic[32][7];
extern double mapZoom;
/* the galaxy and in-flight maps' zoom step (galaxy units per logical pixel) and its limits; zoom in multiplies, zoom
   out divides, so the levels stay powers of 0.75 */
constexpr double kMapZoomStep = 0.75;
constexpr double kMapZoomInLimit = 0.5;     /* zoom in while above it */
constexpr double kMapZoomOutLimit = 2.0;    /* zoom out while below it */
extern short missionSyst[];
extern short selSystem;
extern Boolean showClearRouteButton;
extern DialogPtr shipDescDialog;
extern DialogPtr newsDialog;

extern Boolean GovtAllies(short a, short b);
extern Boolean GovtEnemies(short a, short b);
extern short SpawnStellarDefenseShip(short stellar);

#endif
