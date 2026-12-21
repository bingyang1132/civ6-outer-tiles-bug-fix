# Culture Victory Bug Fixes

[中文](README.md)

A Civilization VI: Gathering Storm mod that fixes three base-game bugs around tourism and culture victory (formerly Outer Tiles Bug Fix):

1. When the tourism toward one civilization gets high (about 83,886 per turn after bonuses), the base game turns it negative and tourists drop instead of rising;
2. on tiles a city owns beyond its work range, improvements add no tourism and bring in no tourists;
3. the appeal of those far tiles does not follow the city's appeal bonuses.

A GameCore plugin for [Civ6DllLoader](https://github.com/sociometry/Civ6DllLoader); the loader is included.

Version 1.1.0. Steam Workshop: <https://steamcommunity.com/sharedfiles/filedetails/?id=3858639574>

## What it does

### Tourism overflow

Every turn the game takes your tourism times (100% + the bonuses toward a civilization) as your tourism toward it, and adds that to your lifetime tourism toward it, which turns into tourists from it. The bonuses include open borders, trade routes, monopolies and so on. In the base game this step overflows: once the result passes about **83,886**, it becomes a large negative number, the tourism toward that civilization shows as negative, lifetime tourism goes down every turn and tourists drop.

The higher the bonus, the sooner it happens: with +50% it starts at about 55,900 tourism, with +100% at about 41,900. So a typical report reads "after open borders or a trade route with a civilization, my tourism toward it turned negative; with less tourism it is fine again".

With this mod the step is computed correctly up to about 8.38 million per turn. Where nothing overflowed, the result is exactly the base game's. INI key: `TourismOverflow`.

### Far tiles

A city can own tiles beyond its work range: the base-game work range is 3 rings and borders grow to ring 5; with Harmony in Diversity (HD) borders reach ring 8. Culture-victory empires usually have only 4–5 cities whose borders grow many rings, so tourism and appeal on these far tiles matter a lot. The base game has two problems with those far tiles:

| Problem | Base game | With this mod | INI key |
|---|---|---|---|
| Tourism (from ring 4 in the base game) | Improvements (Seaside Resorts, Ski Resorts, Moai, the Great Wall, Golf Courses and so on) and features on tiles beyond the work range add no tourism, so they bring in no tourists | Counted like nearer tiles and accumulated into tourists every turn | `Tourism` |
| Appeal (from ring 5 in the base game) | The city's appeal bonuses (the Eiffel Tower, Great People and so on) reach only one ring beyond the work range (ring 4 in the base game); further out, appeal stays at an old value and updates only when something changes on the tile or next to it (a district or an improvement is built, for example) | Updated with the city's bonuses like nearer tiles | `Appeal` |

- Tourism from National Parks, districts, wonders and Great Works was never affected; this mod does not change it.
- Tiles that belong to no city are out of scope: they never get city bonuses in the first place.

## Install

1. Either:
   - subscribe on the Steam Workshop (link at the top of this page);
   - or download `PlotFix-1.1.0.zip` from [Releases](https://github.com/bingyang1132/civ6-outer-tiles-bug-fix/releases) and extract the `PlotFix` folder into the game's Mods folder (`Documents\My Games\Sid Meier's Civilization VI\Mods\`).
2. Enable "Culture Victory Bug Fixes" under Additional Content.
3. Start a game (new or loaded). The first time, Civ6DllLoader installs itself and asks you to restart the game; restart once, and from then on the loader updates itself. In the gear panel at the top right of the main menu, "enable GameCore plugins" must be ticked.
4. If the loader is already installed (there is a gear button at the top right of the main menu): after enabling, quit the game completely and start it again.

## Settings

Open `Binaries\Win64\Plugins\GameCore\PlotFix.ini` in the mod folder with Notepad:

| Key | Default | Meaning |
|---|---|---|
| `Tourism` | `1` | Tourism fix for far tiles; `0` turns it off |
| `Appeal` | `1` | Appeal fix for far tiles; `0` turns it off |
| `TourismOverflow` | `1` | Tourism overflow fix; `0` turns it off |
| `MaxRing` | `8` | Outermost ring checked (4-15); usually leave it |

Save the file and restart the game. Without the file the defaults apply. A Workshop update of this mod overwrites this file; change it again after an update.

## Compatibility and notes

- The two far-tile fixes change the numbers slightly: far tiles give more tourism and their appeal changes. Turn off either fix in the INI if you do not want it. The tourism overflow fix differs from the base game only where the base game gets it wrong (a negative value).
- One more limit is not fixed in this version: lifetime tourism toward a single civilization also overflows at about 8.38 million. This comes from reading the game code and has not been seen in a game yet; at 80,000 per turn it takes about 100 turns to reach.
- Requires Gathering Storm. Current game version only; after a game update the plugin notices the version mismatch, switches itself off and writes one log line, and the game runs as in the base game.
- Replaces no UI files and changes no rules data, so it does not conflict with mods such as Harmony in Diversity (HD).
- **Not guaranteed to be compatible with DLL mods that do not use Civ6DllLoader (mods that replace the whole GameCore); DLL mods that use Civ6DllLoader are compatible in principle. If you run into a bug, first check whether a DLL mod that does not use Civ6DllLoader is enabled.**
- Saves do not depend on this mod: turn it on or off at any time.
- Not tested in multiplayer; single player is recommended.
- If something goes wrong, please report it in the Workshop comments or in this repository's Issues, ideally with logs.

Log: `Logs\Civ6DllLoader_Loader.log` in the game's user folder (the Civilization VI folder under Documents). When it works there are two lines:

```
[PlotFix] config read: Tourism=1 Appeal=1 TourismOverflow=1 MaxRing=8
[PlotFix] 1.1.0 loaded: tourism fix ON, appeal fix ON, tourism overflow fix ON, ...
```

`NOT installed` after one fix means that fix could not be set up on this game version (the others still work), with the reason in brackets; a `NOT hooking` line means the whole plugin is off, with the reason after it.

## Thanks

The Civ6DllLoader shell and runtime are included with the loader author's permission (unchanged, see [THIRD_PARTY_Civ6DllLoader.txt](THIRD_PARTY_Civ6DllLoader.txt)): <https://github.com/sociometry/Civ6DllLoader>.

Thanks to Claude for its help. This credit is for the work itself and is not an endorsement of any company.

## Building from source

Needs: Visual Studio 2022 or Build Tools (C++ x64) and the [Civ6DllLoader 1.5.5](https://github.com/sociometry/Civ6DllLoader/releases) release (extracted; `SDK\HookAPI.h` is not distributed with this repository, sha256 `e1c74f2e8800b07c107e499a3d6ce1c6ed8f7fd94d319995619b354b016ae8f5`).

```
build.cmd <extracted release>\SDK
```

`build.cmd` checks the sha256 of the loader files, checks that the mod id matches the loader SQL, builds the plugin and assembles `out\Mods\PlotFix\` (copy it into the game's Mods folder). This repository contains no tests.

## Layout

| Path | Content |
|---|---|
| `src/` | plugin source and version resource |
| `mod/` | mod folder template: modinfo, settings file `PlotFix.ini`, `Config/PlotFix_LoaderShell.sql` for the loader |
| `build.cmd` | builds and assembles the mod folder |

## License

Not affiliated with or endorsed by Firaxis Games or 2K. No game files are included in this repository or the release packages.

MIT ([LICENSE](LICENSE)). The two bundled Civ6DllLoader files are not covered; see [THIRD_PARTY_Civ6DllLoader.txt](THIRD_PARTY_Civ6DllLoader.txt).
