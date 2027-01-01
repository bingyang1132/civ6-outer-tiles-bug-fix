# 原版bug修复

[English](README.en.md)

《文明 VI：风云变幻》模组，修复原版引擎里的一批bug（原名 文胜相关bug修复，更早叫 远郊地块bug修复）：

1. 对某个文明的每回合旅游业绩很高时（算上加成约 83,886 以上），原版会把它算成负数，游客不增反减；
2. 单座城的某类伟人点很高时（算上加成每回合约 83,886 以上），原版同样会算成负数，累计的点数跟着被扣光；
3. 城市工作范围之外、但属于本城的地块，改良的旅游业绩不算、带不来游客；
4. 这些远处地块的魅力不跟着城市的魅力加成更新；
5. 用模组或世界生成器直接给城市的地块，吃不到该有的加成；
6. 境内地块的资源、地形、地貌变了，加成不跟着变；
7. 买下一块带改良的地，改良的效果算两份；
8. 模组在已有改良的地块上放资源，不算你拥有，奢侈品也不给宜居度；之后拆掉改良，数量还会变成 -1；
9. 行业与公司模式里，局中新增或消失的奢侈品，要等读档才计入垄断判定；
10. 买伟人的价格到 100 万，按钮就消失；超过约 839 万，买了不扣钱反而加钱；
11. 手动锁定的专家给两份伟人点；
12. 占领或交易来的城市，吃不到新主人给建筑的加成，产出还可能被扣成 0；
13. 几个来源给同一种加成时，巨作加产和“相邻加成也提供”只有第一个生效；
14. “城市拥有某种已改良资源”的条件只看 3 环以内；
15. 巨作自带的效果要移动一次巨作才生效，交易、被盗、城市易主后不跟着走；
16. “区域相邻加成达到某值”的条件不及时更新；
17. 区域被劫掠再修复后，部分加成（例如 HD 的职业道德）找不回来；
18. 改良的旅游转化率（`ScalingFactor`）填多少都按 100% 算；
19. 总督允许用信仰买区域时，被劫掠的区域也能“买”，信仰扣了，区域没修好；
20. 生产力加成的百分比算少了，+15% 只有约 14.8%，反复得到和失去还会越少越多；
21. 城市增长、伟人点、影响力等其他百分比也有同样的问题；
22. 电厂每回合只供电一次，回合中用电增加，城市就缺电到下一回合；
23. 几个来源给同样的效果时，失去一个，其余的也可能一起失效，或者全部失去后仍残留。

