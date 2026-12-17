# Changelog

## [0.5.1](https://github.com/Xellzul/EVPlus/compare/v0.5.0...v0.5.1) (2026-12-17)


### Bug Fixes

* a cut-off pilot file is refused instead of loading with junk data ([06eedb3](https://github.com/Xellzul/EVPlus/commit/06eedb398e929007f05ba4bdcc38f08a2dcdb20d))
* a missing Geneva font is reported at start instead of replaced by a system font ([46c6819](https://github.com/Xellzul/EVPlus/commit/46c6819896e420f5352030379d1f6d2a792cd169))
* an upright font file is chosen over an italic one ([70f71f2](https://github.com/Xellzul/EVPlus/commit/70f71f2fcc2f118e9774bc84d0d1af1b16098988))
* crash on missing Geneva.ttf ([edef4d5](https://github.com/Xellzul/EVPlus/commit/edef4d563cd5d72cf93295c89b69ba08ce03130a))
* font files beside the game are chosen in file-name order ([c5a5574](https://github.com/Xellzul/EVPlus/commit/c5a557482dca29ea135a1bb10dc129c66b6be05e))
* no font line is lost from the debug log ([ec906e9](https://github.com/Xellzul/EVPlus/commit/ec906e9b91606f43613ff0c0f4bb0b3ccd1aeb88))
* small text is drawn at 9 px again, as in the original game ([130807c](https://github.com/Xellzul/EVPlus/commit/130807cb02c02ae0e6765264cef2e262b355218e))
* the menu font defaults to Geneva again when the game data names none ([786c136](https://github.com/Xellzul/EVPlus/commit/786c13623f1105ae0567f3d939e4653a055a1c14))
* titles use a real Times font where one is installed ([b49a641](https://github.com/Xellzul/EVPlus/commit/b49a641e2c12e5aaa95b9ad2751f0a9355423132))
* titles use Charcoal on every system ([57ed7b3](https://github.com/Xellzul/EVPlus/commit/57ed7b3370b8dab79ac07ea603225e4919cf396b))
* unknown font names get Geneva's stand-in when Geneva is missing ([7f87334](https://github.com/Xellzul/EVPlus/commit/7f87334d28d79fc6b5ead126971607975e3de196))

## [0.5.0](https://github.com/Xellzul/EVPlus/compare/v0.4.0...v0.5.0) (2026-12-15)


### Features

* sharper radar at high UI scales ([edeef74](https://github.com/Xellzul/EVPlus/commit/edeef74d37af0cfd15452f2652659e69496e906b))
* shot, beam, explosion and smoke limits can be raised in GameBaseSettings.json ([ed36c01](https://github.com/Xellzul/EVPlus/commit/ed36c018f21f5618cd114e53cc9b226fd0a1427a))
* the mouse wheel scrolls long ship descriptions in the shipyard ([d26c8db](https://github.com/Xellzul/EVPlus/commit/d26c8dbc1ce556d42849d02c8ecc4de131e9cb5f))


### Bug Fixes

* a click in a text field right after a window closed could select all its text ([67cd55f](https://github.com/Xellzul/EVPlus/commit/67cd55f8496412467d4ac44ca3bd5316b607d362))
* a mission ship destroyed or disabled after its mission aborted crashes the game ([1e56f39](https://github.com/Xellzul/EVPlus/commit/1e56f396f29ea509bfc88abf2e04ae19c53c6070))
* arrow keys scroll through shipyards that sell more than 512 ships ([b69ca4f](https://github.com/Xellzul/EVPlus/commit/b69ca4f7d01bfa968ef216acf89e7c18148e1422))
* button, checkbox and pop-up menu labels sit centred ([0102541](https://github.com/Xellzul/EVPlus/commit/01025411c4178942942e17b04fc102afa3fa98ae))
* dialog shortcuts no longer clash with Ctrl keys and typed symbols ([61dcfc5](https://github.com/Xellzul/EVPlus/commit/61dcfc597726dbaeffbf23ff0295d445da5422d0))
* dragging the galaxy map no longer slows the game to a crawl ([d3aa56c](https://github.com/Xellzul/EVPlus/commit/d3aa56cbddbe586da3ef7611fe79140f713f7f1f))
* hyperspace run-up lasts as long as its sound ([c8a1ecb](https://github.com/Xellzul/EVPlus/commit/c8a1ecb52ed80d457cdfbbdce8bb9bfaf2dfb085))
* letter keys work with an input method on Linux ([ffd579d](https://github.com/Xellzul/EVPlus/commit/ffd579dd660809d723ce52c930dc20ad7d90fde9))
* scrolling the shipyard keeps the selected ship ([129f10c](https://github.com/Xellzul/EVPlus/commit/129f10c90e6f74479e62549ba2512dbfd773b2a0))
* ship greetings of exactly 42 characters are no longer replaced by a stock reply ([02a7a2e](https://github.com/Xellzul/EVPlus/commit/02a7a2e0d0f9346c00583dba7d2bf9112cc95b94))
* store sprite token pointers after the final RLE buffer resize ([7f13525](https://github.com/Xellzul/EVPlus/commit/7f1352558329ae0428276984d93db99b3a1353cd))
* the outfitter no longer buys or sells an outfit you did not select ([0d5cc57](https://github.com/Xellzul/EVPlus/commit/0d5cc579c136025b2a983a0672559fb568f59c68))
* Windows download is now a zip ([8cf30a6](https://github.com/Xellzul/EVPlus/commit/8cf30a6d22dab3c1f6bc98ebc10c624581422d40))

## [0.4.0](https://github.com/Xellzul/EVPlus/compare/v0.3.0...v0.4.0) (2026-12-04)


### Features

* new installs start with mostly original games settings ([5150a69](https://github.com/Xellzul/EVPlus/commit/5150a69cee624189ca4442340f73df587b8a718c))
* sharper galaxy map, borders stay visible while dragging ([695cb19](https://github.com/Xellzul/EVPlus/commit/695cb195809b009d6d5192bc3a372d2701799f2c))


### Bug Fixes

* a crash clicking a main-menu button with plug-ins ([9c1b791](https://github.com/Xellzul/EVPlus/commit/9c1b79142fcab7daca0280994744e2041fe9b614))
* a crash entering a system with a plug-in planet that has no sprite ([b9c5d71](https://github.com/Xellzul/EVPlus/commit/b9c5d71dfbdd56ae916c66aac5a8fea588e05fcb))
* a crash in asteroid fields when a plug-in asteroid sprite fails to load ([6c220e2](https://github.com/Xellzul/EVPlus/commit/6c220e2207c3d1bbd951b4dbc37f462f3cd3d262))
* a crash in dialogs from plug-ins that leave out a dialog item ([914c4dd](https://github.com/Xellzul/EVPlus/commit/914c4ddf482dc464e3b8aa06135647843e58c772))
* a crash in the mission computer with very many offered missions ([312dd4f](https://github.com/Xellzul/EVPlus/commit/312dd4f0b3c3b215bb4cc1952f60598b16777477))
* a crash in the trade center with plug-ins whose disaster has no commodity ([4c60487](https://github.com/Xellzul/EVPlus/commit/4c60487fcaa1dddaefb6978f97ac7d8cf5e44393))
* a crash when a plug-in planet fires a beam or silent weapon ([463d876](https://github.com/Xellzul/EVPlus/commit/463d87657638d8edc4d7043187f59cac3b0e19a7))
* a crash when a plug-in ship without a shän fires ([5110d8c](https://github.com/Xellzul/EVPlus/commit/5110d8c38e6d789547d8217d40d870f2e73340dd))
* a crash when plug-in missions abort each other ([ba05b6d](https://github.com/Xellzul/EVPlus/commit/ba05b6d35408a7a2ddbadfd3698058fbbb7af2d5))
* a crash with plug-in pictures, icons or patterns of odd sizes. ([040291b](https://github.com/Xellzul/EVPlus/commit/040291b1491e6af363f750130e857a86014de2f2))
* a crash with plug-ins whose fighter bay names a missing ship ([2b369ed](https://github.com/Xellzul/EVPlus/commit/2b369ed5d654dc536fbba4483ecd6ab877e03742))
* a crash with plug-ins whose text lists are cut short ([aabb6c8](https://github.com/Xellzul/EVPlus/commit/aabb6c8d50d4a83203cafc115dd0c98f500a0695))
* a rare crash when AI ships finish inspecting or refuelling ([af4359b](https://github.com/Xellzul/EVPlus/commit/af4359b21ee031fbf1b99eb2608f2444dfe95ee6))
* a rare crash when an escort's carrier disappears while it is jumping or docking ([fcdec81](https://github.com/Xellzul/EVPlus/commit/fcdec816c9026898db33a8bea4599832a663ce81))
* a ship's folding animation could go wrong after it fired some beams ([b0f57c1](https://github.com/Xellzul/EVPlus/commit/b0f57c129e356fda643def6cf45d6372f71091a4))
* accepting the last mission in the mission computer no longer reads garbage for its title ([9241569](https://github.com/Xellzul/EVPlus/commit/92415693005036ea3fbc5cb526dee71257d13134))
* AI ships launching Vell-os Darts no longer play a beep ([3d2994e](https://github.com/Xellzul/EVPlus/commit/3d2994e3cc9e81e8c3135f633883d40cfbfeb6d7))
* bright weapon particles no longer turn dark or green ([3e73253](https://github.com/Xellzul/EVPlus/commit/3e73253b5bad52a473b024f1da5f68b49a3ea913))
* crashes at startup with plug-ins that have broken sprite sizes or frame counts ([96bbce5](https://github.com/Xellzul/EVPlus/commit/96bbce5d9f16a956aa2d1ef1512e335232bf9b3f))
* crashes with plug-in missions that name a missing düde, system or government, or an unknown cargo ([65d50f4](https://github.com/Xellzul/EVPlus/commit/65d50f40c29d46ea284b886392bf23fd1a1ab5e1))
* destroy-planet mission ships no longer read far past the ship table ([c940a82](https://github.com/Xellzul/EVPlus/commit/c940a82a528b3b92390addc6ef911015ce88360c))
* hailing a planet without a sprite no longer crashes the comm dialog ([c7dae78](https://github.com/Xellzul/EVPlus/commit/c7dae78e552110e2dd17975e3324e49a88daf85a))
* murk fades objects smoothly into the background ([0ebcd0b](https://github.com/Xellzul/EVPlus/commit/0ebcd0bea2212c57bc5685ee5478f25f4d4b90d4))
* odd advice text and lightning beams with some plug-ins ([0d861e8](https://github.com/Xellzul/EVPlus/commit/0d861e847f88d0199bce053cac9a87b72acd57ac))
* plotted route survives systems switching off behind you ([944aa3f](https://github.com/Xellzul/EVPlus/commit/944aa3f65720cdb2f3d7d45fe3ab2e013b74d15c))
* random missions no longer read past the system table for planets in hidden systems ([1e46b04](https://github.com/Xellzul/EVPlus/commit/1e46b044e6d4f8bde2335a55b344ba5a1ccec956))
* sharper outfitter and shipyard pictures when the interface is scaled up ([6ae7afb](https://github.com/Xellzul/EVPlus/commit/6ae7afb4041bd286cd1e5ec435370c515e33555d))
* the debug log shows the real build version, date and system ([2e2b15d](https://github.com/Xellzul/EVPlus/commit/2e2b15d1e6db4872aab9a1a9a7fc3d306398fbaf))
* the hypergate map no longer labels unlinked systems as "linked" ([e3eecf3](https://github.com/Xellzul/EVPlus/commit/e3eecf3d922c3cba00408061ed4a9a092898b51b))
* the landing approach greets and measures the planet you asked to land on ([619f14e](https://github.com/Xellzul/EVPlus/commit/619f14e691d7daa41550f3a5c79561572ff7c3d8))
* the Open Pilot dialog on macOS no longer hangs when it closes without OK or Cancel ([0c260cb](https://github.com/Xellzul/EVPlus/commit/0c260cb43f3a95bc4f278ba7a9dcee3e738c5047))


### Performance

* the spaceport planet picture is drawn on the GPU ([1742f81](https://github.com/Xellzul/EVPlus/commit/1742f81a287dac7496bf225a8946bdcaaabd1b1a))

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
