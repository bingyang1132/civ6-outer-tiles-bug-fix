# Base Game Bug Fixes

[中文](README.md)

A Civilization VI: Gathering Storm mod that fixes a set of bugs in the base game engine (formerly Culture Victory Bug Fixes, before that Outer Tiles Bug Fix):

1. When the tourism toward one civilization gets high (about 83,886 per turn after bonuses), the base game turns it negative and tourists drop instead of rising;
2. when one city makes a lot of points for one class of Great People (about 83,886 per turn after bonuses), the base game turns that negative too, and the collected points are lost;
3. on tiles a city owns beyond its work range, improvements add no tourism and bring in no tourists;
4. the appeal of those far tiles does not follow the city's appeal bonuses;
5. tiles handed straight to a city by a mod or the World Builder miss the effects they should get;
6. when the resource, terrain or feature of a tile inside borders changes, its effects do not follow;
7. when you buy a tile with an improvement on it, the improvement's effects count twice;
8. when a mod puts a resource on a tile that already has an improvement, you do not own it, and removing the improvement leaves you at -1;
9. in the Monopolies and Corporations mode, luxuries added or removed during a game count for monopolies only after a reload;
10. the button for buying a Great Person disappears at a price of 1,000,000, and above about 8.39 million buying one pays you instead;
11. specialists you lock by hand give double Great Person points;
12. a captured or traded city misses its new owner's bonuses for buildings, and their yields can drop to 0;
13. when several sources give the same bonus, extra yields of Great Works and "adjacency also gives" work only once;
14. conditions such as "the city has an improved resource" only look at 3 rings;
15. effects of a Great Work start only after it is moved once, and do not follow it when it is traded, stolen or captured;
16. conditions such as "a district with at least N adjacency" are not kept up to date;
17. some bonuses (Work Ethic in HD, for example) do not come back when a pillaged district is repaired;
18. the tourism rate of an improvement (`ScalingFactor`) is always 100%, whatever the data says;
19. with a governor that lets you buy districts with faith, a pillaged district is for sale too: the faith is taken and nothing is repaired;
20. percentages for production fall short: +15% gives about 14.8%, and less each time the bonus is lost and regained;
21. other percentages, such as city growth, Great Person points and influence, have the same problem;
22. power plants supply power once per turn, so a city that needs more during the turn stays dark until the next one;
23. when several sources give the same effect, losing one can end the others too, or the effect stays after all of them are gone.

