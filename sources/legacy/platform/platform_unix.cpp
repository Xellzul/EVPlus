/* platform_unix.cpp -- what of platform.h differs on macOS, Linux and other Unix systems: opening a file and
   changing the current folder (names in any case), the program's file type, and the installed fonts (Core Text
   on macOS, fontconfig elsewhere). Everything else is platform_sdl.cpp. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/resource.h>
#include <unistd.h>
#include <string>
#include <SDL3/SDL_process.h>
#ifdef __APPLE__
#include <CoreText/CoreText.h>
#else
#include <fontconfig/fontconfig.h>
#endif
#include "platform.h"

FILE *PlatFileOpen(const char *name, const char *mode)
{
    char path[kPlatPathMax];

    if (!PlatFindPath(name, path, sizeof path))
        return NULL;
    return fopen(path, mode);
}

int PlatSetCurrentFolder(const char *name)
{
    char path[kPlatPathMax];

    if (!PlatFindPath(name, path, sizeof path))
        return 0;
    return chdir(path) == 0;
}

#ifdef __APPLE__
/* the app's Info.plist declares the file type (cmake/make-macos-app.sh); Finder reads it */
void PlatRegisterFileType(const char *programName, const char *extension, const char *typeId,
                          const char *mimeType, const char *description)
{
    (void)programName;
    (void)extension;
    (void)typeId;
    (void)mimeType;
    (void)description;
}
#else
#define kDesktopName    "evnova-plus"       /* the .desktop and MIME package files' name */
#define kDesktopTitle   "EV Nova Plus"
#define kGlobWeight     "60"                /* above the default 50: Wine's own type for *.nplay loses */

/* `path' holds exactly `text' after; 1 when it was written */
static int WriteIfDifferent(const std::string &path, const std::string &text)
{
    FILE *f;
    std::string old;
    char buffer[1024];
    size_t got;

    f = fopen(path.c_str(), "rb");
    if (f != NULL) {
        while ((got = fread(buffer, 1, sizeof buffer, f)) > 0)
            old.append(buffer, got);
        fclose(f);
        if (old == text)
            return 0;
    }
    f = fopen(path.c_str(), "wb");
    if (f == NULL)
        return 0;
    got = fwrite(text.data(), 1, text.size(), f);
    return fclose(f) == 0 && got == text.size();
}

/* runs a tool of the desktop and waits for it; nothing when it is not installed */
static void RunTool(const char *tool, const std::string &folder)
{
    const char *args[3] = {tool, folder.c_str(), NULL};
    SDL_Process *process = SDL_CreateProcess(args, false);

    if (process == NULL)
        return;
    SDL_WaitProcess(process, true, NULL);
    SDL_DestroyProcess(process);
}

/* a .desktop Exec argument: quoted, with " ` $ \ escaped and then every \ doubled (desktop-entry spec) */
static std::string ExecArgument(const char *path)
{
    std::string quoted = "\"";

    for (; *path != 0; path++) {
        if (*path == '\\')
            quoted += "\\\\\\";
        else if (*path == '"' || *path == '`' || *path == '$')
            quoted += "\\\\";
        else if (*path == '%')
            quoted += '%';
        quoted += *path;
    }
    return quoted + "\"";
}

/* $XDG_DATA_HOME/mime/packages and $XDG_DATA_HOME/applications (~/.local/share when unset), refreshed only
   when they changed, as the program may lie elsewhere since the last start */
void PlatRegisterFileType(const char *programName, const char *extension, const char *typeId,
                          const char *mimeType, const char *description)
{
    char exe[kPlatPathMax];
    char base[kPlatPathMax];
    std::string data;
    std::string mime;
    std::string apps;
    std::string text;
    ssize_t length;

    (void)programName;
    (void)typeId;
    length = readlink("/proc/self/exe", exe, sizeof exe - 1);
    if (length <= 0)
        return;
    exe[length] = 0;
    for (ssize_t i = 0; i < length; i++) {
        if ((unsigned char)exe[i] < 0x20)        /* a .desktop value cannot hold control characters */
            return;
    }
    if (PlatEnv("XDG_DATA_HOME", base, sizeof base) && base[0] == '/')
        data = base;
    else if (PlatEnv("HOME", base, sizeof base))
        data = std::string(base) + "/.local/share";
    else
        return;
    mime = data + "/mime";
    apps = data + "/applications";
    if (!PlatMakeFolder((mime + "/packages").c_str()) || !PlatMakeFolder(apps.c_str()))
        return;

    text = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
           "<mime-info xmlns=\"http://www.freedesktop.org/standards/shared-mime-info\">\n"
           "  <mime-type type=\"" + std::string(mimeType) + "\">\n"
           "    <comment>" + description + "</comment>\n"
           "    <glob pattern=\"*" + extension + "\" weight=\"" kGlobWeight "\"/>\n"
           "  </mime-type>\n"
           "</mime-info>\n";
    if (WriteIfDifferent(mime + "/packages/" kDesktopName ".xml", text))
        RunTool("update-mime-database", mime);

    text = "[Desktop Entry]\n"
           "Type=Application\n"
           "Name=" kDesktopTitle "\n"
           "Comment=" + std::string(description) + "\n"
           "Exec=" + ExecArgument(exe) + " %f\n"
           "MimeType=" + mimeType + ";\n"
           "Categories=Game;\n"
           "NoDisplay=true\n";
    if (WriteIfDifferent(apps + "/" kDesktopName ".desktop", text))
        RunTool("update-desktop-database", apps);
}
#endif

/* -- installed fonts ------------------------------------------------------------------------------- */

