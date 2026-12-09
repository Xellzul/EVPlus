# GameBaseSettings.json

Overrides engine constants.

## Where it goes

Put it in the game's folder, next to `Nova Files`.

| System  | Place                                                        |
|---------|--------------------------------------------------------------|
| Windows | next to `evnova64.exe`                                       |
| Linux   | next to `evnova64`                                           |
| macOS   | next to the `.app`                                           |

If you start the game by opening a `.nplay` file, put it next to that `.nplay` file instead.

## jump

| Key | Default | Range | What it does |
|-----|---------|-------|--------------|
| `fuelPerJump` | 100 | 1 to 32000 | Fuel one jump costs. AI ships and bay fighters with a smaller fuel tank can't jump. |
| `safeDistance` | 1000 | 0 to 30000 | How far from the system's centre you must be to jump. Outfit ModType 23 adds to it. Not checked in systems without a planet. |
| `arrivalDistance` | 1350 | 0.0 to 30000.0 | How far from the centre you arrive. |
| `daysMassStep1` | 100 | 0 to 32767 | Ships this heavy or more take one more day per jump. The slowest of you and your escorts counts. |
| `daysMassStep2` | 200 | 0 to 32767 | Ships this heavy or more take one day more again. |
| `runUpTicks` | -1 | -1 to 32767 | Hyperspace run-up in ticks (60 a second), for you and AI ships. -1 = as long as the run-up sound (`snd` 128): 364 for Nova; 350 if that sound is missing or can't be loaded. 0 counts as 1. The ship's jump speed divides it: 1.3 for most ships, 0.91 / 1.69 / 2.08 for the slow / semi-fast / fast jump flags. Your own run-up lasts at least about 0.93 s; AI ships have no minimum, so small values make them jump with no visible run-up. |
| `runUpTicksFast` | -1 | -1 to 32767 | The same in double time (speed-up key), with `snd` 129: 252 for Nova. Your own run-up lasts at least about 0.47 s. |

## landing

| Key | Default | Range | What it does |
|-----|---------|-------|--------------|
| `maxSpeed` | 0.75 | 0.01 to 1000.0 | Top speed (each axis) at which you can land. |
| `rangeScale` | 1.75 | 0.1 to 10.0 | Landing range (each axis) = the planet's picture width times this. Also for gates and wormholes. |
| `rangeFallback` | 75 | 1 to 32767 | Landing range (each axis) of a planet without a picture. |
| `autoClearRange` | 250 | 1 to 32767 | After a granted landing request, clearance comes when you are this close (each axis). |

## combat

| Key | Default | Range | What it does |
|-----|---------|-------|--------------|
| `repairInhibitFrames` | 300 | 0.0 to 1000000.0 | Delay before outfit ModType 49 (repair system) can fix your disabled ship. |
| `nonStrictSpeedBonus` | 1.5 | 0.1 to 100.0 | Speed factor for the player and escorts when strict play is off. |
| `afterburnerSpeed` | 1.8 | 0.0 to 100.0 | Top speed factor with the afterburner on, AI ships too. Also caps your speed when hit. |
| `afterburnerAccel` | 2.75 | 1.0 to 100.0 | Acceleration factor with the afterburner on. |
| `fighterStatBonus` | 1.333 | 0.1 to 100.0 | Shield, shield recharge and armour factor of bay fighters (yours too) and escape ships. |

## economy

