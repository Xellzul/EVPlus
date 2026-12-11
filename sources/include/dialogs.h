/* dialogs.h -- the game's own dialogs and the widgets they share. Notes: Research/notes/dialogs.md */
#ifndef DIALOGS_H
#define DIALOGS_H
#include <string>
#include "gameconst.h"
#include "macport.h"
#include "shipobj.h"
#include "soundtool.h"

namespace UI {
class Painter;
struct TextSpec;
}

/* desc-resource display flags */
#define kDescMovieAfter     0x0001
#define kDescMovieDoubled   0x0002
#define kDescMovieFade      0x0004

/* the trade center's and outfitter's quantity limit */
#define kMaxTradeQty   0x7d00

/* the grid filters' arrow keys */
constexpr Key kGridLeftKey = Key::Left;
constexpr Key kGridRightKey = Key::Right;
constexpr Key kGridUpKey = Key::Up;
constexpr Key kGridDownKey = Key::Down;
constexpr Key kGridPageUpKey = Key::PageUp;
constexpr Key kGridPageDownKey = Key::PageDown;

/* A shop's icon grid: the list for sale (packed, -1 after the last), the entry in the top-left cell and the
   selected cell */
struct ShopGrid {
    const short *list;
    short size;             /* entries in list */
    short &scroll;          /* a multiple of kGridCols */
    short &cell;            /* -1 = none */

    short Count() const;                            /* entries listed */
    bool CanScrollUp() const { return scroll >= kGridCols; }
    bool CanScrollDown() const { return scroll < Count() - kGridCells; }
    short Move(Key k);                              /* moves the cell for a grid key; the item now in it */
    short Pick(short at);                           /* selects cell at, or none when it is empty; its item */
    short ScrollRow(short rows);                    /* scrolls rows (-1 or 1); the cell follows its item while on
                                                       the page, else none; the item now in it */
    bool WheelHit(int wheel, short upItem, short downItem, short *itemHit) const;
};
/* A shop description box's wheel scroll in pixel rows: back to the top when its owner (the selected item) changes */
struct DescScroll {
    int scroll = 0;
    short owner = -1;
    int max = 0;            /* from the last Draw: the overflow rounded up to whole lines, 0 when the text fits */
    int lineHeight = 0;     /* from the last Draw */

    void Reset();
    /* the box filled black and text drawn wrapped in it, scrolled; owner is the item the text describes */
    void Draw(UI::Painter &p, const Rect &box, const void *text, uint32_t length, const UI::TextSpec &spec,
              const TextSpan *spans, int spanCount, short owner);
    /* over dialog's item box, a notch scrolls an overflowing text a line (the dialog is redrawn when it moved)
       and *wheel becomes 0 */
    void Wheel(int *wheel, Point where, DialogPtr dialog, short item);
};
bool IsGridKey(Key k);
short GridCellAt(Point where, const Rect &grid);   /* the cell under where, -1 when none */
ShopGrid OutfitGrid(void);
ShopGrid ShipyardGrid(void);

void CommDialogUpdate(void);
extern void MissionListDefinition(short lMessage, Boolean lSelect, Rect *lRect, Point *lCell,
                         int32_t lDataOffset, int32_t lDataLen, ScrollRec **lHandle);
extern Boolean reenterMissionDialog;
extern short adviceDisasterRandom;
extern Boolean willTakeBribe;
extern Boolean hasDemandedTribute;
extern Boolean commShipXeno;
extern short commDialogMode;
extern Boolean shipyardEgg;
extern void DisposeButtons(void);
extern void DoBarDialog(void);
/* what the player makes of a captured ship; None when the game quits during the choice */
enum class CaptureUse : unsigned char { None, Flagship, Escort };
extern CaptureUse DoCapturedShipAssignmentDialog(void);
extern void DoCommDialog(short ship);
extern void DoEscortDialog(ShipObj *ship);
extern void DoKeyDialog(void);
extern void DoMissionDialog(void);
extern void DoMissionInfoDialog(void);
extern void DoOutfitDialog(void);
extern void DoPlayerInfoDialog(void);
extern void DoPlunderDialog(void);
extern void DoPortDialog(SpobRecord *spob, short stellar);
extern void DoPrefsDialog(void);
extern void DoRaceDialog(void);
void DoShipyardDescription(void);
extern void DoShipyardDialog(void);
extern bool DoSystemSearch(void);          /* true = a system found: selected, mapScroll on it */
extern void DoTradeDialog(void);
extern void DrawButton(UI::Painter &p, const Rect &bounds, const unsigned char *label, short state,
                       short selected, PicHandle pic);
