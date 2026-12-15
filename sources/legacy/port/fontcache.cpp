/* fontcache.cpp -- the port's font families: a Mac font name to the font file its text is drawn with. The exe
   kept a list of GDI fonts per family and size (CreateFontA; win 0x004bc3e0-0x004bc75d); the files are
   opened here and drawn by engine/text/fontraster.cpp. Notes: Research/notes/fontcache.md */

#include <string.h>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include "dialogs.h"

#include "burgerplat.h"
#include "burger.h"
#include "platform.h"
#include "bridge/fontbridge.hpp"
#include "engine/text/fontraster.hpp"
#include "text.h"
#include "crashlog.h"

#define kStyleCount     2               /* plain, bold: kFontBold */
#define kWorstMiss      3               /* above any file's miss (at most 2) */

typedef struct FontFamily {
    char name[0x100];           /* +0x000 the Mac name the game asked for; GetFNum compares it */
    RasterFont *faces[kStyleCount];     /* the font file each style is drawn with */
    char looked[kStyleCount];           /* that style has been looked up (it may have found nothing) */
    char heavy;                 /* the font already has a bold's weight: bold is not added to it */
} FontFamily;

/* a font file from beside the exe */
typedef struct GameFont {
    struct GameFont *next;
    RasterFont *font;
} GameFont;

short gTimesFont;
ListRec gFontFamilies;
static GameFont *gGameFonts;
static std::vector<std::string> gUnopened;  /* debug log lines of fonts that did not open, until they are written */

/* CE drew its text through cnc-ddraw, which changes every font the game creates by two ddraw.ini settings;
   these are the values CE ships (min_font_size is kMinFontSize, macport.h): */
#define kAntiAliasedMinSize     13      /* anti_aliased_fonts_min_size: a smaller font is not smoothed */

#define kFontPattern    "*.ttf"

static FontFamily *AddFontFamily(const char *name);

/* the bytes opened as a font; one that does not open gets a debug log line under `name' */
static RasterFont *OpenNamed(std::vector<uint8_t> bytes, const char *family, const char *name)
{
    std::string why;
    RasterFont *font = OpenFont(std::move(bytes), family, why);

    if (font == NULL)
        gUnopened.push_back(std::string("font: \"") + name + "\" not opened: " + why);
    return font;
}

/* the waiting lines into the debug log, once it is open */
static void LogUnopened(void)
{
    if (!crashlog_isactive())
        return;
    for (std::string &line : gUnopened)
        crashlog(line.data());
    gUnopened.clear();
}

static void AddGameFont(const char *path, void *ctx)
{
    GameFont *entry;
    RasterFont *font;
    std::vector<uint8_t> bytes;
    std::string_view name(path);

    (void)ctx;
    PlatLoadFile(path, bytes);                  /* a file that is not read leaves no bytes */
    name.remove_prefix(name.find_last_of("/\\") + 1);   /* the file name only */
    font = OpenNamed(std::move(bytes), NULL, name.data());
    if (font == NULL)
        return;
    entry = (GameFont *)PlatCallocOrDie(1, sizeof(GameFont));
    entry->font = font;
    entry->next = gGameFonts;
    gGameFonts = entry;
}

/* The fonts beside the exe are the game's own: CE ships Geneva.ttf and Charcoal.ttf there and leaves them
   to be installed by hand; not installed, every Mac font name got Windows' default font. */
// FUNCTION: EVNOVA 0x004bc3e0
void InitFonts(void)
{
    short scratch;

    PlatListFiles(PlatExeFolder(), kFontPattern, AddGameFont, NULL);
    LinkedListInit(&gFontFamilies);
    GetFNum(PascalLiteral("Chicago").text, &scratch);
    GetFNum(PascalLiteral("Times").text, &gTimesFont);
    GetFNum(PascalLiteral("Geneva").text, &scratch);
}

/* A Mac font that is always drawn with a Windows font: the one entry CE kept of the exe's table
   (0x00575d80), which also had Helvetica, Geneva, Chicago and Charcoal as Arial, Courier as Courier New
   and New York as Georgia. */
typedef struct FontMap {
    const char *macName;
    const char *faceName;
} FontMap;

static const FontMap gFontMap[] = {
    { "Times",     "Times New Roman" }
};

/* What a Mac font is drawn with when there is no font of that name, neither beside the exe nor installed:
   the first of these that exists.
   - Chicago is the Mac's system font, font number 0; from Mac OS 8 on that was Charcoal.
     The port draws its dialogs in bold Chicago (dialogmgr.cpp) because the original game had Arial stand in
     for it and Arial needs the bold to have Chicago's weight; Charcoal has that weight as it is, so drawn
     with Charcoal a bold Chicago stays plain (`heavy'), as the Mac draws its dialogs.
   - The rest is the table of the original Windows game, which used it always; CE dropped it (all but
     Times, above) so that the Mac fonts show where they are installed. */
#define kMaxSubstitutes     2

typedef struct FontSubstitute {
    const char *macName;
    const char *faces[kMaxSubstitutes];
    char heavy[kMaxSubstitutes];
} FontSubstitute;

static const FontSubstitute kSubstitutes[] = {
    { "Chicago",   { "Charcoal", "Arial" }, { 1, 0 } },
    { "Geneva",    { "Arial", NULL } },
    { "Charcoal",  { "Arial", NULL } },
    { "Helvetica", { "Arial", NULL } },
    { "Courier",   { "Courier New", NULL } },
    { "New York",  { "Georgia", NULL } }
};

