# Escape Velocity Plus

## How to install

- Download the game for your OS from [releases](https://github.com/Xellzul/EVPlus/releases)
- Extract into a folder containing [Escape Velocity Nova: Community Edition](https://escape-velocity.games/)

- The game will fight with EV Nova CE on nplay target - last one wins
- Open last pilot and Settings is not transferable between CE and EV Plus

## Build

Needs CMake 3.24+, Ninja, `sh`, `make` and `xz`. The first configure downloads and builds SDL 3, FFmpeg, FreeType
and yyjson.

| Platform | Build on | Compiler and extras |
|---|---|---|
| Linux | Linux | clang, `pkg-config`, fontconfig and SDL's X11/Wayland/audio headers (see below) |
| Windows | Linux (cross-build) | [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) in `/opt/llvm-mingw` |
| macOS | a Mac | Xcode command line tools, Ninja from Homebrew (`brew install ninja`) |

```sh
cmake --preset linux      # or: windows, macos
cmake --build build/linux
```

The game and its libraries end up in `build/<preset>/` (`evnova64`, or `evnova64.exe` on Windows).

<details>
<summary>Linux packages (Debian/Ubuntu)</summary>

```sh
sudo apt install cmake ninja-build clang make xz-utils pkg-config libfontconfig-dev \
  libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxfixes-dev libxi-dev libxss-dev libxtst-dev \
  libxkbcommon-dev libwayland-dev wayland-protocols libdecor-0-dev \
  libegl-dev libgl-dev libgles-dev libdrm-dev libgbm-dev \
  libasound2-dev libpulse-dev libpipewire-0.3-dev libdbus-1-dev libudev-dev
```

</details>

<details>
<summary>Build options</summary>

| Option | Use |
|---|---|
| `-DLLVM_MINGW=/path` | llvm-mingw somewhere other than `/opt/llvm-mingw` |
| `-DFFMPEG_TARBALL=/path/ffmpeg-9.0.2.tar.xz` | offline: use this file instead of downloading |
| `-DSDL3_TARBALL=/path/SDL3-3.4.22.tar.gz` | offline |
| `-DFREETYPE_TARBALL=/path/freetype-2.14.3.tar.xz` | offline |
| `-DYYJSON_TARBALL=/path/yyjson-0.13.0.tar.gz` | offline |
| `-DFFMPEG_ROOT=/path`, `-DSDL3_ROOT=/path`, `-DFREETYPE_ROOT=/path` | use an installed library instead of building it |

</details>

## Run

You need the files of the Windows (Community Edition) version of EV Nova: `Nova.rez`, `Nova Files`,
`Nova Plug-ins` and the fonts `Geneva.ttf` and `Charcoal.ttf`. Copy the program
and its libraries into that folder and start it there. On macOS the game folder is the one that holds the app.

## Docs

- [GameBaseSettings.json](Docs/GameBaseSettings.md): gameplay numbers a scenario can change
- [Cheats](Docs/Cheats.md): debug keys

## Credits:
andrews05 for CE patches - https://github.com/andrews05/EV-Nova-CE

Portions of this software are copyright © 2026 The FreeType Project (https://freetype.org). All rights reserved.

yyjson (https://github.com/ibireme/yyjson): Copyright (c) 2020 YaoYuan <ibireme@gmail.com>, MIT License.
