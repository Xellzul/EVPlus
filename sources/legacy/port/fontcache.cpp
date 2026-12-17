/* fontcache.cpp -- the port's font families: a Mac font name to the font its text is drawn with
   (win 0x004bc3e0-0x004bc75d); looked up by engine/text/fontlibrary.cpp, drawn by engine/text/fontraster.cpp.
   Notes: Research/notes/fontcache.md */

#include <climits>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include "dialogs.h"

#include "burgerplat.h"
#include "burger.h"
#include "platform.h"
#include "bridge/fontbridge.hpp"
#include "engine/text/fontlibrary.hpp"
#include "engine/text/fontraster.hpp"
#include "text.h"
#include "crashlog.h"

static FontLibrary *gFonts;                 /* made by InitFonts */
/* log lines queued by the library; LogLines writes them once the debug log is open */
static std::vector<std::string> gLogLines;

#define kAntiAliasedMinSize     13      /* smaller fonts are not smoothed */

#define kDefaultFontSize        12

#define kFontPattern    "*.ttf"

/* the family that draws a name without a font of its own */
#define kLastResort     "Geneva"

static void QueueLine(const std::string &line)
{
    gLogLines.push_back(line);
}

static void LogLines(void)
{
    if (!crashlog_isactive())
        return;
    for (std::string &line : gLogLines)
        crashlog(line.data());
    gLogLines.clear();
}

static std::vector<uint8_t> SystemFont(const std::string &family, bool bold, bool lookAlike)
{
    std::vector<uint8_t> bytes;

    PlatSystemFont(family.c_str(), bold, lookAlike, bytes);
    return bytes;
}

/* ctx: the std::vector<FontFile> the file is added to, under its file name */
static void AddFontFile(const char *path, void *ctx)
{
    FontFile file;
    std::string_view name(path);

    PlatLoadFile(path, file.bytes);             /* a file that is not read leaves no bytes */
    name.remove_prefix(name.find_last_of("/\\") + 1);
    file.label = name;
    ((std::vector<FontFile> *)ctx)->push_back(std::move(file));
}

/* opens the font files beside the exe; no font for kLastResort: an alert with the queued lines, then quits.
   the GetFNum call order fixes the ids: Charcoal 0, Geneva 1 */
void InitFonts(void)
{
    std::vector<FontFile> files;
    std::string why;
    short scratch;

    PlatListFiles(PlatExeFolder(), kFontPattern, AddFontFile, &files);
    gFonts = MakeFontLibrary(std::move(files), kLastResort, SystemFont, QueueLine, why);
    if (gFonts == NULL) {
        std::string message = "The default font " kLastResort " was not found: put " kLastResort ".ttf beside the "
                              "game.\n\n" + why;

        for (const std::string &line : gLogLines)
            message += "\n" + line;
        PlatAlert("EV Nova", message.c_str());
        ExitToShell();
    }
    GetFNum(PascalLiteral("Charcoal").text, &scratch);
    GetFNum(PascalLiteral("Geneva").text, &scratch);
}

/* what text of this family, size and style is drawn with; 0 = no such font number */
int GetFont(short familyID, short size, short style, FontSpec *spec)
{
    if (familyID < 0 || familyID >= gFonts->FamilyCount())
        return 0;
    spec->font = &gFonts->Font(familyID, (style & kFontBold) != 0);
    LogLines();
    spec->pixelSize = size;
    spec->flags = spec->pixelSize >= kAntiAliasedMinSize ? RasterFlag::Smooth : 0;
    if ((style & kFontBold) != 0 && !spec->font->IsBold())
        spec->flags |= RasterFlag::Bold;
    return 1;
}

/* 0 = the default size; negative = its magnitude */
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
    char cname[256];

    PStr2CStr(cname, name);
    *familyID = (short)gFonts->FamilyId(cname);     /* same name in other case: the first one's id */
}
