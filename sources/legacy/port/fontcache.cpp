/* fontcache.cpp -- the port's font families: a Mac font name to the font file its text is drawn with. The exe
   kept a list of GDI fonts per family and size (CreateFontA; win 0x004bc3e0-0x004bc75d); the files are
   opened here and drawn by engine/text/fontraster.cpp. Notes: Research/notes/fontcache.md */

#include <climits>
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
#include "engine/core/asciicase.hpp"
#include "engine/text/fontraster.hpp"
#include "text.h"
#include "crashlog.h"

#define kStyleCount     2               /* plain, bold: kFontBold */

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
static GameFont *gGameFonts;                /* in file name order: the first wins ties */
static GameFont **gGameFontsEnd = &gGameFonts;  /* where the next file is linked */
static std::vector<std::string> gUnopened;  /* debug log lines of fonts that did not open, until they are written */

#define kAntiAliasedMinSize     13      /* smaller fonts are not smoothed */

#define kDefaultFontSize        12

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
    *gGameFontsEnd = entry;
    gGameFontsEnd = &entry->next;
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
    GetFNum(PascalLiteral("NewYork").text, &scratch);     /* unused: keeps Geneva at id 3, menuFontID's default */
    GetFNum(PascalLiteral("Geneva").text, &scratch);
}

/* faces for a Mac font with no file beside the exe or installed: the first that exists.
   heavy: the face already has bold's weight, so bold is not added (dialogs ask for bold Chicago) */
#define kMaxSubstitutes     2

typedef struct FontSubstitute {
    const char *macName;
    const char *faces[kMaxSubstitutes];
    char heavy[kMaxSubstitutes];
} FontSubstitute;

static const FontSubstitute kSubstitutes[] = {
    { "Chicago",   { "Charcoal", "Arial" }, { 1, 0 } },
    { "Times",     { "Times New Roman", NULL } },
    { "Geneva",    { "Arial", NULL } },
    { "Charcoal",  { "Arial", NULL } },
    { "Helvetica", { "Arial", NULL } },
    { "Courier",   { "Courier New", NULL } },
    { "New York",  { "Georgia", NULL } }
};

/* with none of them there: the font nearly all of the game's text is in */
#define kLastResort         "Geneva"

/* the closest style beside the exe, the first on a tie; NULL name = any family */
static RasterFont *ClosestGameFont(const char *name, int style)
{
    GameFont *entry;
    RasterFont *best;
    int miss;
    int bestMiss;

    best = NULL;
    bestMiss = 0;
    for (entry = gGameFonts; entry != NULL; entry = entry->next) {
        if (name != NULL && !AsciiCase::Same(entry->font->Family(), name))
            continue;
        miss = (entry->font->IsBold() != ((style & kFontBold) != 0))
               + 2 * entry->font->IsItalic();   /* an italic costs more than a wrong weight */
        if (best == NULL || miss < bestMiss) {
            best = entry->font;
            bestMiss = miss;
        }
    }
    return best;
}

/* the font file of that family name: from beside the exe, else installed */
static RasterFont *FindFace(const char *name, int style, const char **source)
{
    RasterFont *best;

    if (name[0] == '\0')                        /* no name: nothing to look up */
        return NULL;
    best = ClosestGameFont(name, style);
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

/* the font of that name, else of its substitute rows; a row match sets heavy */
static RasterFont *NamedFace(FontFamily *family, const char *name, int style, const char **source)
{
    RasterFont *font;
    unsigned i;
    int j;

    font = FindFace(name, style, source);
    for (i = 0; i < sizeof(kSubstitutes) / sizeof(kSubstitutes[0]) && font == NULL; i++) {
        if (!AsciiCase::Same(name, kSubstitutes[i].macName))
            continue;
        for (j = 0; j < kMaxSubstitutes && kSubstitutes[i].faces[j] != NULL && font == NULL; j++) {
            font = FindFace(kSubstitutes[i].faces[j], style, source);
            if (font != NULL)
                family->heavy = kSubstitutes[i].heavy[j];
        }
    }
    return font;
}

/* the family's font file for a style, looked up once */
static RasterFont *FamilyFace(FontFamily *family, int style)
{
    const char *source;
    RasterFont *font;

    style &= kFontBold;
    if (family->looked[style])
        return family->faces[style];
    family->looked[style] = 1;
    source = "";
    font = NamedFace(family, family->name, style, &source);
    if (font == NULL && !AsciiCase::Same(family->name, kLastResort))   /* Geneva itself: already tried */
        font = NamedFace(family, kLastResort, style, &source);
    if (font == NULL) {
        font = ClosestGameFont(NULL, style);
        if (font != NULL)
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
    spec->pixelSize = size;
    spec->flags = spec->pixelSize >= kAntiAliasedMinSize ? RasterFlag::Smooth : 0;
    if ((style & kFontBold) != 0 && family->heavy == 0 && !spec->font->IsBold())
        spec->flags |= RasterFlag::Bold;
    return 1;
}

short FontSizeFromData(short size)
{
    if (size == 0)
        return kDefaultFontSize;
    if (size < 0)
        return size == SHRT_MIN ? SHRT_MAX : (short)-size;
    return size;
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
        if (AsciiCase::Same((char *)node->data, cname)) {  /* a case twin reuses the first spelling */
            *familyID = index;
            return;
        }
        node = node->next;
        index = index + 1;
    }
    if (AddFontFamily(cname) != NULL)
        *familyID = (gFontFamilies.count - 1);
}
