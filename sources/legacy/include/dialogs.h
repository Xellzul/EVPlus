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

/* the outfitter's and shipyard's icon grids and description boxes */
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
extern Rect listScreenRect[];
extern Rect listPicScreenRect[];
extern short selOutfitListItem;
extern short outfitScroll;
extern short selShipListItem;
extern short shipyardScroll;
extern RGBColor shopGridColor[2];
bool IsGridKey(Key k);
short GridCellAt(Point where, const Rect &grid);   /* the cell under where, -1 when none */
ShopGrid OutfitGrid(void);
ShopGrid ShipyardGrid(void);

/* dialog drawing, the stock alerts and small input dialogs, the shared text colours and title font */
extern std::string textInputString;
extern RGBColor redRGB;
extern const RGBColor betterRGB;    /* green: a better or raised value */
extern const RGBColor worseRGB;     /* red: a worse or lowered value */
extern short gTimesFont;
void DrawDialog(DialogPtr dlg);
Point DialogMouse(DialogPtr dlg); /* the mouse in dlg's logical coordinates, read through its drawn pixels */
void DrawDialogBackground(UI::Painter &p, PicHandle pics[3], const Rect &box, bool onePicture);
void EVNoteAlert(const std::string &text);
Boolean EVYesNoDialog(const std::string &prompt);
Boolean EVTextInputDialog(const std::string &prompt, const std::string &initial, short maxLen);
int32_t DoQuantityDialog(int32_t maxCount, short mode);
Boolean DoNewPilotNameDialog(Boolean *wantStrictPlay);

/* the picture buttons */
#define kMissionButtonLabelCount 2
extern RGBColor buttonColor[3];
extern short buttonFontID;
extern short buttonFontSize;
extern TargetContainer buttonPort;
extern unsigned char missionButtonLabel[kMissionButtonLabelCount][256];
void InitButtons(void);
void CreateButtonPort(void);
void DisposeButtons(void);
void DrawButton(UI::Painter &p, const Rect &bounds, const unsigned char *label, short state,
                short selected, PicHandle pic);

/* the text dialog, the scrolling description text and desc-resource movies */
/* desc-resource display flags */
#define kDescMovieAfter     0x0001
#define kDescMovieDoubled   0x0002
#define kDescMovieFade      0x0004
extern DialogPtr textDialog;
extern char textShowString[kLongTextSize];
extern char descTextPtr[kLongTextSize];
extern short descResourcePictId;
extern Boolean canScrollTextDown;
extern Boolean canScrollTextUp;
extern uint32_t lastTextScrollTime;
void ShowTextDialog(Boolean allowMap, Boolean showMovie);
void PlayQTMovie(unsigned char *name, unsigned char doubled, unsigned char fade);

/* the spaceport dialog and the helpers its sub-dialogs share */
extern DialogPtr portDialog;
extern Boolean canDoMissions;
extern Boolean didBuyShip;
extern Boolean didOutfit;
extern float priceFluxMult[2];
void DoPortDialog(SpobRecord *spob, short stellar);
void PortDialogUpdate(void);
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

/* the outfitter, the shipyard and the trade center */
/* the trade center's and outfitter's quantity limit */
#define kMaxTradeQty   0x7d00
extern DialogPtr outfitDialog;
extern DialogPtr shipyardDialog;
extern DialogPtr tradeDialog;
extern Boolean canBuy;
extern Boolean canSell;
extern Boolean boughtID;
extern Boolean boughtMap;
extern Boolean portBuysNoOutfits;
extern PicHandle previewPic;
extern short previewPicID;
extern char dialogDescTextPtr[kLongTextSize];
extern short lastClickItem;
extern uint32_t lastClickTime;
extern short selShipyardItem;
extern short shipBuyMode;
extern short selTradeItem;
void DoOutfitDialog(void);
void OutfitDialogUpdate(void);
void DoShipyardDialog(void);
void ShipyardDialogUpdate(); /* unprototyped: the 1.1.1 DoShipyardDialog passes it the dialog */
void DoTradeDialog(void);

/* the bar and race dialogs */
extern DialogPtr barDialog;
extern DialogPtr raceDialog;
extern short raceCount;
extern short raceWinner;
extern PicHandle raceButtonPic[4][4];
void DoBarDialog(void);

/* the comm, haggle, plunder, escort and capture dialogs */
extern DialogPtr commDialog;
extern DialogPtr haggleDialog;
extern DialogPtr plunderDialog;
extern DialogPtr captureDialog;
extern ShipObj *commShip;
extern short haggleMode;
extern Boolean hatesPlayer;
extern short captureOdds;
extern short salvageType;
extern int32_t salvageCredits;
extern short salvageFuelQty;
extern Boolean canSellEscort;
extern Boolean canUpgradeEscort;
void DoCommDialog(short ship);
void DoPlanetCommDialog(short stellar);
void DoPlunderDialog(void);
/* what the player makes of a captured ship; None when the game quits during the choice */
enum class CaptureUse : unsigned char { None, Flagship, Escort };
CaptureUse DoCapturedShipAssignmentDialog(void);

/* the mission dialogs and the mission list */
extern DialogPtr missionDialog;
extern DialogPtr missionInfoDialog;
extern Boolean reenterMissionDialog;
extern Boolean canRefuseMission;
extern Boolean showAbortMissionButton;
extern short selMissionListItem;
extern short missionsOutside;
extern uint32_t missionOfferTime;
extern short greenMissionSyst;
extern Boolean multiArrowsOnSingleSystem;
void DoMissionDialog(void);
void DoMissionInfoDialog(void);
void MissionDialogUpdate(void);
void SingleMissionDialogUpdate(void);
void MissionListDefinition(short lMessage, Boolean lSelect, Rect *lRect, Point *lCell,
                           int32_t lDataOffset, int32_t lDataLen, ScrollRec **lHandle);

/* the player info dialog and the map dialog */
extern DialogPtr infoDialog;
extern DialogPtr mapDialog;
void DoPlayerInfoDialog(void);
bool DoSystemSearch(void); /* true = a system found: selected, mapScroll on it */

/* the main screen and menu: app state, the prefs and key dialogs */
extern Boolean gQuit;
extern Boolean screenFaded;
extern ShortPoint menuTopCorner;
extern Boolean mainScreenBackgroundDirty;
void DoPrefsDialog(void);
void DoKeyDialog(void);

/* per-type name tables, cargo base prices and the docked port's item lists */
extern std::string shipCommNames[768];
extern std::string shipyardLongNames[768];
extern bool shipVariantName[768];       /* the ship's resource name has a ";" suffix */
extern std::string govtShortNames[256];
extern std::string lcOutfitName[512];
extern std::string lcPluralOutfitName[512];
extern short basePrice[];
extern short dockedPortItems[];
extern short dockedPortShipTypes[];

#endif
