/* gametypes.h -- shared record and runtime-object layouts; types only. Notes: Research/notes/gametypes.md */
#ifndef GAMETYPES_H
#define GAMETYPES_H
#include <string>
#include "gameconst.h"
#include "keycodes.h"

/* the Toolbox flag type: the port's is signed, Carbon's unsigned char */
typedef char Boolean;

typedef struct FloatPoint {
    float                  x;
    float                  y;
} FloatPoint;

typedef struct MapScroll {
    short                  h;
    short                  v;
} MapScroll;
#define SalvageAmmo unsigned short
#define ShipClassID unsigned short
#define PStrChar unsigned char
extern MapScroll mapScroll;

typedef struct StringListRec {
    unsigned short         count;
} StringListRec;

typedef struct AnimDelta {
    short                  width;
    short                  height;
} AnimDelta;

typedef unsigned char Str255[256];

typedef struct DialogRecord *DialogPtr;

typedef struct PictCacheSlot {
    short                  picID;
    char pad02[0x2];
    uint32_t          stamp;
} PictCacheSlot;

typedef struct ResRecord {
    struct RezFile         *rez;
    int32_t                   index;
    uint32_t          type;
    short                  id;
    char                   name[258];
} ResRecord;

/* one resource type in a RezFile's type table, stride 0x0c. */
typedef struct RezTypeEntry {
    uint32_t          type;
    ResRecord              *first;
    uint32_t          count;
} RezTypeEntry;

/* BurgerLib's RezHeader_t (0x24 bytes), then the port's type table */
typedef struct RezFile {
    void                   (*decompress[3])(unsigned char *dst, unsigned char *src,
                                            uint32_t length, uint32_t packLength);
    uint32_t          groupCount;
    uint32_t          nameCount;
    void                   *file;
    struct RezGroup        **groups;
    struct RezName         **names;
    uint32_t          flags;
    RezTypeEntry           *types;
    uint32_t          typeCount;
} RezFile;

/* one parallax star slot (starData[], stride 0x14) */
typedef struct StarSlot {
    struct SpriteRec       *sprite;
    Boolean                   live;
    char pad05[0x1];
    short                  frame;
    float                  depth;
    FloatPoint             pos;
} StarSlot;

/* one explosion in explodData, stride 0x18, kMaxExplods entries */
typedef struct BoomSlot {
    struct SpriteRec      *sprite;
    FloatPoint             pos;
    short                  type;
    float                  timer;
    float                  delay;
} BoomSlot;

/* one smoke slot in smokeData, stride 0x18 */
typedef struct DebrisSlot {
    struct SpriteRec      *sprite;
    FloatPoint             pos;
    short                  type;
    float                  timer;
    float                  angle;
} DebrisSlot;
extern DebrisSlot *smokeData;

/* one escape pod, stride 0x18, 32 entries */
typedef struct PodObj {
    struct SpriteRec      *sprite;
    FloatPoint             pos;
    FloatPoint             vel;
    float                  life;
} PodObj;
extern PodObj *podData;

typedef struct UnsignedWide {
    uint32_t          lo;
    uint32_t          hi;
} UnsignedWide;

typedef struct DateTimeRec {
    short                  year;
    short                  month;
    short                  day;
    short                  hour;
    short                  minute;
    short                  second;
    short                  dayOfWeek;
} DateTimeRec;

/* 8 bits per channel */
struct RGBColor {
    unsigned char          red;
    unsigned char          green;
    unsigned char          blue;

    /* from 0x00RRGGBB */
    static constexpr RGBColor FromRGB24(uint32_t c)
    {
        return { (unsigned char)(c >> 16), (unsigned char)(c >> 8), (unsigned char)c };
    }
    static constexpr RGBColor Grey(unsigned char v) { return { v, v, v }; }
};

/* ship paint: a level per channel added to the sprite tint, 0..31 from data, 0x20 = neutral; not a colour */
struct ShipPaint {
    unsigned short         red;
    unsigned short         green;
    unsigned short         blue;

    /* from 0x00RRGGBB: top 5 bits per byte */
    static constexpr ShipPaint FromRGB24(uint32_t c)
    {
        return { (unsigned short)(c >> 19 & 0x1f), (unsigned short)(c >> 11 & 0x1f), (unsigned short)(c >> 3 & 0x1f) };
    }
    static constexpr ShipPaint Neutral() { return { 0x20, 0x20, 0x20 }; }
    bool IsUnset() const { return red == 0 && green == 0 && blue == 0; }
};
static_assert(sizeof(ShipPaint) == 6, "ShipPaint is part of the pilot file");

