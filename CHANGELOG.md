# 更新记录 / Changelog

## 1.5.0（2026-12-31）

- 带半的百分比（例如 7.5%）照写的数算，原版会去掉小数，当成 7%。生产力加成归 `ProductionPrecision`，其余归 `PercentPrecision`。和而不同（HD）里基尔瓦的 7.5% 食物和生产力因此生效。
- 贸易路线的百分比加成按标注的数值算，10% 就是 10%（原版约 9.8%），几个加成一起时不再逐次取整。归 `PercentPrecision`。
- 只针对国际贸易路线的百分比加成，不再算到国内路线给目的地的产出上。
- 给模组作者：`BASEGAMEFIX_VERSION` 到 `10500` 起，百分比可以填带半的数，细节见 README。

- Percentages with a half (7.5%, for example) count as written; the base game drops the decimals and uses 7%. `ProductionPrecision` covers production bonuses, `PercentPrecision` the others. In Harmony in Diversity (HD) this makes Kilwa's 7.5% food and production work.
- Percentages on trade routes count as written: 10% is 10% (about 9.8% in the base game), and several of them are no longer rounded one by one. This belongs to `PercentPrecision`.
- A percentage for international trade routes no longer applies to what a domestic route gives its destination.
- For mod authors: from `BASEGAMEFIX_VERSION` `10500` on, percentages may have a half; see the README for details.

## 1.4.0（2026-12-30）

新增四项修复，各有开关，默认开；原有的十九项没有变化。

- `ProductionPrecision`：生产力的百分比加成按标注的数值算。原版 +15% 只有约 14.8%，反复得到和失去还会越少越多。界面显示的剩余回合数同步更正。
- `PercentPrecision`：城市增长、伟人点数、招募折扣、影响力、盟友带来的文化和旅游、每位市民的产出、军团和舰队的折扣，也按标注的数值算。
- 读档时，旧存档里已经少掉的百分比会补回来。
- `PowerRefresh`：用电增加时电厂马上补电，同一回合开始多个激光站之类的项目不再白跑。燃料真的不够时，需要电力的加成当回合就停，原版会多留一回合。
- `SharedEffects`：几个来源给同样的效果时，失去一个不再影响其余的；全部失去后也不再残留。领袖、文明和伟人给的侧翼加成本来就不会失去，不受影响。使团和使馆的多个产出来源会相加。旧存档里丢掉的效果，在读档后的第一个回合开始时补回大部分。
- 联机时，所有玩家的版本和设置要相同。
- 给模组作者：每项都有 `GlobalParameters` 标记，见 README。

Four new fixes, each with its own switch, on by default; the nineteen earlier ones are unchanged.

- `ProductionPrecision`: production percentages count as written. In the base game +15% gives about 14.8%, and less each time it is lost and regained. The turns shown are corrected too.
- `PercentPrecision`: city growth, Great Person points, recruiting discounts, influence, culture and tourism from allies, yields per citizen and the discount for corps and armies count as written as well.
- Loading an old save brings back what its percentages have lost.
- `PowerRefresh`: plants supply more power as soon as it is needed, so several projects such as laser stations started in one turn all count. When there really is no fuel, bonuses that need power end the same turn; the base game kept them for one more.
- `SharedEffects`: when several sources give the same effect, losing one no longer ends the others, and nothing stays after the last one. Flanking bonuses from leaders, civilizations and Great People never end in the first place and are not affected. Several sources of yields from delegations and embassies add up. Most effects an old save has lost come back at the start of the first turn after loading it.
- In multiplayer everyone needs the same version and settings.
- For mod authors: each fix has a `GlobalParameters` marker, see the README.

## 1.3.0（2026-12-29）

新增十一项修复，各有开关，默认开；原有的八项没有变化。

- `GreatPersonOverflow`：单座城某一类伟人点算上加成后每回合超过约 83,886 时，原版会算成负数，累计的点数被扣光；累计超过约 838 万时会清零。现在前者照常计算，后者停在上限。
- `PatronageCost`：伟人价格到 100 万时购买按钮不再消失；超过约 839 万时价格不再溢出（原版买了反而加钱）。为此新增一个界面文件，不替换任何界面文件。
- `SpecialistCount`：手动锁定的专家和自动分配的一样，只算一份伟人点、占一个槽位（原版算两份）。城市产出不变，但原来靠锁专家多拿的伟人点会消失。和而不同（HD）目前只有测试版已适配；HD 工坊版把专家的数值填成一半，请把这一项设为 `0`，否则专家的伟人点偏低。
- `CapturedCity`：占领或交易来的城市，建筑按新主人的加成算，加成结束时不再多扣。安装之前已经易主的城市不会更正。
- `EffectStacking`：几个来源给同一种巨作加同一种产出，或让同一区域的相邻加成也提供同一种产出时，全部生效。
- `FarResource`：“城市拥有某种已改良资源”的条件看本城的全部地块，不再只看 3 环。
- `GreatWorkEffects`：巨作自带的效果放进槽位就生效，交易、被盗、城市易主后跟着巨作走；旧存档在下个回合开始时改对。
- `AdjacencyRefresh`：“区域相邻加成达到某值”的条件及时更新。
- `PillagedDistrict`：区域被劫掠再修复后，丢失的加成（例如 HD 的职业道德）一起恢复。伟人直接留在区域上的效果仍会丢失。
- `TourismScaling`：`Improvement_Tourism` 的 `ScalingFactor` 生效，0 就是没有旅游。
- `PillagedPurchase`：总督允许用信仰买区域时，被劫掠的区域不再出售（原版扣了信仰，区域没修好）。
- 给模组作者：每项都有 `GlobalParameters` 标记，见 README。

Eleven new fixes, each with its own switch, on by default; the eight earlier ones are unchanged.

- `GreatPersonOverflow`: above about 83,886 points per turn for one class in one city, after bonuses, the base game turned the value negative and the collected points were lost; above about 8.38 million collected points it reset them to 0. The first is now computed correctly and the second stops at the limit.
- `PatronageCost`: the button for buying a Great Person no longer disappears at 1,000,000, and above about 8.39 million the price no longer overflows (in the base game buying then pays you). This adds one UI file and replaces none.
- `SpecialistCount`: a specialist locked by hand counts once for Great Person points and takes one slot, like an automatic one (it counted twice). City yields do not change, but the extra points from locking go away. For Harmony in Diversity (HD), only its test version is adapted so far; the Workshop version lists half the points per specialist, so set this key to `0` with it, or specialists give too few points.
- `CapturedCity`: buildings in a captured or traded city get the new owner's bonuses, and a bonus that ends no longer takes off too much. Cities that changed hands before are not corrected.
- `EffectStacking`: several sources for the same yield of one type of Great Work, or for "this district's adjacency also gives" the same yield, all count.
- `FarResource`: "the city has an improved resource" conditions look at all tiles of the city instead of 3 rings.
- `GreatWorkEffects`: effects of a Great Work start when it is in a slot and follow it through trades, thefts and captures; old saves are put right at the start of the next turn.
- `AdjacencyRefresh`: "a district with at least N adjacency" stays up to date.
- `PillagedDistrict`: lost bonuses (Work Ethic in HD, for example) come back when a pillaged district is repaired. Effects Great People left directly on a district are still lost.
- `TourismScaling`: `ScalingFactor` in `Improvement_Tourism` is used, 0 means no tourism.
- `PillagedPurchase`: with a governor that lets you buy districts with faith, a pillaged district is no longer for sale (the base game took the faith and repaired nothing).
- For mod authors: each fix has a `GlobalParameters` marker, see the README.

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