extern Boolean EVTextInputDialog(const std::string &prompt, const std::string &initial, short maxLen);
extern Boolean DoNewPilotNameDialog(Boolean *wantStrictPlay);
void HaggleDialogUpdate(void);
extern void InitButtons(void);
extern void CreateButtonPort(void);
extern void MissionDialogUpdate(void);
short DoShipCommPayment(void);
void OutfitDialogUpdate(void);
void PlunderDialogUpdate(void);
extern void PrefsDialogUpdate(void);
extern void RandomizeNewsDialog(void);
extern void DrawDialog(DialogPtr dlg);
extern Point DialogMouse(DialogPtr dlg); /* the mouse in dlg's logical coordinates, read through its drawn pixels */
extern void DrawDialogs(void);                  /* every visible dialog drawn and shown, the first opened first */
void SetPlunderValues(void);
void SetupMissionInfoList(void);
extern void SetupPlayerInfoText(void);
extern void ShowTextDialog(Boolean allowMap, Boolean showMovie);
extern void ShipDescDialogUpdate(void);
void ShipyardDialogUpdate(); /* unprototyped: the 1.1.1 DoShipyardDialog passes it the dialog */
extern void DoNewsDialog(void);
extern void BarDialogUpdate(void);
void CapturedAssignmentDialogUpdate(void);
void NewsDialogUpdate(void);
void EscortDialogUpdate(void);
void KeyDialogUpdate(void);
extern void SingleMissionDialogUpdate(void);
void MissionInfoDialogUpdate(void);
void PlayerInfoDialogUpdate(void);
void RaceDialogUpdate(void);
void PlanetCommDialogUpdate(void);
extern void DoPlanetCommDialog(short stellar);
extern void PortDialogUpdate(void);
/* after a sub-dialog closed over `self`: redraw the spaceport dialogs and flag `self` for redraw */
void RedrawAfterSubDialog(DialogPtr self);
/* the galaxy map, not in hypergate mode; the nav target is put back afterwards */
void OpenMapKeepingNav(void);
/* OpenMapKeepingNav, then RedrawAfterSubDialog(self) */
void MapFromDialog(DialogPtr self);
/* the player info dialog, then RedrawAfterSubDialog(self) */
void PlayerInfoFromDialog(DialogPtr self);
/* whether any active mission is not hidden */
Boolean AnyMissionShown(void);
/* if AnyMissionShown: the mission info dialog, then RedrawAfterSubDialog(self) */
void MissionInfoFromDialog(DialogPtr self);
/* a mission offer from `venue`; RedrawAfterSubDialog(self) when one was made */
void OfferFromDialog(short venue, DialogPtr self);
/* filter checks: each sets *itemHit and returns 1 when it applies */
/* absquatulateStr is set (forced takeoff): leaveItem */
Boolean LeaveRequested(short leaveItem, short *itemHit);
/* missionOfferTime has passed: offerItem, and missionOfferTime is set 30-59 ticks ahead */
Boolean OfferDue(short offerItem, short *itemHit);
/* QuickKeyCheckHandler, then the map, player info or missions key while that dialog is closed; -1 skips a key */
/* press: the dialog's key event's press, nullptr to read the held keys */
Boolean QuickKeyHit(const KeyPress *press, short mapItem, short infoItem, short missionsItem, short *itemHit);
extern void TextDialogUpdate(void);
void TradeDialogUpdate(void);
extern PicHandle barBackgroundPic;
extern char barDescText[2048];
extern PicHandle barPic;
extern short basePrice[];
extern Boolean boughtID;
extern Boolean boughtMap;
extern RGBColor buttonColor[3];
extern short buttonFontID;
extern short buttonFontSize;
extern TargetContainer buttonPort;
extern Boolean canBuy;
extern Boolean canRefuseMission;
extern Boolean canScrollTextDown;
extern Boolean canScrollTextUp;
extern Boolean canSell;
extern Boolean canSellEscort;
extern Boolean canUpgradeEscort;
extern PicHandle captureBackgroundPic;
extern short captureOdds;
extern PicHandle commBackgroundPic;
extern ShipObj *commShip;
extern PicHandle commShipPic;
extern short descResourcePictId;
extern Boolean didBuyShip;
extern Boolean didOutfit;
extern short dockedPortItems[];
extern short dockedPortShipTypes[];
extern uint32_t ambientNoiseDelay;
extern Sound *planetSnd;
extern int32_t initialHaggleVal;
extern Rect listScreenRect[];
extern float bribeFlux;
extern char descTextPtr[kLongTextSize];
extern PicHandle newsPic;
extern Rect listPicScreenRect[];
extern char dialogDescTextPtr[kLongTextSize];
extern short lastClickItem;
extern short selMissionInfoListItem;
extern PicHandle missionInfoBackgroundPic;
extern PicHandle outfitBackgroundPic;
extern short selOutfitListItem;
extern short keyDialogSel;
extern short selOutfitItem;
extern short selShipyardItem;
extern std::string shipCommNames[768];
extern PicHandle shipDescBackgroundPic;
extern PicHandle bigShipPic;
extern short selShipListItem;
extern short shipyardScroll;
extern std::string shipyardLongNames[768];
extern bool shipVariantName[768];       /* the ship's resource name has a ";" suffix */
extern PicHandle shipyardBackgroundPic;
extern Boolean canDoMissions;
extern DialogPtr portDialog;
extern PicHandle portBackgroundPic;
extern std::string textInputString;
extern char textShowString[kLongTextSize];
extern short gTimesFont;
extern std::string govtShortNames[256];
extern short greenMissionSyst;
extern PicHandle haggleBackgroundPic;
extern short haggleMode;
extern int32_t haggleVal;
extern Boolean hatesPlayer;
extern short lastRaceWinner;
extern uint32_t lastTextScrollTime;
extern std::string lcOutfitName[512];
extern std::string lcPluralOutfitName[512];
extern Boolean mainScreenBackgroundDirty;
extern DialogPtr missionDialog;
extern short missionsOutside;
extern uint32_t missionOfferTime;
extern Boolean multiArrowsOnSingleSystem;
extern short nextPortMission;
extern DialogPtr outfitDialog;
extern short outfitScroll;
extern PicHandle playerInfoBackgroundPic[3];
extern short selPlayerInfoMode;
extern std::string playerInfoText[3];
extern PicHandle plunderBackgroundPic;
extern Boolean portBuysNoOutfits;
extern PicHandle previewPic;
extern short previewPicID;
extern float priceFluxMult[2];
extern int32_t raceBetAmount;
extern short raceCount;
extern PicHandle raceBackgroundPic;
extern short racePick;
extern short raceWinner;
extern RGBColor redRGB;
extern const RGBColor betterRGB;    /* green: a better or raised value */
extern const RGBColor worseRGB;     /* red: a worse or lowered value */
extern Boolean releaseCommEscort;
extern short responseRandom;
extern short salvageAmmoQty;
extern DialogPtr tradeDialog;
extern int32_t salvageCredits;
extern short salvageFuelQty;
extern short salvageQty;
extern short salvageType;
extern short selMissionListItem;
extern short selTradeItem;
extern short shipBuyMode;
extern std::string shipClassStr;
extern std::string shipGovtStr;
extern DialogPtr shipyardDialog;
extern RGBColor shopGridColor[2];
extern Boolean showAbortMissionButton;
extern PicHandle textDialogBackgroundPic[3];
extern PicHandle tradeBackgroundPic;
extern DialogPtr barDialog;
extern DialogPtr captureDialog;
extern DialogPtr commDialog;
extern DialogPtr haggleDialog;
extern DialogPtr infoDialog;
extern DialogPtr mapDialog;
extern DialogPtr missionInfoDialog;
extern DialogPtr plunderDialog;
extern DialogPtr raceDialog;
extern DialogPtr keyDialog;
extern DialogPtr prefsDialog;
extern DialogPtr textDialog;
extern DialogPtr qtyDialog;

extern void EVNoteAlert(const std::string &text);
extern PicHandle raceButtonPic[4][4];

extern Boolean EVYesNoDialog(const std::string &prompt);
extern Boolean gQuit;
extern uint32_t lastClickTime;
extern Boolean screenFaded;

extern ShortPoint menuTopCorner;

extern Boolean TextDialogFilter(DialogPtr unused, const DialogEvent &ev, short *itemHit);
extern TEHandle offerTextHandle;
#define kMissionButtonLabelCount 2
extern unsigned char missionButtonLabel[kMissionButtonLabelCount][256];
extern TEHandle textDialogTextHandle;
extern short DoHaggleDialog(Boolean raise, short chance);
extern void ScrollDialogText(DialogPtr dlg, short item, TEHandle hTE,
                             short dv, Boolean force);
extern void PlayQTMovie(unsigned char *name, unsigned char doubled,
                        unsigned char fade);
extern int32_t DoQuantityDialog(int32_t maxCount, short mode);
extern ScrollRec **missionList;

extern void DrawDialogBackground(UI::Painter &p, PicHandle pics[3], const Rect &box, bool onePicture);

#endif
