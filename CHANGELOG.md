# 更新记录 / Changelog

## 1.2.1（2026-12-28）

- 新增垄断判定修复（行业与公司模式，INI 新键 `Monopoly`，默认 `1`）：局中新增或消失的奢侈品马上计入地图总数，不用等读档；地图上只有 1 份的奢侈品也按所需的百分比判断，把百分比设到 100 以上的模组能真正关掉垄断。
- 给模组作者：日志里逐个列出 `GlobalParameters` 标记的名字和值；垄断、旅游溢出、远处旅游、远处魅力四项修复也有标记（`BASEGAMEFIX_MONOPOLY`、`BASEGAMEFIX_TOURISM_OVERFLOW`、`BASEGAMEFIX_FAR_TOURISM`、`BASEGAMEFIX_FAR_APPEAL`）。原有的七项修复没有变化。
- New monopoly fix (Monopolies and Corporations mode, new INI key `Monopoly`, default `1`): luxuries added or removed during a game count toward the map total at once instead of after a reload, and a luxury with a single copy also follows the required percentage, so mods that set it above 100 really switch monopolies off.
- For mod authors: the log lists the name and value of every `GlobalParameters` marker; the monopoly, tourism overflow, far tourism and far appeal fixes have markers too (`BASEGAMEFIX_MONOPOLY`, `BASEGAMEFIX_TOURISM_OVERFLOW`, `BASEGAMEFIX_FAR_TOURISM`, `BASEGAMEFIX_FAR_APPEAL`). The seven earlier fixes are unchanged.

## 1.2.0（2026-12-24）

- 改名：原版bug修复 / Base Game Bug Fixes（原名 文胜相关bug修复 / Culture Victory Bug Fixes）。模组 id、文件夹名 `PlotFix`、`PlotFix.ini` 和原有的键都不变，直接更新即可。
- 新增四项地块修复，各有开关，默认开：直接给城市的地块（Cheat Map Editor、世界生成器等）吃到和买来的地块一样的加成（`OwnerChange`）；境内的资源、地形、地貌变化后，加成马上跟着变（`PlotRefresh`）；买下带改良的地块，改良的效果只算一份（`AnnexSingle`）；在已有改良的地块上放、换、拿走资源，拥有的资源数量跟着变（`ResourceCount`）。
- 其他模组可以在 Lua 里查到这些修复有没有生效，见 README 的“给模组作者”。
- 旅游和魅力的三项修复不变。
- Renamed: Base Game Bug Fixes / 原版bug修复 (formerly Culture Victory Bug Fixes / 文胜相关bug修复). The mod id, the `PlotFix` folder, `PlotFix.ini` and its existing keys stay the same: just update.
- Four new tile fixes, each with its own switch, on by default: tiles handed straight to a city (Cheat Map Editor, World Builder and so on) get the same effects as bought ones (`OwnerChange`); effects follow resource, terrain and feature changes inside borders at once (`PlotRefresh`); an improvement on a tile you buy gives its effects once (`AnnexSingle`); when a resource is added, swapped or removed on a tile that already has an improvement, the amount you own follows (`ResourceCount`).
- Other mods can check from Lua whether these fixes are active, see "For mod authors" in the README.
- The three tourism and appeal fixes are unchanged.

## 1.1.0（2026-12-21）

- 改名：文胜相关bug修复 / Culture Victory Bug Fixes（原名 远郊地块bug修复 / Outer Tiles Bug Fix）。模组 id、文件夹名 `PlotFix`、`PlotFix.ini` 和其中原有的键都不变，已订阅的直接更新即可（和以前一样，创意工坊更新会覆盖 INI，改过的要重新改一次）。
- 新增旅游溢出修复：对某个文明的每回合旅游业绩算上加成（开放边界、贸易路线等）超过约 83,886 时，原版会算成很大的负数，累计旅游业绩倒退、游客减少。现在照常计算，到每回合约 838 万才会再溢出；没有溢出时结果和原版完全一样。INI 新键 `TourismOverflow`（默认 `1`；旧 INI 里没有这个键时按开处理）。
- 远处地块的旅游和魅力两项修复不变。
- Renamed: Culture Victory Bug Fixes / 文胜相关bug修复 (formerly Outer Tiles Bug Fix / 远郊地块bug修复). The mod id, the `PlotFix` folder, `PlotFix.ini` and its existing keys stay the same: subscribers just get the update (as before, a Workshop update overwrites the INI; change it again if you had edited it).
- New tourism overflow fix: once the tourism toward one civilization passes about 83,886 per turn after bonuses (open borders, trade routes and so on), the base game turns it into a large negative number, so lifetime tourism goes down and tourists drop. It is now computed correctly up to about 8.38 million per turn; where nothing overflowed the result is exactly the base game's. New INI key `TourismOverflow` (default `1`; an older INI without the key leaves the fix on).
- The far-tile tourism and appeal fixes are unchanged.

## 1.0.0（2026-12-18）

- 第一个正式版。功能和 0.1.0 测试版相同，没有改动。
- 游戏内测过：工作范围外、属于本城的地块上的改良旅游照常计入，并每回合累计成对各文明的游客；远处地块的魅力随城市的魅力加成更新。
- 加入公开源码仓库和 GitHub Releases 下载。
- First full release. Same features as the 0.1.0 test release, unchanged.
- Tested in game: tourism from improvements on tiles a city owns beyond its work range is counted and accumulates into tourists from every civilization each turn; the appeal of far tiles updates with the city's appeal bonuses.
- Public source repository and GitHub Releases download added.

## 0.1.0（测试版 / test release）

- 第一版。城市工作范围之外、属于本城的地块：改良和地貌的旅游业绩照常计入；魅力随城市的魅力加成更新。两项修复可以在 INI 里分别关掉。
- First release. Tiles a city owns beyond its work range: tourism from improvements and features is counted, and appeal updates with the city's appeal bonuses. Each fix can be switched off in the INI.