#pragma pack(push, 1)
typedef struct Rect {
    short                  top;
    short                  left;
    short                  bottom;
    short                  right;
} Rect;
#pragma pack(pop)

typedef struct ShortPoint {
    short                  h;
    short                  v;
} ShortPoint;
extern ShortPoint menuButtonPos[];

/* one beam in beamData, stride 0x22, 64 entries */
typedef struct BeamRecord {
    ShortPoint             head;
    ShortPoint             tail;
    ShortPoint             lastHead;        /* unused */
    ShortPoint             lastTail;        /* unused */
    short                  state;
    short                  frame;
    short                  weapType;
    short                  owner;
    short                  target;
    short                  lane;
    short                  mount;
    short                  targetIsShot;
    unsigned char          disableOnly;
    char pad21;
} BeamRecord;

typedef struct GovtRecord {
    unsigned char          name[32];
    unsigned short         flags;
    unsigned short         flags2;
    unsigned short         scanMask;
    short                  classes[4];
    short                  allies[4];
    short                  enemies[4];
    short                  voiceType;
    short                  voiceClass;
    short                  interfaceID;
    short                  newsPict;
    short                  crimeTol;
    short                  penalties[5];
    short                  initialRec;
    short                  scanFine;
    short                  inhJam[4];
    char                   pad5E[2];
    float                  maxOdds;
    float                  skillMult;
    int32_t                   requires[2];
    RGBColor               rgb;
    ShipPaint              rgb2;
    Boolean                   reinfInhibited;
    Boolean                   iffScrambled;
    unsigned char          blessesPlayer[2];
    Boolean                   loaded;
    char                   pad87;
} GovtRecord;

typedef struct SpobRecord {
    struct SpriteRec       *sprite;
    ShortPoint             pos;
    short                  index;
    short                  govt;
    short                  minStatus;
    short                  type;
    short                  deadType;
    short                  techLevel;
    short                  system;
    short                  specialTech[8];
    short                  customPict;
    short                  customSound;
    short                  daysDominated;
    short                  weapon;
    short                  burstShots;
    uint32_t          flags;
    unsigned short         flags2;
    char                   pad36[2];
    int32_t                   landingFee;
    int32_t                   deadCounter;
    int32_t                   strength;
    Boolean                   loaded;
    Boolean                prepared;
    Boolean                dominated;
    Boolean                   defenseActive;
    unsigned char          name[32];
    char                   onDominate[255];
    char                   onRelease[255];
    char                   onDestroy[255];
    char                   onRegen[255];
    short                  defenseDude;
    short                  defWaveSize;
    short                  defCount;
    short                  tribute;
    short                  gravity;
    short                  explodType;
    short                  animDelay;
    short                  frame0Bias;
    short                  numFrames;
    short                  curFrame;
    short                  nextFrame;
    short                  deadDays;
    short                  deadDaysLeft;
    short                  hyperLinks[8];
    char                   pad48e[2];
    float                  frameTimer;
    float                  reloadTimer;
} SpobRecord;

/* one explosion type (explodType[], stride 8) */
typedef struct BoomRecord {
    float                  frameRate;
    short                  sound;
    short                  graphic;
} BoomRecord;

typedef struct AsteroidObj {
    struct SpriteRec      *sprite;
    FloatPoint             pos;
    FloatPoint             vel;
    float                  frame;
    float                  frameRate;
    short                  strength;
    short                  type;
    Boolean                   active;
    char                   pad21[3];
} AsteroidObj;

typedef struct BoxObj {
    struct SpriteRec      *sprite;
    FloatPoint             pos;
    FloatPoint             vel;
    float                  timer;
    float                  angle;
    short                  system;
    short                  pict;
    short                  spin;
    short                  cargoType;
    Boolean                   mining;
    char                   pad25[3];
} BoxObj;

