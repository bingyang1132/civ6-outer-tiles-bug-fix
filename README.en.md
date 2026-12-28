# Base Game Bug Fixes

[中文](README.md)

A Civilization VI: Gathering Storm mod that fixes a set of bugs in the base game engine (formerly Culture Victory Bug Fixes, before that Outer Tiles Bug Fix):

1. When the tourism toward one civilization gets high (about 83,886 per turn after bonuses), the base game turns it negative and tourists drop instead of rising;
2. on tiles a city owns beyond its work range, improvements add no tourism and bring in no tourists;
3. the appeal of those far tiles does not follow the city's appeal bonuses;
4. tiles handed straight to a city by a mod or the World Builder miss the effects they should get;
5. when the resource, terrain or feature of a tile inside borders changes, its effects do not follow;
6. when you buy a tile with an improvement on it, the improvement's effects count twice;
7. when a mod puts a resource on a tile that already has an improvement, you do not own it, and removing the improvement leaves you at -1;
8. in the Monopolies and Corporations mode, luxuries added or removed during a game count for monopolies only after a reload.

A GameCore plugin for [Civ6DllLoader](https://github.com/sociometry/Civ6DllLoader); the loader is included.

Version 1.2.1. Steam Workshop: <https://steamcommunity.com/sharedfiles/filedetails/?id=3858639574>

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

### Tile effects

When a mod, a cheat panel, an event or the World Builder changes a tile, the base game often does not update the effects the tile gets. These four cases now work as if the tile had been obtained in normal play:

| Problem | Base game | With this mod | INI key |
|---|---|---|---|
| Tiles handed straight to a city | Tiles added with mods such as Cheat Map Editor miss the effects that count tiles (policies, buildings and civilization abilities like "+gold on mines with a resource") | Same as a bought tile; moving a tile to another city or owner, or clearing its owner, is followed too | `OwnerChange` |
| A resource, terrain or feature that changes inside borders | When a resource appears, the terrain changes or woods are planted on a tile you already own, some effects never arrive; when it goes away, some stay | Counted at once by what the tile is now | `PlotRefresh` |
| Buying a tile with an improvement | If someone else's or nobody's improvement already stands there, its effects count twice after the purchase | Counted once | `AnnexSingle` |
| A resource that appears under an improvement | When a mod puts a resource on a tile that already has an improvement, you do not own it and a luxury gives no amenities; removing the improvement then leaves you at -1. Removing or swapping the resource does not change the amount either | Added when it appears, taken off when it goes; removing the improvement returns to the old amount | `ResourceCount` |

With normal settling, buying and building, the results are the base game's.

### Monopolies

Only for the Monopolies and Corporations mode. Two problems, one INI key, `Monopoly`:

- The base game counts the copies of each luxury on the map only when a game starts or is loaded. Luxuries added or removed during the game are missed, so the same position can have a monopoly before a reload and none after it, or the other way round. Now the real number on the map is used at all times.
- For a luxury with a single copy on the map, the base game ignores the required percentage: whoever has it has a monopoly. Now the percentage applies here too. At the base game's 60% the result is the same; mods that set it above 100% to switch monopolies off now really switch them off.

## Install

1. Either:
   - subscribe on the Steam Workshop (link at the top of this page);
   - or download `PlotFix-1.2.1.zip` from [Releases](https://github.com/bingyang1132/civ6-outer-tiles-bug-fix/releases) and extract the `PlotFix` folder into the game's Mods folder (`Documents\My Games\Sid Meier's Civilization VI\Mods\`). The result must be `Mods\PlotFix\PlotFix.modinfo`. With an extra folder level (for example `Mods\PlotFix-<version>\PlotFix\`) the loader does not find the plugin: the mod can be enabled but has no effect.
2. Enable "Base Game Bug Fixes" under Additional Content.
3. Start a game (new or loaded). The first time, Civ6DllLoader installs itself and asks you to restart the game; restart once, and from then on the loader updates itself. In the gear panel at the top right of the main menu, "enable GameCore plugins" must be ticked.
4. If the loader is already installed (there is a gear button at the top right of the main menu): after enabling, quit the game completely and start it again.

## Settings

Open `Binaries\Win64\Plugins\GameCore\PlotFix.ini` in the mod folder with Notepad:

| Key | Default | Meaning |
|---|---|---|
| `Tourism` | `1` | Tourism fix for far tiles; `0` turns it off |
| `Appeal` | `1` | Appeal fix for far tiles; `0` turns it off |
| `TourismOverflow` | `1` | Tourism overflow fix; `0` turns it off |
| `OwnerChange` | `1` | Effects for tiles handed straight to a city; `0` turns it off |
| `PlotRefresh` | `1` | Effects follow resource, terrain and feature changes; `0` turns it off |
| `AnnexSingle` | `1` | Effects of a bought improvement count once; `0` turns it off |
| `ResourceCount` | `1` | Your resource amount follows changes under an improvement; `0` turns it off |
| `Monopoly` | `1` | Monopolies are judged by the real number of copies on the map; `0` turns it off |
| `MaxRing` | `8` | Outermost ring checked (4-15); usually leave it |

Save the file and restart the game. Without the file the defaults apply. A Workshop update of this mod overwrites this file; change it again after an update.

## Compatibility and notes

- The two far-tile fixes change the numbers slightly: far tiles give more tourism and their appeal changes. Turn off either fix in the INI if you do not want it. The tourism overflow fix differs from the base game only where the base game gets it wrong (a negative value).
- The tile fixes do not go over the whole map when an old save is loaded: a tile that already misses effects gets them the next time it changes (resource, terrain, feature or owner). A resource amount that is already wrong is not corrected. A monopoly that should not exist ends on the next turn.
- One more limit is not fixed in this version: lifetime tourism toward a single civilization also overflows at about 8.38 million. This comes from reading the game code and has not been seen in a game yet; at 80,000 per turn it takes about 100 turns to reach.
- Requires Gathering Storm. Current game version only; after a game update the plugin notices the version mismatch, switches itself off and writes one log line, and the game runs as in the base game.
- Replaces no UI files and changes no game rules (it only adds a few marker rows to `GlobalParameters` for other mods to read), so it does not conflict with mods such as Harmony in Diversity (HD).
- **Not guaranteed to be compatible with DLL mods that do not use Civ6DllLoader (mods that replace the whole GameCore); DLL mods that use Civ6DllLoader are compatible in principle. If you run into a bug, first check whether a DLL mod that does not use Civ6DllLoader is enabled.**
- Saves do not depend on this mod: turn it on or off at any time.
- Not tested in multiplayer; single player is recommended. If you play multiplayer anyway, everyone needs the same version and the same INI settings.
- If something goes wrong, please report it in the Workshop comments or in this repository's Issues, ideally with logs.

Log: `%LOCALAPPDATA%\Firaxis Games\Sid Meier's Civilization VI\Logs\Civ6DllLoader_Loader.log`. When it works there are three lines:

```
[PlotFix] config read: Tourism=1 Appeal=1 TourismOverflow=1 OwnerChange=1 PlotRefresh=1 AnnexSingle=1 ResourceCount=1 Monopoly=1 MaxRing=8
[PlotFix] 1.2.1 loaded: tourism fix ON, appeal fix ON, tourism overflow fix ON, ...
[PlotFix] tile owner fix ON, tile refresh fix ON, single improvement effect fix ON, resource count fix ON, monopoly fix ON, marker for other mods ON
```

`NOT installed` after one fix means that fix could not be set up on this game version (the others still work), with the reason in brackets or in a line before it; a `NOT hooking` line means the whole plugin is off, with the reason after it.

## For mod authors

While the plugin is active, the gameplay database table `GlobalParameters` has the rows below; UI Lua and gameplay Lua can both read them. Without this mod, on an unsupported game version, or when the player switched a fix off in the INI, the row does not exist and reads as `nil`.

| Name | Value | Meaning |
|---|---|---|
| `BASEGAMEFIX_VERSION` | `10201` | the plugin is loaded; the number is its version (1.2.1; 1.2.0 is `10200`) |
| `BASEGAMEFIX_PLOT_OWNER` | `1` | tiles handed over by `plot:SetOwner` or the World Builder's `SetPlotOwner` get every effect a bought tile gets |
| `BASEGAMEFIX_PLOT_REFRESH` | `1` | after a resource, terrain or feature change inside borders, effects follow at once |
| `BASEGAMEFIX_ANNEX_SINGLE` | `1` | an improvement on a tile you buy gives its effects once |
| `BASEGAMEFIX_RESOURCE_COUNT` | `1` | when `ResourceBuilder.SetResourceType` adds, swaps or removes a resource on a tile with an improvement, the owner's amount follows |
| `BASEGAMEFIX_MONOPOLY` | `1` | monopolies follow the real number of copies on the map, and a luxury with a single copy also obeys `MONOPOLY_REQUIRED_RESOURCE_CONTROL_PERCENTAGE`; above 100 there are no monopolies (since 1.2.1) |
| `BASEGAMEFIX_TOURISM_OVERFLOW` | `1` | high tourism toward one civilization no longer turns negative (since 1.2.1) |
| `BASEGAMEFIX_FAR_TOURISM` | `1` | improvements and features beyond the work range count for tourism (since 1.2.1) |
| `BASEGAMEFIX_FAR_APPEAL` | `1` | the appeal of far tiles updates with the city's bonuses (since 1.2.1) |

The DLL writes these rows while the game builds its database, so you will not find them in the mod's SQL / XML files. The log lists every name with its value (since 1.2.1), for example:

```
[PlotFix]   BASEGAMEFIX_PLOT_OWNER = 1
```

`GlobalParameters.NAME` gives you a number.

Use plain `SetOwner` when the fix is there, and your present way when it is not:

```lua
-- true only when Base Game Bug Fixes is running and this fix is really installed
local function IsFixed(name)
    return (GlobalParameters[name] or 0) == 1
end

function GiveTile(plot, playerID, city)
    if IsFixed("BASEGAMEFIX_PLOT_OWNER") then
        plot:SetOwner(playerID, city:GetID())
    else
        BuyTileFromUI(plot, playerID, city)    -- your present way, e.g. buying the tile from the UI
    end
end
```

- The order no longer matters: you may place the resource before or after handing over the tile. Check `BASEGAMEFIX_PLOT_REFRESH` the same way before you rely on it.
- If you now call `ChangeResourceAmount` after `SetResourceType` to make up the amount, check `BASEGAMEFIX_RESOURCE_COUNT` first: with the fix, do not add it again, or it counts twice. Tiles without an improvement need nothing; the game counts the resource when the improvement is built.
- `SetOwner` only adds the missing effects. The other things a purchase does (paying, moving foreign units out, reassigning citizens) still do not happen.
- Do not write these rows yourself, and do not test for them in database scripts (SQL / XML); read them from Lua.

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