/* with none of them there: the font nearly all of the game's text is in */
#define kLastResort         "Geneva"

/* the font file of that family name: from beside the exe, the member closest to the style, else installed */
static RasterFont *FindFace(const char *name, int style, const char **source)
{
    GameFont *entry;
    RasterFont *best;
    int miss;
    int bestMiss;

    best = NULL;
    bestMiss = kWorstMiss;
    for (entry = gGameFonts; entry != NULL; entry = entry->next) {
        if (stricmp(entry->font->Family(), name) != 0)
            continue;
        miss = (entry->font->IsBold() != ((style & kFontBold) != 0))
               + entry->font->IsItalic();   /* upright files first; a wrong weight costs as much as an italic */
        if (miss < bestMiss) {
            best = entry->font;
            bestMiss = miss;
        }
    }
    if (best != NULL) {
        *source = "beside the game";
        return best;
    }
    *source = "installed";
    std::vector<uint8_t> bytes;
    if (!PlatSystemFont(name, (style & kFontBold) != 0, 0, bytes))
        return NULL;
    return OpenNamed(std::move(bytes), name, name);
}

/* the family's font file for a style, looked up once */
static RasterFont *FamilyFace(FontFamily *family, int style)
{
    const char *source;
    RasterFont *font;
    unsigned i;
    int j;

    style &= kFontBold;
    if (family->looked[style])
        return family->faces[style];
    family->looked[style] = 1;
    source = "";
    font = NULL;
    for (i = 0; i < sizeof(gFontMap) / sizeof(gFontMap[0]) && font == NULL; i++) {
        if (stricmp(family->name, gFontMap[i].macName) == 0)
            font = FindFace(gFontMap[i].faceName, style, &source);
    }
    if (font == NULL)
        font = FindFace(family->name, style, &source);
    for (i = 0; i < sizeof(kSubstitutes) / sizeof(kSubstitutes[0]) && font == NULL; i++) {
        if (stricmp(family->name, kSubstitutes[i].macName) != 0)
            continue;
        for (j = 0; j < kMaxSubstitutes && kSubstitutes[i].faces[j] != NULL && font == NULL; j++) {
            font = FindFace(kSubstitutes[i].faces[j], style, &source);
            if (font != NULL)
                family->heavy = kSubstitutes[i].heavy[j];
        }
    }
    if (font == NULL)
        font = FindFace(kLastResort, style, &source);
    if (font == NULL && gGameFonts != NULL) {
        font = gGameFonts->font;
        source = "beside the game";
    }
    if (font == NULL) {
        /* no font file of any of these names: what the system draws the family with */
        std::vector<uint8_t> bytes;

        if (PlatSystemFont(family->name, (style & kFontBold) != 0, 1, bytes))
            font = OpenNamed(std::move(bytes), NULL, family->name);
        source = "installed look-alike";
    }
    family->faces[style] = font;
    LogUnopened();
    if (style == 0 && crashlog_isactive()) {
        /* the debug log: what each family is drawn with */
        char text[0x180];

        if (font != NULL)
            snprintf(text, sizeof text, "font: asked for \"%s\", drawn with \"%s\" (%s)", family->name,
                     font->Family(), source);
        else
            snprintf(text, sizeof text, "font: asked for \"%s\", no font", family->name);
        crashlog(text);
    }
    return font;
}

// FUNCTION: EVNOVA 0x004bc5c0
static FontFamily *AddFontFamily(const char *name)
{
    FontFamily *family;

    family = (FontFamily *)AllocAPointer(sizeof(FontFamily));
    strcpy(family->name, name);
    LinkedListAddNewEntryEnd(&gFontFamilies, family);
    return family;
}

// FUNCTION: EVNOVA 0x004bc640
FontFamily *GetFontFamily(short familyID)
{
    ListNode *node;
    FontFamily *family;

    node = (ListNode *)LinkedListGetEntryData(&gFontFamilies, familyID);
    if (node == NULL)
        family = NULL;
    else
        family = (FontFamily *)node->data;
    return family;
}

/* What text of this family, size and style is drawn with. 0 = no such font number, or no font file at
   all, where the exe's GetFont (0x004bc670) answers NULL. */
int GetFont(short familyID, short size, short style, FontSpec *spec)
{
    FontFamily *family;

    family = GetFontFamily(familyID);
    if (family == NULL)
        return 0;
    FamilyFace(family, 0);                      /* the plain face says whether the family is heavy */
    spec->font = FamilyFace(family, style);
    if (spec->font == NULL)
        return 0;
    spec->pixelSize = size < kMinFontSize ? kMinFontSize : size;
    spec->flags = spec->pixelSize >= kAntiAliasedMinSize ? RasterFlag::Smooth : 0;
    if ((style & kFontBold) != 0 && family->heavy == 0 && !spec->font->IsBold())
        spec->flags |= RasterFlag::Bold;
    return 1;
}

// FUNCTION: EVNOVA 0x004bc6e0
void GetFNum(const unsigned char *name, short *familyID)
{
    ListNode *node;
    int index;
    char cname[256];

    index = 0;
    PStr2CStr(cname, name);
    node = gFontFamilies.head;
    while (node != NULL) {
        if (strcmp((char *)node->data, cname) == 0) {
            *familyID = index;
            return;
        }
        node = node->next;
        index = index + 1;
    }
    if (AddFontFamily(cname) != NULL)
        *familyID = (gFontFamilies.count - 1);
}