/* the live preferences; PrefsRecord holds the ones the preferences file keeps */
typedef struct Settings {
    Boolean introMusic;
    Boolean voicesOn;
    Boolean clipping;
    Boolean noMovies;
    Boolean unused;
    Boolean noDebris;
    Boolean yieldEvents;
    Boolean parallaxStars;
    Boolean windowed;
    Boolean runInWindow;            /* the game starts in a window, else full screen */
    unsigned char shipAnimations;
    unsigned char engineGlows;
    unsigned char weaponGlows;
    unsigned char runningLights;
    Boolean ambientSounds;
    unsigned char showMapBorders;
    Boolean noHyperGamma;
    short volume;
    short gamma;
    short gameWidth;                /* the resolution the game is drawn at; 0 = the desktop's */
    short gameHeight;
    short gameSize;                 /* the space seen: times the original 1024 x 768 in area, or kNativeGameSize */
    Boolean wheelZoom;              /* the mouse wheel magnifies the space view in flight */
    short scaleFilter;              /* kScaleFilter* */
    Boolean stereoPan;              /* Positional Stereo: distant sounds panned left/right */
    Boolean asteroidScaling;        /* asteroid count follows the view size */
    Boolean mapPrices;              /* the map's Goods Traded show each commodity's price levels */
    Boolean mapDisasters;           /* with mapPrices: a level under an active disaster gets Higher/Lower */
    Boolean mapSpecialGoods;        /* the map lists the special goods; with mapPrices, their levels too */
    Boolean outfitStats;            /* the outfitter's description adds the stats, free space and licence colours */
    Boolean shipyardCompare;        /* the shipyard colours a variant's stats against the plain ship of its name */
    Boolean orBlend;                /* the view's sprites through the original 16-bit blends (GPU renderer) */
    short dialogDelay;              /* ms a mission or story dialog ignores input after it opens, 0 = off */
    double uiScale;                 /* dialogs and status bar, 1.0 = as designed */
} Settings;

#define kMinResolutionHeight    768             /* the fewest lines a resolution may have */
#define kNativeGameSize         0               /* a game pixel a drawn pixel: the view at the drawn size */
#define kMinGameSize            kNativeGameSize
#define kMaxGameSize            25
#define kDefaultGameSize        kNativeGameSize

#define kDialogDelayStep        200
#define kMaxDialogDelay         1000
#define kDefaultDialogDelay     0

#define kScaleFilterNearest     0
#define kScaleFilterLinear      1
#define kScaleFilterPixelArt    2
#define kScaleFilterCount       3

typedef struct PrefsRecord {
    short introMusic;
    short voicesOn;
    short noMovies;
    short noDebris;
    short shipAnimations;
    short engineGlows;
    short weaponGlows;
    short runningLights;
    short parallaxStars;
    short ambientSounds;
    short showMapBorders;
    short noHyperGamma;
    short yieldEvents;
    short volume;
    short gamma;
    short gameWidth;
    short gameHeight;
    short scaleFilter;
    short stereoPan;
    short asteroidScaling;
    short mapPrices;
    short mapDisasters;
    short mapSpecialGoods;
    short outfitStats;
    short shipyardCompare;
    short runInWindow;
    short gameSize;
    short wheelZoom;
    short orBlend;
    short dialogDelay;
    short keys[36];
    double uiScale;
} PrefsRecord;

/* one offerable mission in missionAvailData, stride 0x12c */
typedef struct MissionAvailRec {
    short                  availStel;
    short                  availLoc;
    short                  availRecord;
    short                  availRating;
    short                  availRandom;
    short                  cargoQty;
    short                  cargoType;
    short                  availShipType;
    short                  sourceStellar;
    short                  destStellar;
    short                  timeLimit;
    Boolean                   avail;
    char pad017;
    unsigned short         flags;
    unsigned short         flags2;
    char                   availBits[256];
    uint32_t          requires[2];
    int32_t                   payment;
    short                  dispWeight;
    char pad12A[2];
} MissionAvailRec;

typedef struct BriefMissionRec {
    short                  destStellar;
    short                  destSystem;
    short                  cargoType;
    short                  cargoUnits;
    short                  returnStellar;
    short                  returnSystem;
    int32_t                   payment;
    DateTimeRec            dueDate;
    short                  unk1E;
} BriefMissionRec;

/* one entry of the mission table, stride 0x8e6; the pilot file holds sixteen */
#pragma pack(push, 1)
typedef struct MissionRecord {
    short                  travelStellar;
    short                  unk2;
    short                  returnStellar;
    short                  shipCount;
    short                  shipDude;
    short                  shipGoal;
    short                  shipBehav;
    short                  shipStart;
    short                  shipSyst;
    short                  cargoType;
    short                  cargoQty;
    short                  pickupMode;
    short                  dropoffMode;
    short                  scanMask;
    short                  compGovt;
    short                  compReward;
    short                  datePostIncrement;
    int32_t                   payment;
    short                  specialShipsKilled;
    short                  specialShipsBoarded;
    short                  specialShipsDisabled;
    short                  specialShipsJumpedIn;
    short                  specialShipsJumpedOut;
    short                  initialShipCount;
    Boolean                   canAbort;
    Boolean                   hasCargo;
    Boolean                   unk34;
    short                  briefDesc;
    short                  quickBriefDesc;
    short                  loadCargoDesc;
    short                  dropCargoDesc;
    short                  compDesc;
    short                  failDesc;
    short                  refuseDesc;
    short                  shipDoneDesc;
    short                  timeLimit;
    short                  destStrList;
    short                  destStrIndex;
    short                  shipDelay;
    short                  misnIndex;
    short                  shipStrList;
    short                  shipStrIndex;
    short                  shipTypeIndex;
    unsigned short         flags;
    unsigned short         flags2;
    int32_t                   unk59[2];
    short                  auxShipCount;
    short                  auxShipDude;
    short                  auxShipSyst;
    short                  auxShipsSpawned;
    short                  auxShipDelay;
    short                  auxShipsLeft;
    char                   shipName[0x40];
    char                   shipSubtitle[0x40];
    char                   unkED[0xff];
    char                   beginSetString[0xff];
    char                   setString2[0xff];
    char                   succSetString[0xff];
    char                   failSetString[0xff];
    char                   abortSetString[0xff];
    char                   shipDoneSetString[0xff];
    char                   name[0x100];
} MissionRecord;
#pragma pack(pop)

