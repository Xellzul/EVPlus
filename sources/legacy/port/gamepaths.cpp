/* gamepaths.cpp -- where the game's files are (gamepaths.h): the program's, preferences and game folders,
   and joining paths */
#include <stdio.h>
#include "burger.h"
#include "gamepaths.h"
#include "macport.h"
#include "platform.h"

#ifdef _WIN32
#define kSeparator '\\'
#else
#define kSeparator '/'
#endif

GamePaths paths;

static bool IsSeparator(char c)
{
#ifdef _WIN32
    return c == '\\' || c == '/';
#else
    return c == '/';
#endif
}

#ifdef _WIN32
static int PrefsFolder(char *folder, int size)
{
    return PlatEnv("APPDATA", folder, size);
}
#elif defined(__APPLE__)
/* ~/Library/Preferences */
static int PrefsFolder(char *folder, int size)
{
    char home[kPlatPathMax];
    int length;

    if (!PlatEnv("HOME", home, sizeof(home)))
        return 0;
    length = snprintf(folder, size, "%s/Library/Preferences", home);
    return length > 0 && length < size && PlatMakeFolder(folder);
}
#else
#define kPrefsFolderName    "EV Nova"

/* $XDG_CONFIG_HOME/EV Nova, or ~/.config/EV Nova; made when it is not there */
static int PrefsFolder(char *folder, int size)
{
    char base[kPlatPathMax];
    int length;

    if (PlatEnv("XDG_CONFIG_HOME", base, sizeof(base)) && base[0] == '/')
        length = snprintf(folder, size, "%s/%s", base, kPrefsFolderName);
    else if (PlatEnv("HOME", base, sizeof(base)))
        length = snprintf(folder, size, "%s/.config/%s", base, kPrefsFolderName);
    else
        return 0;
    return length > 0 && length < size && PlatMakeFolder(folder);
}
#endif

/* The folder `opened' names, or the one holding a .nplay; "" for anything else (other files keep the program's
   folder, as CE). Leaves the current folder there. */
static std::string OpenedFolder(const char *opened)
{
    char folder[kPlatPathMax];
    std::string parent = opened;
    size_t cut = std::string::npos;
    size_t i;

    if (opened[0] == 0 || PlatPathKind(opened, NULL) == kPlatNothing)
        return "";
    if (!PlatSetCurrentFolder(opened)) {
        if (stricmp(GetFileExtension(PathTail(opened)), "nplay") != 0)
            return "";
        for (i = 0; i < parent.size(); i++) {
#ifdef _WIN32
            if (IsSeparator(parent[i]) || (i == 1 && parent[i] == ':'))  /* "C:x.nplay" = C:'s current folder */
#else
            if (IsSeparator(parent[i]))
#endif
                cut = i;
        }
        parent = cut == std::string::npos ? "." : parent.substr(0, cut + 1);
        if (!PlatSetCurrentFolder(parent.c_str()))
            return "";
    }
    if (!PlatCurrentFolder(folder, sizeof(folder)))
        return "";
    return folder;
}

void InitPaths(const char *opened)
{
    char folder[kPlatPathMax];
    std::string root = OpenedFolder(opened);

    paths.exe = PlatExeFolder();
    paths.prefs.clear();
    if (PrefsFolder(folder, sizeof(folder)))
        paths.prefs = folder;
    SetGameRoot(root.empty() ? paths.exe : root);
    PlatSetCurrentFolder(paths.root.c_str());
}

void SetGameRoot(const std::string &root)
{
    std::string mac;
    std::string shared;

    paths.root = root;
    paths.data = JoinPath(root, "Nova Files");
    shared = JoinPath(paths.exe, "Nova Files");
    if (PlatPathKind(paths.data.c_str(), NULL) != kPlatFolder && PlatPathKind(shared.c_str(), NULL) == kPlatFolder)
        paths.data = shared;
    paths.plugins = JoinPath(root, "Nova Plug-Ins");
    mac = JoinPath(root, "Plug-Ins");
    if (PlatPathKind(paths.plugins.c_str(), NULL) != kPlatFolder && PlatPathKind(mac.c_str(), NULL) == kPlatFolder)
        paths.plugins = mac;
}

std::string JoinPath(const std::string &folder, const char *name)
{
    std::string path = folder;

    if (!path.empty() && !IsSeparator(path.back()))
        path += kSeparator;
    path += name;
    return path;
}

const char *PathTail(const char *path)
{
    const char *tail = path;

    for (; *path != 0; path++) {
        if (IsSeparator(*path))
            tail = path + 1;
    }
    return tail;
}

std::string PilotFilePath(const unsigned char *pname)
{
    char name[256];
    char utf8[0x400];

    PStr2CStr(name, pname);
    TextToUtf8(utf8, name, sizeof(utf8));
    return JoinPath(paths.pilots, utf8) + ".plt";
}
