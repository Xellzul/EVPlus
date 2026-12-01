# Changelog

## [0.3.0](https://github.com/Xellzul/EVPlus/compare/v0.2.0...v0.3.0) (2026-12-01)


### Features

* macOS Intel builds ([62e1e27](https://github.com/Xellzul/EVPlus/commit/62e1e274d18923c733bb0a6488465e1e4b51f9e8))


### Bug Fixes

* crashes with malformed plug-in dialogs and on Tab past the last item ([4c02876](https://github.com/Xellzul/EVPlus/commit/4c0287613c6b790934e808c9b5d6e595a763d164))

## [0.2.0](https://github.com/Xellzul/EVPlus/compare/v0.1.5...v0.2.0) (2026-11-30)

- The main menu shows the game's version; nightly builds of the newest code are on GitHub
- More shots (512), explosions (120) and smoke (120) on screen at once
- Mission offers and texts ignore input briefly after opening, until held keys are let go (Preferences: Dialog Delay)

### Other fixes

- Shipyard: Space subtracts the ammo of weapons that use another weapon's ammo
- .nplay files open the game with the plug-ins and pilots of their folder, on Windows, macOS and Linux
- Escape pod: the new ship starts with its full armour and a fresh asteroid field
- Plug-in missions that move the player in flight (`M`/`N`): the new system gets its own ships, stars and asteroids
- Hypergate and wormhole arrivals explore the system and its nebulae like a jump
- `GameBaseSettings.json` in the game folder (optional) changes gameplay rules: fuel per jump, landing, afterburner, prices, escorts, legal record spread, spawn odds, AI tuning and more; without it the game is unchanged

## [0.1.5](https://github.com/Xellzul/EVPlus/releases/tag/v0.1.5) (2026-11-27)

- Jump flash is always shown
- Preferences: Game size (how much space you see)
- Key settings: keys bound twice are shown in red, double-speed key can be changed
- Galaxy map: special goods can be listed (Preferences: Map Special Goods)
- Player Info: shield and armor show their raw values
- Escort hiring: shows the daily pay under the hiring price
- Player Info: Jump Time in days
- Outfitter: description lists the outfit's effects and weapon stats (Preferences: Outfit Stats)
- AI ships count the marines among their default outfits when boarding
- Asteroid field and particles stay in place when flying far from the system centre
- Plug-in mission texts: <PAY> in active-mission briefings shows 0 instead of a garbage number for missions without pay
- NPC quadrant turrets now fire across north
- Revive cheat (Home) only works with cheats turned on
- Lower CPU use: busy-waiting removed from the frame limiter
- Removed: ddraw, registration, version check and the Captain Hector ship
- Two copies of the game can run at the same time
- Ship colours (`gövt` and `përs` ShipColor) now tint ships correctly
- Main screen: pressing E (Enter Ship) no longer carries the key press into flight
- Plug-ins and data files are loaded in the order of their names
- Native open-pilot dialog
- Alt+Enter switches between full screen and a resizable window
- Modern text rendering
- 8-bit sound effects play at full quality
- Plug-in PICT sprites whose mask ID is their own picture load, with white as transparent, as on the Mac
- Glow and explosion effects are clearer; Preferences: Original Blending option
- Profiler: Shift + framerate key shows live timings, Ctrl + framerate key writes profile.txt

### Other fixes

- Sound: no crash when every channel is busy, distant sounds no longer play at full volume
- Asteroid field is in place after take-off and pilot load, not drifting in from the screen edges
- Beams hit the first asteroid in their path
- Defense ships drop a target that turns invisible
- Fleet ships without cargo space no longer carry random cargo
- Main menu art is always centred (was shifted up and left on small screens)
- Mission dialog: long mission names are cut with an ellipsis, as on the Mac
- Haggle: A and L work with Shift or Caps Lock
- Outfitter and shipyard: clicking the grid at a large UI scale no longer crashes
- Plug-ins: over-long names and texts are cut instead of overflowing, a trade centre without goods no longer freezes the game, PICT sprites with too few frames no longer crash

## [0.1.4](https://github.com/Xellzul/EVPlus/releases/tag/v0.1.4) (2026-11-22)

- Shipyard: Total Space shows the space with all standard equipment sold
- Galaxy map: Goods Traded and special cargo can show each commodity's price levels, including disaster modifiers

## [0.1.3](https://github.com/Xellzul/EVPlus/releases/tag/v0.1.3) (2026-11-21)

- Shipyard: used ships show their stats against the new ship

## [0.1.2](https://github.com/Xellzul/EVPlus/releases/tag/v0.1.2) (2026-11-21)

- Mouse wheel: zoom in flight and on the galaxy map, scroll for shops and mission texts
- Shipyard: double-click opens its description
- Asteroid Scaling based on screen size, asteroid cap increased from 16 to 1024
- Starfield density matches the 1024x768 game on any screen size

## [0.1.1](https://github.com/Xellzul/EVPlus/releases/tag/v0.1.1) (2026-11-20)

- No QuickTime dependency
- Unintended keypresses won't skip movies / launch fighters
- Mission computer and bar: available missions are listed correctly by their display weight
- Rendering in SDL, on the GPU
- Positional audio (stereo panning)

### Other fixes

- Key settings: `[` and `]` fixed orientation

## [0.1.0](https://github.com/Xellzul/EVPlus/releases/tag/v0.1.0) (2026-11-19)

- Mac, Win, Linux 64-bit builds
- Hyperspace white-out from the Mac 1.1.1 release
- Preferences dialog redone and moved to JSON, EVNova.ini no longer needed
- The interface is scaled; resolution and UI scale change without a restart
- Brightness setting fixed, the slider works live on the whole screen