typedef struct MissionState {
    Boolean                active;
    Boolean                   returnDone;
    Boolean                objectivesDone;
    Boolean                failed;
    unsigned short         flags;
    DateTimeRec            dueDate;
} MissionState;
extern MissionState *currentMissionObjectives;

/* a weaponStats[] entry */
typedef struct WeapRecord {
    short                  lifetime;
    short                  damage[2];      /* mass, energy */
    short                  guidance;
    short                  ammoType;
    short                  graphic;
    short                  inaccuracy;
    short                  sound;
    short                  impact;
    short                  recoil;
    short                  explodType;
    short                  proxRadius;
    short                  blastRadius;
    short                  decay;
    short                  proxSafety;
    short                  maxAmmo;
    unsigned short         flags;
    unsigned short         flags2;
    unsigned short         flags3;
    unsigned short         seeker;
    unsigned short         smokeSet;
    char pad2A[0x2];
    float                  speed100;
    float                  reload;
    float                  partVel[8];
    float                  hitPartVel;
    float                  guidedTurn;
    float                  totalRange;
    short                  particles;
    short                  partLifeMin;
    short                  partLifeMax;
    short                  hitParticles;
    short                  hitPartLife;
    short                  ionization;
    short                  exitType;
    short                  durability;
    short                  beamLength;
    short                  beamWidth;
    short                  coronaFalloff;
    short                  lightningDensity;
    short                  lightningAmplitude;
    short                  subCount;
    short                  subType;
    short                  subTheta;
    short                  subLimit;
    char pad82[0x2];
    uint32_t          beamColor;
    uint32_t          coronaColor;
    uint32_t          partColor[8];
    uint32_t          hitPartColor;
    uint32_t          ionizeColor;
    short                  burstCount;
    short                  burstReload;
    short                  decayShots;
    short                  jamVuln[4];
} WeapRecord;

typedef struct RoidRecord {
    short                  strength;
    short                  yieldQty;
    short                  yieldType;
    short                  fragType[2];
    short                  fragCount;
    short                  partCount;
    short                  mass;
    short                  explodType;
    char pad12[0x2];
    float                  frameRate;
    uint32_t          color;
} RoidRecord;

/* the four shot sprite layers, in address order */
extern struct SpriteLayerRec *shotLayer;
extern struct SpriteLayerRec *guidedShotLayer;
extern struct SpriteLayerRec *pointDefenseLayer;
extern struct SpriteLayerRec *turretedShotLayer;