A GameCore plugin for [Civ6DllLoader](https://github.com/sociometry/Civ6DllLoader); the loader is included.

Version 1.5.0. Steam Workshop: <https://steamcommunity.com/sharedfiles/filedetails/?id=3858639574>

## What it does

### Tourism overflow

Every turn the game takes your tourism times (100% + the bonuses toward a civilization) as your tourism toward it, and adds that to your lifetime tourism toward it, which turns into tourists from it. The bonuses include open borders, trade routes, monopolies and so on. In the base game this step overflows: once the result passes about **83,886**, it becomes a large negative number, the tourism toward that civilization shows as negative, lifetime tourism goes down every turn and tourists drop.

The higher the bonus, the sooner it happens: with +50% it starts at about 55,900 tourism, with +100% at about 41,900. So a typical report reads "after open borders or a trade route with a civilization, my tourism toward it turned negative; with less tourism it is fine again".

With this mod the step is computed correctly up to about 8.38 million per turn. Where nothing overflowed, the result is exactly the base game's. INI key: `TourismOverflow`.

### Great Person point overflow

The same kind of problem as the tourism overflow, INI key `GreatPersonOverflow`:

- Each turn a city makes its base points times (100% + the city's bonuses). Once the result for one class passes about **83,886**, it becomes negative and is taken off the collected points, down to 0. It is now computed correctly up to about 8.38 million per turn.
- When the collected points for one class pass about 8.38 million, the base game resets them to 0. They now stay at the limit and grow again after some are spent.

Where nothing overflowed, the result is exactly the base game's.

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

### Great People and specialists

| Problem | Base game | With this mod | INI key |
|---|---|---|---|
| Price of Great People | From 1,000,000 the game hides the button. With a discount high prices are wrong; above about 8.39 million both the check of the treasury and the payment overflow: you can buy without the gold and end up with more of it, and so can the AI | Prices are right. The button stays above 1,000,000 and is greyed out when the game says no. A treasury holds at most about 8.39 million, so dearer people cannot be bought | `PatronageCost` |
| Great Person points of specialists | An automatic specialist counts once, one locked by hand twice; when only part of a district is locked, the other slots get too few specialists | Each specialist counts once and takes one slot, however it was placed | `SpecialistCount` |

- The specialist fix only touches Great Person points: city yields are the same in the base game with or without the lock, only the points were doubled. The extra points from locking specialists go away.
- For Harmony in Diversity (HD), only its test version is adapted so far. The Workshop version of HD lists half the points per specialist: set `SpecialistCount` to 0 with it, or specialists give too few points.
- The buttons come from one added UI file, `UI/GreatPeoplePopup_PlotFix.lua`, which the game's own Great People screen loads by itself. It does nothing when the plugin is not active or this fix is off.

### Cities, districts and Great Works

| Problem | Base game | With this mod | INI key |
|---|---|---|---|
| Building bonuses of cities that change hands | After a city is captured, traded or flips, "+yield for this building" and "+percent for the buildings of this district" use the old owner's list and the new owner's bonuses are lost; when such a bonus ends it is taken off anyway, and a building's yield can drop to 0 | The new owner's bonuses apply, and ending one takes off exactly what it gave | `CapturedCity` |
| Bonuses of the same kind | When several sources give the same yield to one type of Great Work, only the first counts, and one of them ending ends them all; "this district's adjacency also gives another yield" counts only once too | Every source counts, and one ending takes off one | `EffectStacking` |
| Improved resources of a city | Conditions such as "the city has this improved resource" only look at the 3 rings around the city | All tiles of the city, up to `MaxRing` | `FarResource` |
| Effects of Great Works | Some Great Works carry effects of their own (Han Feizi in HD, for example). They do not work when a Great Person creates the work, only after it is moved once; after a trade, a theft, the loss of the building or of the city they stay behind or vanish | They start when the work is in a slot, end when it leaves, and follow it. What is missing or left over in an old save is put right at the start of your next turn | `GreatWorkEffects` |
| High adjacency conditions | Conditions such as "a Campus with at least N adjacency" are checked only when a district is completed or removed; later changes by spies, governors, Great People or corporations are missed | Checked again at once when a bonus from spies, governors and so on changes or the district is pillaged or repaired, and for everything else (features, neighbouring districts) at the start of each turn. When the condition fails, the bonus ends too | `AdjacencyRefresh` |
| Pillaged districts | Effects that other sources put on a district (Work Ethic's production on Holy Sites in HD, for example; Work Ethic in the base game is not affected) are gone after it is pillaged and repaired | They come back with the repair | `PillagedDistrict` |
| Tourism rate of improvements | `ScalingFactor` in the table `Improvement_Tourism` is only read by the AI's planning; the rule always uses 100% | The value is used and added to the city's tourism bonuses; 0 means no tourism, no value means 100 | `TourismScaling` |
| Buying pillaged districts with faith | With a governor that lets you buy districts with faith, a finished but pillaged district is for sale too: the full price is taken and the district stays pillaged. For gold it is not for sale | Not for sale for faith either; repair it with production. Districts that are not placed or not finished yet can be bought with faith as before | `PillagedPurchase` |

- More bonuses add up, so numbers get higher than in the base game; Harmony in Diversity (HD) has quite a few such combinations. Set `EffectStacking` to 0 if you do not want that.
- Some mods can put several copies of one Great Work into a city: then each copy's effects count, and one that leaves takes only its own away.
- One case of pillaged districts is not fixed: effects that Great People such as Newton leave directly on a district are still lost.
- Gaul's mines have a rate of 0 in the base game's data, so mines with culture no longer give tourism after Flight.
- Extra Great Work slots given by the old or new owner of a captured city are handled as in the base game; that is not fixed.

### Percentages

The base game stores percentages in steps of 1/256 and always rounds down, once when a bonus starts and once more when it ends. So +15% is only about 14.8%, several bonuses together miss more, and each time a bonus is lost and regained a little more disappears: swapping a +15% policy in and out a few dozen times costs more than ten points. Now they count as written:

| What | INI key |
|---|---|
| Production bonuses for units, buildings, districts, wonders and projects, and the turns shown for them | `ProductionPrecision` |
| City growth, Great Person points, the discount for recruiting Great People, influence, culture and tourism from allies, yields per citizen, the discount for corps and armies, trade routes | `PercentPrecision` |

- What the percentages in an old save have already lost comes back when the save is loaded.
- Percentages with a half (7.5%, for example) count as written; the base game drops the decimals and uses 7%. Other decimals (7.3%) count as written for four kinds only: city yields, yields of a district's buildings, Great Person points and the discount for recruiting Great People. Elsewhere they are still dropped.
- Decimals do not count, as in the base game, for effects that are permanent or happen once, amounts that change with difficulty or game speed, percentages in the governments table, and culture and tourism shared between allies. In a game already running, an effect a mod later changes from 7 to 7.5 stays at 7.
- Trade routes: the base game also applies percentages for international routes to what a domestic route gives its destination; now they apply to international routes only. The screen for choosing a route does not show percentages for the origin or destination (Letters of Marque's -50%, for example), as in the base game; the yields you get are right. Fractions such as +0.3 per follower are still about 1% short.
- Whole percentages on city yields such as science, culture and gold are exact in the base game already; those with a half belong to `PercentPrecision`.
- The combat damage formula has a very small rounding error too; it is not changed.

### Power

In the base game, power plants hand out power once, at the start of your turn. When you start a project that needs power (a laser station, for example) or finish such a building, the city goes dark until the next turn. Science, culture and light years are counted before the power arrives, so that turn's bonus is lost as well. Now more power comes as soon as it is needed; fuel is taken for what is really used and never twice. INI key `PowerRefresh`.

- When there really is not enough fuel, the city still goes dark. Bonuses that need power used to stay for one more turn in that case; now they end the same turn.
- More cities have power, so fuel use and CO2 can be higher than before.

### Same effect from several sources

Some effects are switches, such as "can buy districts" or "can move after a promotion". The base game does not count their sources: losing one turns the effect off for all. Others do the opposite and stay after every source is gone, or even pile up, for example when a mod takes an ability with a flanking bonus away from a unit. Now losing one source leaves the others working, and after the last one the effect ends. INI key `SharedEffects`.

- Yields from delegations and embassies add up when there are several sources.
- Most of the effects an old save has already lost come back at the start of the first turn after loading it.
- Bonuses that used to stay for good now end as they should, so some numbers are lower than before.

## Install

1. Either:
   - subscribe on the Steam Workshop (link at the top of this page);
   - or download `PlotFix-1.5.0.zip` from [Releases](https://github.com/bingyang1132/civ6-outer-tiles-bug-fix/releases) and extract the `PlotFix` folder into the game's Mods folder (`Documents\My Games\Sid Meier's Civilization VI\Mods\`). The result must be `Mods\PlotFix\PlotFix.modinfo`. With an extra folder level (for example `Mods\PlotFix-<version>\PlotFix\`) the loader does not find the plugin: the mod can be enabled but has no effect.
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
| `GreatPersonOverflow` | `1` | Great Person point overflow fix; `0` turns it off |
| `OwnerChange` | `1` | Effects for tiles handed straight to a city; `0` turns it off |
| `PlotRefresh` | `1` | Effects follow resource, terrain and feature changes; `0` turns it off |
| `AnnexSingle` | `1` | Effects of a bought improvement count once; `0` turns it off |
| `ResourceCount` | `1` | Your resource amount follows changes under an improvement; `0` turns it off |
| `Monopoly` | `1` | Monopolies are judged by the real number of copies on the map; `0` turns it off |
| `PatronageCost` | `1` | Price of Great People; `0` turns it off |
| `SpecialistCount` | `1` | Each specialist counts once for Great Person points; `0` turns it off |
| `CapturedCity` | `1` | Building bonuses of cities that change hands; `0` turns it off |
| `EffectStacking` | `1` | Bonuses of the same kind add up; `0` turns it off |
| `FarResource` | `1` | Improved resource conditions look at all tiles of a city; `0` turns it off |
| `GreatWorkEffects` | `1` | Effects of Great Works follow the work; `0` turns it off |
| `AdjacencyRefresh` | `1` | High adjacency conditions stay up to date; `0` turns it off |
| `PillagedDistrict` | `1` | Bonuses come back when a district is repaired; `0` turns it off |
| `TourismScaling` | `1` | The tourism rate of improvements is used; `0` turns it off |
| `PillagedPurchase` | `1` | Pillaged districts cannot be bought with faith; `0` turns it off |
| `ProductionPrecision` | `1` | Production percentages count as written; `0` turns it off |
| `PercentPrecision` | `1` | Other percentages (growth, Great Person points and more) count as written; `0` turns it off |
| `PowerRefresh` | `1` | Power follows the demand within the turn; `0` turns it off |
| `SharedEffects` | `1` | Sources of the same effect do not end each other; `0` turns it off |
| `MaxRing` | `8` | Outermost ring checked (4-15); usually leave it |

Save the file and restart the game. Without the file the defaults apply. A Workshop update of this mod overwrites this file; change it again after an update.

## Compatibility and notes

- The two far-tile fixes change the numbers slightly: far tiles give more tourism and their appeal changes. Turn off either fix in the INI if you do not want it. The two overflow fixes differ from the base game only where the base game gets it wrong (a negative value or a reset to 0).
- The tile fixes do not go over the whole map when an old save is loaded: a tile that already misses effects gets them the next time it changes (resource, terrain, feature or owner). A resource amount that is already wrong is not corrected. Cities that changed hands before this mod was there keep their wrong building bonuses; bonuses lost to an earlier pillaging come back at the next repair of that district. A monopoly that should not exist ends on the next turn.
- One more limit is not fixed in this version: lifetime tourism toward a single civilization also overflows at about 8.38 million. This comes from reading the game code and has not been seen in a game yet; at 80,000 per turn it takes about 100 turns to reach.
- Requires Gathering Storm. Current game version only; after a game update the plugin notices the version mismatch, switches itself off and writes one log line, and the game runs as in the base game.
- Replaces no UI files (it adds one for the Great People screen) and changes no rule data (it only adds a few marker rows to `GlobalParameters` for other mods to read), so it does not conflict with mods such as Harmony in Diversity (HD).
- DLL mods that use Civ6DllLoader are compatible in principle. With the [c6se Plugin Bridge](https://steamcommunity.com/sharedfiles/filedetails/?id=3858593430), a number of c6se DLL mods work alongside this one too. Other DLL mods that do not use Civ6DllLoader are not guaranteed to be compatible: they may work, misbehave or crash; if so, disable this mod or the other one.
- Saves do not depend on this mod: turn it on or off at any time.
- Not tested in multiplayer; single player is recommended. If you play multiplayer anyway, everyone needs the same version and the same INI settings.
- If something goes wrong, please report it in the Workshop comments or in this repository's Issues, ideally with logs.

Log: `%LOCALAPPDATA%\Firaxis Games\Sid Meier's Civilization VI\Logs\Civ6DllLoader_Loader.log`. When it works there are these lines:

```
[PlotFix] config read: Tourism=1 Appeal=1 TourismOverflow=1 OwnerChange=1 PlotRefresh=1 AnnexSingle=1 ResourceCount=1 Monopoly=1 GreatPersonOverflow=1 PatronageCost=1 SpecialistCount=1 CapturedCity=1 EffectStacking=1 FarResource=1 GreatWorkEffects=1 AdjacencyRefresh=1 PillagedDistrict=1 TourismScaling=1 PillagedPurchase=1 ProductionPrecision=1 PercentPrecision=1 PowerRefresh=1 SharedEffects=1 MaxRing=8
[PlotFix] 1.5.0 loaded: tourism fix ON, appeal fix ON, tourism overflow fix ON, ...
[PlotFix] tile owner fix ON, tile refresh fix ON, single improvement effect fix ON, resource count fix ON, monopoly fix ON, great person overflow fix ON, marker for other mods ON
[PlotFix] patronage cost fix ON, specialist count fix ON, captured city fix ON, effect stacking fix ON, far resource fix ON, great work effect fix ON, adjacency refresh fix ON, pillaged district fix ON, tourism scaling fix ON, pillaged purchase fix ON
[PlotFix] production precision fix ON
[PlotFix] power refresh fix ON, shared effects fix ON
[PlotFix] percent precision fix ON, repair of percentages in saves ON
```

`NOT installed` after one fix means that fix could not be set up on this game version (the others still work), with the reason in brackets or in a line before it; a `NOT hooking` line means the whole plugin is off, with the reason after it.

## For mod authors

While the plugin is active, the gameplay database table `GlobalParameters` has the rows below; UI Lua and gameplay Lua can both read them. Without this mod, on an unsupported game version, or when the player switched a fix off in the INI, the row does not exist and reads as `nil`.

| Name | Value | Meaning |
|---|---|---|
| `BASEGAMEFIX_VERSION` | `10500` | the plugin is loaded; the number is its version (1.5.0; 1.4.0 is `10400`). From `10500` on, percentages may have a half, such as 7.5 |
| `BASEGAMEFIX_PLOT_OWNER` | `1` | tiles handed over by `plot:SetOwner` or the World Builder's `SetPlotOwner` get every effect a bought tile gets |
| `BASEGAMEFIX_PLOT_REFRESH` | `1` | after a resource, terrain or feature change inside borders, effects follow at once |
| `BASEGAMEFIX_ANNEX_SINGLE` | `1` | an improvement on a tile you buy gives its effects once |
| `BASEGAMEFIX_RESOURCE_COUNT` | `1` | when `ResourceBuilder.SetResourceType` adds, swaps or removes a resource on a tile with an improvement, the owner's amount follows |
| `BASEGAMEFIX_MONOPOLY` | `1` | monopolies follow the real number of copies on the map, and a luxury with a single copy also obeys `MONOPOLY_REQUIRED_RESOURCE_CONTROL_PERCENTAGE`; above 100 there are no monopolies (since 1.2.1) |
| `BASEGAMEFIX_TOURISM_OVERFLOW` | `1` | high tourism toward one civilization no longer turns negative (since 1.2.1) |
| `BASEGAMEFIX_GREAT_PERSON_OVERFLOW` | `1` | many Great Person points in one city no longer turn negative, and the collected points stop at the limit instead of resetting (since 1.3.0) |
| `BASEGAMEFIX_PATRONAGE_COST` | `1` | prices of Great People no longer overflow; above 8,388,607 they cannot be bought (since 1.3.0, like all rows down to `PILLAGED_PURCHASE`) |
| `BASEGAMEFIX_SPECIALIST_COUNT` | `1` | specialists locked by hand count like automatic ones: the database value once |
| `BASEGAMEFIX_CAPTURED_CITY` | `1` | after a city changes hands, `EFFECT_ADJUST_BUILDING_YIELD_CHANGE` and `EFFECT_ADJUST_BUILDING_YIELD_MODIFIERS_FOR_DISTRICT` are the new owner's |
| `BASEGAMEFIX_EFFECT_STACKING` | `1` | `EFFECT_ADJUST_CITY_GREATWORK_YIELD` (`YieldChange`) and `EFFECT_ADJUST_DISTRICT_YIELD_BASED_ON_ADJACENCY_BONUS` add up |
| `BASEGAMEFIX_FAR_RESOURCE` | `1` | `REQUIREMENT_CITY_HAS_RESOURCE_TYPE_IMPROVED` and its player version look at all tiles of a city |
| `BASEGAMEFIX_GREAT_WORK_EFFECTS` | `1` | `GreatWorkModifiers` start when the work enters a slot and end when it leaves; several works of one type in a city count that many times |
| `BASEGAMEFIX_ADJACENCY_REFRESH` | `1` | `REQUIREMENT_CITY_HAS_HIGH_ADJACENCY_DISTRICT` stays up to date |
| `BASEGAMEFIX_PILLAGED_DISTRICT` | `1` | what `EFFECT_ATTACH_MODIFIER` put on a district comes back with the repair (except one-time and permanent effects and those that cannot be taken back) |
| `BASEGAMEFIX_TOURISM_SCALING` | `1` | `Improvement_Tourism.ScalingFactor` is used; 0 means 0 |
| `BASEGAMEFIX_PILLAGED_PURCHASE` | `1` | governors with `EFFECT_ADJUST_CAN_FAITH_PURCHASE_DISTRICTS` no longer sell pillaged districts |
| `BASEGAMEFIX_PRODUCTION_PRECISION` | `1` | production percentages count as entered and no longer shrink when they come and go (since 1.4.0, like the next three) |
| `BASEGAMEFIX_PERCENT_PRECISION` | `1` | percentages for growth, Great Person points, recruiting discounts, influence, allies, yields per citizen and corps discounts count as entered |
| `BASEGAMEFIX_POWER_REFRESH` | `1` | after demand or supply changes, "city is powered" conditions update in the same turn |
| `BASEGAMEFIX_SHARED_EFFECTS` | `1` | when several sources give the same on/off effect, losing one leaves the others; nothing stays after the last |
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
