/* winmain.cpp -- the game's entry, the exe's WinMain (win 0x004d2a80). The program's own entry point is
   the platform layer's, which calls this. Notes: Research/notes/winmain.md */
#include "burger.h"
#include "game.h"
#include "platform.h"
#include "gamepaths.h"
#include "crashlog.h"
#include "engine/core/log.hpp"

/* .nplay files: a .nplay's folder is the game's folder, with its own Nova Plug-Ins, Pilots and maybe Nova Files */
static void Startup(void)
{
    PlatRegisterFileType("EV Nova.exe", ".nplay", "EVNova.Play.1", "application/x-evnova-play", "Play EV Nova");
}

/* the engine's log lines go to the debug log */
static void WriteLogLine(const std::string &line) noexcept
{
    crashlog(line.c_str());
}

// FUNCTION: EVNOVA 0x004d2a80
int GameMain(void)
{
    Startup();
    CreateGameWindow();
    InitPaths(PlatOpenedPath());
    crashlog_open("debuglog.txt");          /* relative name: InitPaths sets the game folder current */
    SetLogWriter(WriteLogLine);
    atexit(ShutdownWinGame);
    OSCursorReset();
    if (EVOpenResourceFile(JoinPath(paths.exe, "Nova.rez").c_str()) != 0) {
        char message[kPlatPathMax + 256];

        snprintf(message, sizeof message, "Nova.rez was not found in %s\n\nEV Nova Plus needs the files of the "
                 "Windows (Community Edition) version of EV Nova in that folder: Nova.rez, Nova Files and "
                 "Nova Plug-ins.", PlatExeFolder());
        crashlog(message);
        PlatAlert("EV Nova", message);
        ExitToShell();
    }
    InitFonts();
    InitEVNova();
    return 0;
}