extern BoomSlot *explodData;
extern BriefMissionRec briefMissionInfo[];
extern unsigned char hypergateMapMode;
extern Boolean *missionBit;
extern char parseBuffer[kLongTextSize];
extern char briefingTextPtr[kLongTextSize];
extern unsigned char playerName[256];
extern char creditsCString[0x20];
extern short playerEscortOrders[4];
extern short hyperRoute[32];
extern std::string tonString;
extern std::string tonsString;
extern std::string lcCargoName[256];
extern std::string cargoName[256];
extern std::string cargoAbbrev[256];
extern std::string creditString;
extern std::string creditsString;
extern std::string legalStatusStrings[18];
extern std::string govtTargStrings[256];
#define kButtonLabelCount 61
/* buttonLabel[] indices: STR# 150 (kButtonStrList) entry - 1 */
#define kLeaveButtonLabel           0
#define kBuyButtonLabel             1
#define kSellButtonLabel            2
#define kBuyShipButtonLabel         3
#define kDoneButtonLabel            4
#define kRechargeButtonLabel        5
#define kTradeCenterButtonLabel     6
#define kOutfitterButtonLabel       7
#define kShipyardButtonLabel        8
#define kBarButtonLabel             9
#define kGambleButtonLabel          10
#define kHolovidButtonLabel         11
#define kHireEscortButtonLabel      12
#define kMissionBBSButtonLabel      15
#define kMinusButtonLabel           16      /* "-" */
#define kPlusButtonLabel            17      /* "+" */
#define kScrollUpButtonLabel        18      /* "^" */
#define kScrollDownButtonLabel      19      /* "&" */
#define kCloseChannelButtonLabel    20
#define kGreetingsButtonLabel       21
#define kRequestAssistButtonLabel   22
#define kOfferBribeButtonLabel      23
#define kBegMercyButtonLabel        24
#define kAcceptButtonLabel          25
#define kOkButtonLabel              26
#define kAcceptPaymentButtonLabel   27
#define kDemandMoreButtonLabel      28
#define kAcceptPriceButtonLabel     29
#define kLowerPriceButtonLabel      30
#define kReleaseButtonLabel         31
#define kCancelButtonLabel          33
#define kAbortButtonLabel           34
#define kGeneralButtonLabel         35
#define kCargoButtonLabel           36
#define kExtrasButtonLabel          37
#define kHonorsButtonLabel          38
#define kPlunderCargoButtonLabel    39      /* "Cargo", the plunder dialog's */
#define kCreditsButtonLabel         40
#define kAmmoButtonLabel            41
#define kEnergyButtonLabel          42
#define kCaptureShipButtonLabel     43
#define kDemandTributeButtonLabel   44
#define kUseAsEscortButtonLabel     45
#define kUseAsMyShipButtonLabel     46
#define kInfoButtonLabel            47
#define kClearRouteButtonLabel      48
#define kYesButtonLabel             49
#define kNoButtonLabel              50
#define kUpgradeEscortButtonLabel   51
#define kCancelUpgradeButtonLabel   52
#define kSellEscortButtonLabel      53
#define kCancelSaleButtonLabel      54
#define kShowBordersButtonLabel     55
#define kHideBordersButtonLabel     56
#define kHelpButtonLabel            57
#define kBetButtonLabel             58
#define kFindButtonLabel            59
#define kJettisonButtonLabel        60
/* DrawButton states */
#define kButtonDim                  (-1)
#define kButtonDisabled             -2
#define kButtonPicture              (-3)
extern unsigned char buttonLabel[kButtonLabelCount][256];
extern char datePrefix[0x10];
extern char dateSuffix[0x10];
extern RoidRecord asteroidType[16];
extern short dockedPortMissions[2][1000];
extern std::string fuelString[8];
extern std::string ratingStrings[11];
extern std::string shipHelpRequests[20];
extern std::string statusCargoName[6];
extern unsigned char playerNickname[256];
extern short missionRandom[1000];
extern short prevParent[64];
typedef struct Image_t *PicHandle;
extern PicHandle missionBackgroundPic[3];
extern DialogPtr alertDialog;

typedef struct KeyPrefs {
    ScanCode               selectSecondary;
    ScanCode               deselectSecondary;
    ScanCode               firePrimary;
    ScanCode               fireSecondary;
    ScanCode               hail;
    ScanCode               land;
    ScanCode               dismiss;
    ScanCode               faceTarget;
    ScanCode               clearTarget;
    ScanCode               map;
    ScanCode               targetNext;
    ScanCode               targetNearest;
    ScanCode               hyperspace;
    ScanCode               nextSystem;
    ScanCode               jump;
    ScanCode               jettison;
    ScanCode               board;
    ScanCode               eject;
    ScanCode               selfDestruct;
    ScanCode               turnLeft;
    ScanCode               turnRight;
    ScanCode               accelerate;
    ScanCode               reverse;
    ScanCode               pause;
    ScanCode               afterburner;
    ScanCode               playerInfo;
    ScanCode               navPreset[4];
    ScanCode               cheatSpawn;
    ScanCode               cheatKill;
    ScanCode               cheatRevive;
    ScanCode               cheatArmor;
    ScanCode               cheatDamage;
    ScanCode               cheatAmmo;
    ScanCode               cheatCredits;
    ScanCode               cheatSpare;
    ScanCode               cheatShipNext;
    ScanCode               cheatShipPrev;
    ScanCode               missions;
    ScanCode               cloak;
    ScanCode               escortMenu;
    ScanCode               quickKey[5];
    ScanCode               escortOrder[4];
    ScanCode               toggleFPS;
    ScanCode               speedUp;
} KeyPrefs;

#endif