| Key | Default | Range | What it does |
|-----|---------|-------|--------------|
| `priceMult` | 1.25 | 0.1 to 10.0 | Commodity prices: low = base ÷ this, medium = base, high = base × this. Junk prices too. |
| `priceMultBadRecord` | 1.1 | 0.1 to 10.0 | Replaces `priceMult` where your legal record in that system is negative (not at independent planets). |
| `priceMultDominated` | 1.5 | 0.1 to 10.0 | Replaces both of the above at a planet you dominate. |
| `minPrice` | 5 | 1 to 32767 | Lowest commodity price. |
| `tradeInShip` | 0.25 | 0.0 to 10.0 | Share of your old ship's price you get back. |
| `tradeInOutfit` | 0.5 | 0.0 to 10.0 | Share of its outfits' price you get back. |
| `outfitSellBack` | 0.5 | 0.0 to 10.0 | Share you get back for an outfit you had when you opened the outfitter. Bought since: full price. |
| `escortHire` | 0.1 | 0.0 to 10.0 | Share of a ship's price to hire it. |
| `escortDailyPay` | 0.01 | 0.0 to 10.0 | Share of a ship's base price a hired escort costs per day. Captured escorts are free. |
| `maxHiredEscorts` | 6 | 0 to 63 | Most hired and captured escorts (fighters and mission escorts don't count). |
| `captureOddsMax` | 75 | 0 to 100 | Best capture odds, percent. |

## legal

| Key | Default | Range | What it does |
|-----|---------|-------|--------------|
| `spreadFactor` | 0.65 | 0.0 to 1.0 | Each jump away from where it happened, a legal change is multiplied by this. |
| `statusSteps` | 1, 4, 16, 64, 256, 1024, 4096 | 1 to 65536 | Where each legal status name starts, times the government's crime tolerance. **Names only.** |
| `combatRatingKills` | 100 ... 25600 (9 steps, doubling) | 1 to 2147483647 | Where each combat rating name starts. **Names only.** |
| `dominateKills` | 12800 | 0 to 2147483647 | Kills before a planet takes your demand to surrender seriously. |
| `missionSpill` | 0.5 | 0.0 to 2.0 | Allies of the mission's government gain this share of its legal reward; enemies lose it. |
| `failDivisor` | 2 | 1 to 32767 | A failed mission costs its reward divided by this. |
| `abortFactor` | 5 | 0 to 20 | A mission with flag `0x0040` costs its reward times this when you abort it. |

**Names only:** these change the words you see, not how the AI treats you. The AI's
own legal and rating thresholds stay as in EV Nova.

## mission

| Key | Default | Range | What it does |
|-----|---------|-------|--------------|
| `takesFuel` | 100 | 0.0 to 32000.0 | Fuel you give a stranded ship (Nova's "Refuel Trader" missions). Missions with flag `0x0008` need this much fuel to be offered, and take it when they auto-abort. |

## time

| Key | Default | Range | What it does |
|-----|---------|-------|--------------|
| `escapePodDaysMin` | 15 | 0 to 16383 | Shortest escape pod flight, in days. |
| `escapePodDaysRange` | 30 | 1 to 16384 | Random extra days, up to one less than this. Defaults: 15 to 44 days. |

## ids

| Key | Default | Range | What it does |
|-----|---------|-------|--------------|
| `bountyHunterPers` | 1150 | 128 to 1151 | The pers sent after a player who dominates planets. See below. |
| `antiEscortFleetLight` | 382 | 128 to 383 | Fleet sent soon after you arrive when your trader escorts have a lot of cargo space. Plain Nova has no such fleet: a plug-in adds flët 382 to use it. |
| `antiEscortFleetHeavy` | 383 | 128 to 383 | Fleet sent when they have even more. A plug-in adds flët 383 to use it. |
| `antiEscortCargoLight` | 50 | 1 to 32767 | Total cargo space (tons) of your trader escorts from which the first fleet comes. |
| `antiEscortCargoHeavy` | 200 | 1 to 32767 | The same for the second fleet. |
| `escapePodText` | 13999 | 128 to 32767 | `desc` shown after an escape pod. |

### The bounty hunter

Not in plain Nova (it has no pers 1150).

If you dominate planets, it may show up when you arrive in a system or take off (odds in `spawn`), hail you
and attack.
That pers always attacks you, can't be bribed, gives no legal penalty when boarded, and comes back
after being destroyed (only 1 in 8 removes it). It never spawns as a random person.

## spawn

| Key | Default | Range | What it does |
|-----|---------|-------|--------------|
| `spawnOdds` | 7 | 1 to 32767 | Each new ship in a system: 1 in this chance it is a person. If not, 1 in this chance it is a whole fleet. Otherwise a single ship. Default: person 14%, fleet 12%, single ship 74%. A person that can't be picked means no ship. |
| `inFlightFleetOdds` | 500 | 2 to 32767 | Each frame while the system has fewer ships than usual: 1 in this a fleet comes in, another 1 in this a single ship. |
| `bountyHunterOddsOne` | 10 | 1 to 32767 | 1 in this: a bounty hunter, one planet dominated. |
| `bountyHunterOddsMany` | 5 | 1 to 32767 | The same, more than one dominated. |

## limits

| Key | Default | Range | What it does |
|-----|---------|-------|--------------|
| `maxShots` | 512 | 512 to 32767 | Most shots in flight at once: missiles, torpedoes, submunitions, planet defence and point defence shots. When full, a new shot is silently lost. |
| `maxBeams` | 64 | 64 to 32767 | Most beams firing at once. When full, a new beam is lost the same way. |
| `maxExplosions` | 120 | 120 to 32767 | Most explosions on screen at once. Only looks; small CPU cost. |
| `maxSmoke` | 120 | 120 to 32767 | Most smoke puffs and debris pieces on screen at once. Only looks; small CPU cost. |

## ai

Fine tuning of AI ships. Change with care.

| Key | Default | Range | What it does |
|-----|---------|-------|--------------|
| `jumpDistance` | 1000 | 0 to 30000 | How far from the system's centre an AI ship must be to jump. |
| `scanRange` | 100 | 0.0 to 30000.0 | Distance (each axis) at which a ship can scan you. Only values below 100 change anything, and they make scans fail. |
| `scanChance` | 75 | 0 to 100 | Chance in percent that a scan happens (the real chance is one more). |
| `escortRange` | 1250 | 0 to 30000 | Brave traders with a grudge fight within this distance (each axis), otherwise they flee. |
| `escortRangeSq` | 408375 | 302500.0 to 10000000000.0 | Escorts on "defend" drop a target this far from their leader, **squared** (about 639). They pick targets within 550. |
| `cloakDistance` | 165 | 0.0 to 30000.0 | Ships that cloak until close uncloak within this (each axis) of their target. |
| `dockRange` | 16 | 0.0 to 30000.0 | When you self-destruct, ships boarding you within this distance (each axis) are destroyed too. |
| `playFieldLimit` | 1000 | 0 to 32767 | AI ships pick random destinations only from landable planets with x and y below this (negative always pass). |
| `rangeMargin` | 0.95 | 0.0 to 10.0 | AI fires homing missiles at targets up to range ÷ √this (0.95: about 3% past range). |
| `rangeScale` | 2.5 | 0.0 to 100.0 | Freeflight rockets with a proximity radius fire only when the target is beyond that radius × this on both axes. |
| `rangeSlack` | 32 | 0 to 1000 | Added to weapon range when the AI checks if a target is in range. |
| `rangePad` | 32 | 0.0 to 1000.0 | Turrets fire only when the target is within weapon range + this (each axis). Turreted beams: fixed 32. |
| `minShieldWeight` | 0.25 | 0.0 to 2.0 | When warships size up a target, each ship's strength is scaled by its shield level, at least this. |
| `maxShieldWeight` | 1.0 | 0.0 to 2.0 | And at most this. |
| `killsPerStrength` | 6400 | 1 to 65536 | When AI ships decide whether to flee or call for help, your ship's strength counts 1× to 2× by your kills: kills ÷ (strength of ship 128 × this). Whole steps only: in Nova 1× below 25,600 kills, 2× from 25,600. |
| `respawnDelayTicks` | 45 | 0 to 1000000 | Ships whose parts unfold when firing fold back this many ticks (1/60 s) after the last shot. Only values below 45 change anything. |
| `boardCashInDelay` | 100 | 0.0 to 1000000.0 | Pirate wait after boarding. |
| `backOffDelay` | 120 | 0.0 to 1000000.0 | Pirate wait when backing off. |
| `formDeadband` | 8 | 0.0 to 1000.0 | Ships in formation don't correct inside this distance (each axis). |
| `formAccelScale` | 10 | 0.0 to 1000.0 | Formation catch-up speed, times the ship's acceleration. |
| `formDampCap` | 0.8 | 0.0 to 1.0 | Ionisation slows formation catch-up by at most this share (0.8 = 80%). |