#ifdef __APPLE__
#define kTraitCount 1
#define kFallbackFamily "Helvetica"         /* what a look-alike is when Core Text knows no such name */

/* The installed font of that family with these traits (0 = any), as Core Text matches it */
static CTFontDescriptorRef MatchFont(CFStringRef name, uint32_t bits)
{
    CFMutableDictionaryRef wanted;
    CFMutableDictionaryRef traits;
    CFNumberRef traitBits;
    CTFontDescriptorRef asked;
    CTFontDescriptorRef found;

    wanted = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    if (wanted == NULL)
        return NULL;
    CFDictionarySetValue(wanted, kCTFontFamilyNameAttribute, name);
    if (bits != 0) {
        traits = CFDictionaryCreateMutable(NULL, kTraitCount, &kCFTypeDictionaryKeyCallBacks,
                                           &kCFTypeDictionaryValueCallBacks);
        traitBits = CFNumberCreate(NULL, kCFNumberSInt32Type, &bits);
        if (traits != NULL && traitBits != NULL) {
            CFDictionarySetValue(traits, kCTFontSymbolicTrait, traitBits);
            CFDictionarySetValue(wanted, kCTFontTraitsAttribute, traits);
        }
        if (traitBits != NULL)
            CFRelease(traitBits);
        if (traits != NULL)
            CFRelease(traits);
    }
    asked = CTFontDescriptorCreateWithAttributes(wanted);
    found = asked != NULL ? CTFontDescriptorCreateMatchingFontDescriptor(asked, NULL) : NULL;
    if (asked != NULL)
        CFRelease(asked);
    CFRelease(wanted);
    return found;
}

/* Core Text answers any name with some font: only one of the family asked for counts, unless any will do. A
   family without the bold or italic member answers with its plain one. */
void *PlatSystemFont(const char *family, int bold, int italic, int lookAlike, int *size)
{
    CFStringRef name;
    CTFontDescriptorRef found;
    CFStringRef foundFamily;
    CFURLRef url;
    char path[kPlatPathMax];
    uint32_t bits;
    void *data;

    *size = 0;
    data = NULL;
    name = CFStringCreateWithCString(NULL, family, kCFStringEncodingUTF8);
    if (name == NULL)
        return NULL;
    bits = (bold ? kCTFontBoldTrait : 0) | (italic ? kCTFontItalicTrait : 0);
    found = MatchFont(name, bits);
    if (found == NULL && bits != 0)
        found = MatchFont(name, 0);
    if (found == NULL && lookAlike)
        found = MatchFont(CFSTR(kFallbackFamily), bits);
    if (found != NULL) {
        foundFamily = (CFStringRef)CTFontDescriptorCopyAttribute(found, kCTFontFamilyNameAttribute);
        url = (CFURLRef)CTFontDescriptorCopyAttribute(found, kCTFontURLAttribute);
        if (url != NULL
                && (lookAlike || (foundFamily != NULL
                                  && CFStringCompare(foundFamily, name, kCFCompareCaseInsensitive)
                                     == kCFCompareEqualTo))
                && CFURLGetFileSystemRepresentation(url, true, (UInt8 *)path, sizeof path))
            data = PlatLoadFile(path, size);
        if (foundFamily != NULL)
            CFRelease(foundFamily);
        if (url != NULL)
            CFRelease(url);
        CFRelease(found);
    }
    CFRelease(name);
    return data;
}
#else
/* one of the font's family names is `family' */
static int IsFamily(FcPattern *font, const char *family)
{
    FcChar8 *name;
    int i;

    for (i = 0; FcPatternGetString(font, FC_FAMILY, i, &name) == FcResultMatch; i++) {
        if (strcasecmp((const char *)name, family) == 0)
            return 1;
    }
    return 0;
}

/* fontconfig answers any name with some font: only one of the family asked for counts, unless any will do */
void *PlatSystemFont(const char *family, int bold, int italic, int lookAlike, int *size)
{
    FcPattern *wanted;
    FcPattern *font;
    FcResult result;
    FcChar8 *file;
    void *data;

    *size = 0;
    data = NULL;
    wanted = FcPatternCreate();
    if (wanted == NULL)
        return NULL;
    FcPatternAddString(wanted, FC_FAMILY, (const FcChar8 *)family);
    FcPatternAddInteger(wanted, FC_WEIGHT, bold ? FC_WEIGHT_BOLD : FC_WEIGHT_REGULAR);
    FcPatternAddInteger(wanted, FC_SLANT, italic ? FC_SLANT_ITALIC : FC_SLANT_ROMAN);
    FcPatternAddBool(wanted, FC_SCALABLE, FcTrue);          /* a bitmap-only font cannot be sized */
    FcConfigSubstitute(NULL, wanted, FcMatchPattern);
    FcDefaultSubstitute(wanted);
    font = FcFontMatch(NULL, wanted, &result);
    if (font != NULL) {
        if ((lookAlike || IsFamily(font, family)) && FcPatternGetString(font, FC_FILE, 0, &file) == FcResultMatch)
            data = PlatLoadFile((const char *)file, size);
        FcPatternDestroy(font);
    }
    FcPatternDestroy(wanted);
    return data;
}
#endif

uint64_t PlatCpuMicroseconds(void)
{
    struct rusage use;

    if (getrusage(RUSAGE_SELF, &use) != 0)
        return 0;
    return (uint64_t)(use.ru_utime.tv_sec + use.ru_stime.tv_sec) * 1000000
           + use.ru_utime.tv_usec + use.ru_stime.tv_usec;
}