基于 [Civ6DllLoader](https://github.com/sociometry/Civ6DllLoader) 的 GameCore 插件，加载器已随附。

版本 1.5.0。创意工坊：<https://steamcommunity.com/sharedfiles/filedetails/?id=3858639574>

## 效果

### 旅游溢出

游戏每回合按“你的旅游业绩 ×（100% + 对这个文明的各项加成）”算出你对它的旅游业绩，再累计起来，换成来自它的游客。加成包括开放边界、贸易路线、垄断等。原版这一步的计算在中间溢出：算上加成后超过约 **83,886**，结果就变成一个很大的负数，对这个文明的旅游业绩显示为负，累计旅游业绩每回合倒退，游客跟着减少。

加成越高，越早碰到：加成 +50% 时，约 55,900 的旅游业绩就会出问题；+100% 时约 41,900。所以常见的情形是“旅游业绩到了某个数，和某个文明开边或通商之后对它的旅游变负，旅游降下来又正常”。

装了本模组，这一步照常计算，要到每回合约 838 万才会再出问题。没有溢出时，算出来的数和原版完全一样。INI 键：`TourismOverflow`。

### 伟人点溢出

和旅游溢出是同一类问题，INI 键 `GreatPersonOverflow`：

- 每座城每回合的伟人点按“基础点数 ×（100% + 本城加成）”计算，算上加成后，某一类超过约 **83,886** 就变成负数，累计的点数被扣掉，最低扣到 0。现在照常计算，到每回合约 838 万才会再出问题。
- 某一类累计的伟人点超过约 838 万时，原版会直接清零。现在停在上限，不再增加，花掉后继续累计。

没有溢出时，算出来的数和原版完全一样。

### 远处地块

城市能拥有工作范围之外的地块：原版工作范围是 3 环，文化边界最远长到 5 环；和而不同（HD）的边界最远 8 环。文化胜利的打法通常只有 4–5 座城，每座城的文化边界会扩出很多环，所以这些远处地块的旅游和魅力影响很明显。原版里这些远处地块有两个问题：

| 问题 | 原版 | 装了本模组 | INI 键 |
|---|---|---|---|
| 旅游（原版第 4 环起） | 工作范围之外的地块上的改良（海滨度假区、滑雪场、巨石像、长城、高尔夫球场等）和地貌不计入旅游业绩，也就带不来游客 | 和近处一样照常计入，每回合累计成游客 | `Tourism` |
| 魅力（原版第 5 环起） | 城市的魅力加成（埃菲尔铁塔、伟人等）只刷新到工作范围外一环（原版第 4 环），再往外的地块魅力停在旧值，只有地块本身或相邻格有变化（建区域、放改良等）时才更新一次 | 和近处一样随城市的加成更新 | `Appeal` |

- 国家公园、区域、奇观、巨作的旅游本来就不受影响，本模组不改它们。
- 不属于任何城市的地块不在修复范围内：它们本来就不吃城市的加成。

### 地块加成

模组、作弊面板、事件或世界生成器改动地块时，原版常常不更新它吃到的加成。现在四种情形都和正常玩出来的一样：

| 问题 | 原版 | 装了本模组 | INI 键 |
|---|---|---|---|
| 直接给城市的地块 | 用 Cheat Map Editor 之类的模组扩出来的地块，吃不到按地块算的加成（例如“有资源的矿山 +金币”这类政策、建筑、文明能力） | 和花钱买的地块一样；换城市、换主人、取消归属也都跟着变 | `OwnerChange` |
| 境内变化的资源、地形、地貌 | 地块已经属于你时再长出或放上资源、改地形、种树，部分加成不来；变没了，加成却还在 | 马上按地块现在的样子算 | `PlotRefresh` |
| 买下带改良的地块 | 地上原本有别人的或无主的改良，买下后它的效果算两份 | 只算一份 | `AnnexSingle` |
| 改良下面后来才有的资源 | 模组在已有改良的地块上放资源，不算你拥有，奢侈品也不给宜居度；之后拆掉改良，数量还会变成 -1。把资源拿走或换掉，数量也不变 | 放上就算、拿走就减，拆改良后回到原来的数 | `ResourceCount` |

正常移民、买地、造改良时，结果和原版一样。

### 垄断判定

只和行业与公司模式有关。两处问题一起修，INI 键 `Monopoly`：

- 原版只在开局和读档时统计地图上每种奢侈品有几份。局中新增或消失的不算，所以同一个局面，读档前后可能一个有垄断、一个没有。现在随时按地图上实际的份数算。
- 地图上只有 1 份的奢侈品，原版不看垄断所需的百分比，拿到就算垄断。现在同样按百分比算。原版要求 60%，结果不变；有的模组把它设到 100% 以上来关掉垄断，现在能真正关掉。

### 伟人和专家

| 问题 | 原版 | 装了本模组 | INI 键 |
|---|---|---|---|
| 伟人的购买价格 | 价格到 100 万，界面不再显示购买按钮。带折扣时价格会算错；价格超过约 839 万时，国库检查和扣款都溢出，没钱也能买，买完国库反而变多，AI 也会碰到 | 价格算对。100 万以上的按钮照常显示，引擎不让买时是灰的。国库最多只能存约 839 万，所以更贵的伟人买不了 | `PatronageCost` |
| 专家的伟人点 | 自动分配的专家算一份，手动锁定的算两份；一个区域只锁一部分时，剩下的槽位会少派专家 | 不管怎么放进去的，每个专家都算一份、占一个槽位 | `SpecialistCount` |

- 专家那一项只影响伟人点：城市的产出在原版里锁不锁都一样，算两份的只有伟人点。原来靠锁专家多拿的那份伟人点会消失。
- 和而不同（HD）目前只有测试版适配了这一项。HD 工坊版把专家的伟人点填成一半，请把 `SpecialistCount` 设为 0，否则专家的伟人点偏低。
- 伟人界面的按钮由一个新增的界面文件 `UI/GreatPeoplePopup_PlotFix.lua` 补上，游戏自带的伟人界面会自己加载它。插件没生效或这一项关掉时，它什么都不做。

### 城市、区域和巨作

| 问题 | 原版 | 装了本模组 | INI 键 |
|---|---|---|---|
| 易主城市的建筑加成 | 城市被占领、交易或叛变后，“某建筑 +产出”“某区域的建筑 +百分比”用的是旧主人的清单，新主人的丢了；这类加成结束时又照样扣一遍，建筑产出可能变成 0 | 按新主人的加成算，结束时正好扣回 | `CapturedCity` |
| 同类加成的叠加 | 几个来源给同一种巨作加同一种产出，只算第一个，其中一个结束会全部没了；“这个区域的某种相邻加成也提供另一种产出”也只算一次 | 每个来源都算，结束一个只减一个 | `EffectStacking` |
| 城市拥有的改良资源 | “城市拥有某种已改良资源”这类条件只看城市周围 3 环 | 看属于这座城的所有地块，最远到 `MaxRing` | `FarResource` |
| 巨作自带的效果 | 有的巨作（例如 HD 的《韩非子》）自带加成。伟人刚创作出来时不生效，移动一次才有；交易、被盗、建筑被拆、城市易主后，效果留在原来的城市或直接消失 | 放进槽位就有，离开就没有，跟着巨作走。旧存档里缺的和多出来的，在你下个回合开始时改对 | `GreatWorkEffects` |
| 高相邻加成的条件 | “学院相邻加成至少 N”这类条件（例如 HD 的因地制宜）只在区域建成或拆除时检查，之后间谍、总督、伟人、公司改了相邻加成也不更新 | 间谍、总督等给的加成变了、区域被劫掠或修复时马上重新判断，其余变化（地貌、邻近区域）在每回合开始时判断。条件不再满足时，加成也会消失 | `AdjacencyRefresh` |
| 被劫掠的区域 | 其他来源加在区域上的效果（例如 HD 里职业道德给圣地的生产力；原版的职业道德不受影响），区域被劫掠再修复后就没了 | 修复区域时一起恢复 | `PillagedDistrict` |
| 改良的旅游转化率 | `Improvement_Tourism` 表的 `ScalingFactor` 只有 AI 做规划时会看，实际一律按 100% 算 | 按填的数算，和城市的旅游加成相加；填 0 就是没有旅游，不填就是 100 | `TourismScaling` |
| 用信仰买被劫掠的区域 | 总督允许用信仰买区域时，已建成但被劫掠的区域也在出售，按全价扣信仰，区域仍是被劫掠的状态；用金币则不能买 | 和金币一样不出售，要靠生产力修复。没放置的和没建完的区域照常可以用信仰买 | `PillagedPurchase` |

- 可叠加的加成变多了，数值会比原版高；和而不同（HD）里有不少这样的组合。不想要就把 `EffectStacking` 设为 0。
- 有的模组能让同一件巨作在一座城里有好几份，这时每一份的效果都算；离开一份，就少一份。
- 被劫掠的区域有一处没修：伟人（例如牛顿）直接留在区域上的效果，被劫掠后仍会丢失。
- 高卢的矿山在原版数据里的转化率是 0，因此有文化值的矿山在“飞行”之后不再产出旅游业绩。
- 占领城市时，新旧主人给的额外巨作槽位仍按原版处理，没有修。

### 百分比加成

原版把百分比存成 1/256 的整倍数，每次都向下取整，而且加上和去掉时各取整一次。所以 +15% 实际只有约 14.8%，几个加成一起时差得更多；同一个加成每得到、失去一次，还会再少一点。例如 +15% 的政策反复换上换下，几十次以后会少掉十几个百分点。现在都按标注的数值计算：

| 范围 | INI 键 |
|---|---|
| 单位、建筑、区域、奇观、项目的生产力加成，包括界面显示的剩余回合数 | `ProductionPrecision` |
| 城市增长、伟人点数、招募伟人的折扣、影响力、盟友带来的文化和旅游、每位市民的产出、组建军团和舰队的折扣、贸易路线 | `PercentPrecision` |

- 旧存档里已经少掉的百分比，读档时补回。
- 带半的百分比（例如 7.5%）照写的数算，原版会去掉小数，当成 7%。其他小数（例如 7.3%）只有四类照写的数算：城市产出、某区域的建筑的产出、伟人点数、招募伟人的折扣；其余仍去掉小数。
- 下面几种不认小数，仍按原版处理：永久或只生效一次的效果、随难度或游戏速度变化的数值、政体表里的百分比、盟友之间分享的文化和旅游。已经开局的存档里，模组后来把 7 改成 7.5 的效果仍是 7。
- 贸易路线：只针对国际路线的百分比，原版也会算到国内路线给目的地的产出上，现在只算国际路线。选择路线的界面不显示起点或目的地的百分比（例如私掠许可证的 -50%），原版就是这样，实际产出是对的。每位信徒 +0.3 这类小数仍会少约 1%。
- 科技、文化、金币等城市产出的百分比，整数的在原版里本来就是准的；带半的归 `PercentPrecision`。
- 战斗伤害的公式也有很小的取整误差，没有改动。

### 电力

原版的电厂每回合只在你的回合开始时分配一次电。回合中开始一个耗电的项目（例如激光站）、建成耗电的建筑，城市就变成缺电，要等下一回合才补上；而且科技、文化、光年进度在补电之前就结算，这一回合的加成也就没了。现在用电增加时马上补电，燃料按实际用量扣，不会重复扣。INI 键 `PowerRefresh`。

- 燃料真的不够时，城市仍然缺电。原版里需要电力的加成这时会多留一回合，现在当回合就停。
- 因为更多的城市有了电，燃料的消耗和碳排放可能比原来高。

### 多个来源的相同效果

有些效果是一个开关，例如“可以购买区域”“升级后仍可移动”。原版不记有几个来源：失去其中一个，效果就整个关掉；也有相反的，来源全部失去后，效果仍留着，甚至越加越多，例如模组把带侧翼加成的能力从单位上收回时。现在失去一个来源，其余的照常生效；全部失去后，效果正好结束。INI 键 `SharedEffects`。

- 使团和使馆的产出有几个来源时，现在会相加。
- 旧存档里已经丢掉的效果，在读档后的第一个回合开始时补回大部分。
- 原版里会一直残留的加成，现在会正常结束，所以有的数值会比原来低。

## 安装

1. 二选一：
   - 在创意工坊订阅（链接见本页开头）；
   - 或从 [Releases](https://github.com/bingyang1132/civ6-outer-tiles-bug-fix/releases) 下载 `PlotFix-1.5.0.zip`，把里面的 `PlotFix` 文件夹解压到游戏的 Mods 文件夹（`文档\My Games\Sid Meier's Civilization VI\Mods\`）。解压后应是 `Mods\PlotFix\PlotFix.modinfo`。如果多了一层文件夹（例如 `Mods\PlotFix-版本号\PlotFix\`），加载器找不到插件：模组能启用，但不生效。
2. 在游戏的“额外内容”里启用“原版bug修复”。
3. 开一局（新游戏或读档都行）。第一次会自动装好加载器 Civ6DllLoader 并提示重启游戏，重启一次即可，以后加载器会自动更新。主菜单右上角齿轮面板里的“启用游戏核心插件”要勾上。
4. 已经装过加载器的（主菜单右上角有齿轮按钮）：启用后完全退出游戏，再重新启动。

## 设置

用记事本打开模组文件夹里的 `Binaries\Win64\Plugins\GameCore\PlotFix.ini`：

| 键 | 默认 | 含义 |
|---|---|---|
| `Tourism` | `1` | 远处地块的旅游修复，`0` 关闭 |
| `Appeal` | `1` | 远处地块的魅力修复，`0` 关闭 |
| `TourismOverflow` | `1` | 旅游溢出修复，`0` 关闭 |
| `GreatPersonOverflow` | `1` | 伟人点溢出修复，`0` 关闭 |
| `OwnerChange` | `1` | 直接给城市的地块吃到加成，`0` 关闭 |
| `PlotRefresh` | `1` | 资源、地形、地貌变化后更新加成，`0` 关闭 |
| `AnnexSingle` | `1` | 买下的改良效果只算一份，`0` 关闭 |
| `ResourceCount` | `1` | 改良下面的资源变化时更新拥有数量，`0` 关闭 |
| `Monopoly` | `1` | 垄断按地图上实际的奢侈品份数判定，`0` 关闭 |
| `PatronageCost` | `1` | 伟人购买价格修复，`0` 关闭 |
| `SpecialistCount` | `1` | 每个专家只算一份伟人点，`0` 关闭 |
| `CapturedCity` | `1` | 易主城市的建筑加成修复，`0` 关闭 |
| `EffectStacking` | `1` | 同类加成可以叠加，`0` 关闭 |
| `FarResource` | `1` | 城市拥有改良资源的条件看全部地块，`0` 关闭 |
| `GreatWorkEffects` | `1` | 巨作自带的效果跟着巨作走，`0` 关闭 |
| `AdjacencyRefresh` | `1` | 高相邻加成的条件及时更新，`0` 关闭 |
| `PillagedDistrict` | `1` | 区域修复后恢复加成，`0` 关闭 |
| `TourismScaling` | `1` | 改良的旅游转化率生效，`0` 关闭 |
| `PillagedPurchase` | `1` | 被劫掠的区域不能用信仰买，`0` 关闭 |
| `ProductionPrecision` | `1` | 生产力加成按标注的百分比算，`0` 关闭 |
| `PercentPrecision` | `1` | 增长、伟人点等其他百分比按标注的数值算，`0` 关闭 |
| `PowerRefresh` | `1` | 用电变化时马上补电，`0` 关闭 |
| `SharedEffects` | `1` | 多个来源的相同效果互不影响，`0` 关闭 |
| `MaxRing` | `8` | 最远检查到第几环（4～15），一般不用改 |

保存后完全退出游戏再进入才生效。删掉这个文件等于使用默认值。创意工坊更新本模组时会覆盖这个文件，更新后要重新改一次。

## 兼容性和注意事项

- 远处地块的两项修复会轻微改变数值：远处地块多出旅游，远处魅力会变化。不想要哪一项，就在 INI 里关掉。两项溢出修复只在原版算错（变成负数或清零）时才和原版不同。
- 地块加成的修复在读入旧存档时不会主动检查全图：以前就缺加成的地块，等它下次变化（资源、地形、地貌或归属）时才补上；以前已经算错的资源数量不会自动改回来。装本模组之前就已经易主的城市，建筑加成仍是错的；之前被劫掠而丢掉的加成，等这个区域下次修复时补回。不该有的垄断会在下一回合取消。
- 还有一个上限本版没有修：对单个文明的累计旅游业绩到约 838 万时也会溢出。这是从游戏代码推出来的，游戏里还没实测；按每回合 8 万算，大约 100 回合才会碰到。
- 需要“风云变幻”。只支持当前游戏版本；游戏更新后，插件发现版本不对会自动不生效、写一行日志，游戏照原版运行。
- 不替换任何界面文件（只给伟人界面增加一个文件），不改游戏规则的数据，只在 `GlobalParameters` 里加几行给其他模组看的标记，所以和“和而不同”（HD）这类模组不冲突。
- 基于 Civ6DllLoader 的 DLL 模组原则上都兼容。启用 [c6se 插件桥接](https://steamcommunity.com/sharedfiles/filedetails/?id=3858593430) 后，也可以和一批 c6se 类 DLL 模组同时使用。其他不基于 Civ6DllLoader 的 DLL 模组不保证兼容：可能正常共存，也可能出现异常或崩溃，遇到时停用本模组或对方。
- 存档不依赖本模组，随时可以开关。
- 联机没有测试过，建议单机使用。一定要联机的话，每个人都要装同一版本、INI 设置也要一样。
- 遇到问题请在创意工坊评论区或本仓库的 Issues 里反馈，最好附上日志。

日志：`%LOCALAPPDATA%\Firaxis Games\Sid Meier's Civilization VI\Logs\Civ6DllLoader_Loader.log`。正常时有这几行：

```
[PlotFix] config read: Tourism=1 Appeal=1 TourismOverflow=1 OwnerChange=1 PlotRefresh=1 AnnexSingle=1 ResourceCount=1 Monopoly=1 GreatPersonOverflow=1 PatronageCost=1 SpecialistCount=1 CapturedCity=1 EffectStacking=1 FarResource=1 GreatWorkEffects=1 AdjacencyRefresh=1 PillagedDistrict=1 TourismScaling=1 PillagedPurchase=1 ProductionPrecision=1 PercentPrecision=1 PowerRefresh=1 SharedEffects=1 MaxRing=8
[PlotFix] 1.5.0 loaded: tourism fix ON, appeal fix ON, tourism overflow fix ON, ...
[PlotFix] tile owner fix ON, tile refresh fix ON, single improvement effect fix ON, resource count fix ON, monopoly fix ON, great person overflow fix ON, marker for other mods ON
[PlotFix] patronage cost fix ON, specialist count fix ON, captured city fix ON, effect stacking fix ON, far resource fix ON, great work effect fix ON, adjacency refresh fix ON, pillaged district fix ON, tourism scaling fix ON, pillaged purchase fix ON
[PlotFix] production precision fix ON
[PlotFix] power refresh fix ON, shared effects fix ON
[PlotFix] percent precision fix ON, repair of percentages in saves ON
```

某一项写着 `NOT installed`，说明这一项在当前游戏版本上没有装上（其余照常），原因写在括号里或前面的日志里；有一行 `NOT hooking`，说明整个插件没有生效，后面写着原因。

## 给模组作者

插件开着时，游戏数据库的 `GlobalParameters` 表里会多出下面几行，界面 Lua 和游戏 Lua 都能读。没装本模组、游戏版本不对、或玩家在 INI 里关了某一项时，对应的行不存在，读出来是 `nil`。

| 名字 | 值 | 含义 |
|---|---|---|
| `BASEGAMEFIX_VERSION` | `10500` | 插件已加载，数字是版本（1.5.0；1.4.0 是 `10400`）。`10500` 起，百分比可以填带半的数，例如 7.5 |
| `BASEGAMEFIX_PLOT_OWNER` | `1` | `plot:SetOwner` 和世界生成器的 `SetPlotOwner` 给出去的地块，和买来的一样吃到各种加成 |
| `BASEGAMEFIX_PLOT_REFRESH` | `1` | 在境内改资源、地形、地貌后，加成马上跟着变 |
| `BASEGAMEFIX_ANNEX_SINGLE` | `1` | 买下带改良的地块，改良的效果只算一份 |
| `BASEGAMEFIX_RESOURCE_COUNT` | `1` | `ResourceBuilder.SetResourceType` 在已有改良的地块上放、换、拿走资源时，主人的资源数量跟着变 |
| `BASEGAMEFIX_MONOPOLY` | `1` | 垄断随时按地图上实际的份数判定，只有 1 份的奢侈品也看 `MONOPOLY_REQUIRED_RESOURCE_CONTROL_PERCENTAGE`；设到 100 以上就没有垄断（1.2.1 起） |
| `BASEGAMEFIX_TOURISM_OVERFLOW` | `1` | 对单个文明的旅游业绩很高时不再变成负数（1.2.1 起） |
| `BASEGAMEFIX_GREAT_PERSON_OVERFLOW` | `1` | 单座城的伟人点很高时不再变成负数，累计点数到上限后不再清零（1.3.0 起） |
| `BASEGAMEFIX_PATRONAGE_COST` | `1` | 伟人价格不再溢出，超过 8,388,607 的不能买（1.3.0 起，下同） |
| `BASEGAMEFIX_SPECIALIST_COUNT` | `1` | 手动锁定的专家和自动分配的一样，伟人点只按数据库的数值算一份 |
| `BASEGAMEFIX_CAPTURED_CITY` | `1` | 城市易主后，`EFFECT_ADJUST_BUILDING_YIELD_CHANGE`、`EFFECT_ADJUST_BUILDING_YIELD_MODIFIERS_FOR_DISTRICT` 按新主人算 |
| `BASEGAMEFIX_EFFECT_STACKING` | `1` | `EFFECT_ADJUST_CITY_GREATWORK_YIELD`（`YieldChange`）和 `EFFECT_ADJUST_DISTRICT_YIELD_BASED_ON_ADJACENCY_BONUS` 可以叠加 |
| `BASEGAMEFIX_FAR_RESOURCE` | `1` | `REQUIREMENT_CITY_HAS_RESOURCE_TYPE_IMPROVED` 和对应的玩家条件看城市的全部地块 |
| `BASEGAMEFIX_GREAT_WORK_EFFECTS` | `1` | `GreatWorkModifiers` 在巨作放进槽位时就生效，离开时失效；一座城里有几份同类型的巨作，就生效几份 |
| `BASEGAMEFIX_ADJACENCY_REFRESH` | `1` | `REQUIREMENT_CITY_HAS_HIGH_ADJACENCY_DISTRICT` 及时更新 |
| `BASEGAMEFIX_PILLAGED_DISTRICT` | `1` | 用 `EFFECT_ATTACH_MODIFIER` 挂到区域上的效果，区域修复后恢复（一次性、永久和无法收回的除外） |
| `BASEGAMEFIX_TOURISM_SCALING` | `1` | `Improvement_Tourism.ScalingFactor` 生效，0 就是 0 |
| `BASEGAMEFIX_PILLAGED_PURCHASE` | `1` | 有 `EFFECT_ADJUST_CAN_FAITH_PURCHASE_DISTRICTS` 的总督不再出售被劫掠的区域 |
| `BASEGAMEFIX_PRODUCTION_PRECISION` | `1` | 生产力的百分比加成按填的数计算，反复得到和失去不再减少（1.4.0 起，下同） |
| `BASEGAMEFIX_PERCENT_PRECISION` | `1` | 增长、伟人点、招募折扣、影响力、盟友、每位市民产出、军团折扣的百分比按填的数计算 |
| `BASEGAMEFIX_POWER_REFRESH` | `1` | 用电或供电变化后，“城市已通电”的条件在同一回合更新 |
| `BASEGAMEFIX_SHARED_EFFECTS` | `1` | 同一种开关类效果有几个来源时，失去一个不影响其余的；全部失去后不残留 |
| `BASEGAMEFIX_FAR_TOURISM` | `1` | 工作范围外地块上的改良和地貌计入旅游业绩（1.2.1 起） |
| `BASEGAMEFIX_FAR_APPEAL` | `1` | 远处地块的魅力随城市的加成更新（1.2.1 起） |

这些行由 DLL 在游戏建数据库时写入，所以在模组的 SQL / XML 文件里搜不到。日志里会逐个列出名字和值（1.2.1 起），例如：

```
[PlotFix]   BASEGAMEFIX_PLOT_OWNER = 1
```

用 `GlobalParameters.名字` 读到的就是数字。

有修复就直接 `SetOwner`，没有就用你现在的办法：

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

- 先放资源还是先给地块，顺序不再重要：放资源前同样可以查 `BASEGAMEFIX_PLOT_REFRESH`。
- 如果你现在是 `SetResourceType` 之后再用 `ChangeResourceAmount` 补数量，请先查 `BASEGAMEFIX_RESOURCE_COUNT`：有修复时不要再补，否则会算两份。没有改良的地块不用管，之后造改良时游戏自己会算。
- `SetOwner` 只补上加成。买地时其他的事（扣钱、赶走别国单位、重新分配市民）仍然不会发生。
- 不要自己写这几行，也不要在数据库脚本（SQL / XML）里判断它们，请在 Lua 里读。

## 致谢

Civ6DllLoader 的薄壳和加载器本体经加载器作者同意随附（原样未改，见 [THIRD_PARTY_Civ6DllLoader.txt](THIRD_PARTY_Civ6DllLoader.txt)）：<https://github.com/sociometry/Civ6DllLoader>。

感谢 Claude 的协助。此致谢仅针对这份工作本身，不代表对任何公司的认可。

## 从源码构建

需要：Visual Studio 2022 或 Build Tools（C++ x64）、[Civ6DllLoader 1.5.5](https://github.com/sociometry/Civ6DllLoader/releases) 的发布包（解压即可；`SDK\HookAPI.h` 不随本仓库分发，sha256 `e1c74f2e8800b07c107e499a3d6ce1c6ed8f7fd94d319995619b354b016ae8f5`）。

```
build.cmd <解压目录>\SDK
```

`build.cmd` 核对加载器文件的 sha256，检查模组 id 与加载器接入的 SQL 一致，编译插件，组装 `out\Mods\PlotFix\`（复制到游戏的 Mods 文件夹即可）。本仓库不含测试。

## 目录

| 路径 | 内容 |
|---|---|
| `src/` | 插件源码和版本资源 |
| `mod/` | 模组文件夹模板：modinfo、设置文件 `PlotFix.ini`、加载器接入用的 `Config/PlotFix_LoaderShell.sql` |
| `build.cmd` | 构建并组装模组文件夹 |

## 许可

本模组与 Firaxis Games、2K 没有关联，也未经其认可；仓库和发布包里不含任何游戏文件。

MIT（[LICENSE](LICENSE)）。不包括随附的两个 Civ6DllLoader 文件，见 [THIRD_PARTY_Civ6DllLoader.txt](THIRD_PARTY_Civ6DllLoader.txt)。
