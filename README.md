# 原版bug修复

[English](README.en.md)

《文明 VI：风云变幻》模组，修复原版引擎里的一批bug（原名 文胜相关bug修复，更早叫 远郊地块bug修复）：

1. 对某个文明的每回合旅游业绩很高时（算上加成约 83,886 以上），原版会把它算成负数，游客不增反减；
2. 城市工作范围之外、但属于本城的地块，改良的旅游业绩不算、带不来游客；
3. 这些远处地块的魅力不跟着城市的魅力加成更新；
4. 用模组或世界生成器直接给城市的地块，吃不到该有的加成；
5. 境内地块的资源、地形、地貌变了，加成不跟着变；
6. 买下一块带改良的地，改良的效果算两份；
7. 模组在已有改良的地块上放资源，不算你拥有，奢侈品也不给宜居度；之后拆掉改良，数量还会变成 -1；
8. 行业与公司模式里，局中新增或消失的奢侈品，要等读档才计入垄断判定。

基于 [Civ6DllLoader](https://github.com/sociometry/Civ6DllLoader) 的 GameCore 插件，加载器已随附。

版本 1.2.1。创意工坊：<https://steamcommunity.com/sharedfiles/filedetails/?id=3858639574>

## 效果

### 旅游溢出

游戏每回合按“你的旅游业绩 ×（100% + 对这个文明的各项加成）”算出你对它的旅游业绩，再累计起来，换成来自它的游客。加成包括开放边界、贸易路线、垄断等。原版这一步的计算在中间溢出：算上加成后超过约 **83,886**，结果就变成一个很大的负数，对这个文明的旅游业绩显示为负，累计旅游业绩每回合倒退，游客跟着减少。

加成越高，越早碰到：加成 +50% 时，约 55,900 的旅游业绩就会出问题；+100% 时约 41,900。所以常见的情形是“旅游业绩到了某个数，和某个文明开边或通商之后对它的旅游变负，旅游降下来又正常”。

装了本模组，这一步照常计算，要到每回合约 838 万才会再出问题。没有溢出时，算出来的数和原版完全一样。INI 键：`TourismOverflow`。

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

## 安装

1. 二选一：
   - 在创意工坊订阅（链接见本页开头）；
   - 或从 [Releases](https://github.com/bingyang1132/civ6-outer-tiles-bug-fix/releases) 下载 `PlotFix-1.2.1.zip`，把里面的 `PlotFix` 文件夹解压到游戏的 Mods 文件夹（`文档\My Games\Sid Meier's Civilization VI\Mods\`）。解压后应是 `Mods\PlotFix\PlotFix.modinfo`。如果多了一层文件夹（例如 `Mods\PlotFix-版本号\PlotFix\`），加载器找不到插件：模组能启用，但不生效。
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
| `OwnerChange` | `1` | 直接给城市的地块吃到加成，`0` 关闭 |
| `PlotRefresh` | `1` | 资源、地形、地貌变化后更新加成，`0` 关闭 |
| `AnnexSingle` | `1` | 买下的改良效果只算一份，`0` 关闭 |
| `ResourceCount` | `1` | 改良下面的资源变化时更新拥有数量，`0` 关闭 |
| `Monopoly` | `1` | 垄断按地图上实际的奢侈品份数判定，`0` 关闭 |
| `MaxRing` | `8` | 最远检查到第几环（4～15），一般不用改 |

保存后完全退出游戏再进入才生效。删掉这个文件等于使用默认值。创意工坊更新本模组时会覆盖这个文件，更新后要重新改一次。

## 兼容性和注意事项

- 远处地块的两项修复会轻微改变数值：远处地块多出旅游，远处魅力会变化。不想要哪一项，就在 INI 里关掉。旅游溢出修复只在原版算错（变成负数）时才和原版不同。
- 地块加成的修复在读入旧存档时不会主动检查全图：以前就缺加成的地块，等它下次变化（资源、地形、地貌或归属）时才补上；以前已经算错的资源数量不会自动改回来。不该有的垄断会在下一回合取消。
- 还有一个上限本版没有修：对单个文明的累计旅游业绩到约 838 万时也会溢出。这是从游戏代码推出来的，游戏里还没实测；按每回合 8 万算，大约 100 回合才会碰到。
- 需要“风云变幻”。只支持当前游戏版本；游戏更新后，插件发现版本不对会自动不生效、写一行日志，游戏照原版运行。
- 不替换任何界面文件，也不改游戏规则，只在 `GlobalParameters` 里加几行给其他模组看的标记，所以和“和而不同”（HD）这类模组不冲突。
- **与不基于 Civ6DllLoader 的 DLL 模组（整体替换游戏核心的模组）不保证兼容；基于 Civ6DllLoader 的 DLL 模组原则上都兼容。遇到 bug 时，请优先检查是否启用了不基于 Civ6DllLoader 的 DLL 模组。**
- 存档不依赖本模组，随时可以开关。
- 联机没有测试过，建议单机使用。一定要联机的话，每个人都要装同一版本、INI 设置也要一样。
- 遇到问题请在创意工坊评论区或本仓库的 Issues 里反馈，最好附上日志。

日志：`%LOCALAPPDATA%\Firaxis Games\Sid Meier's Civilization VI\Logs\Civ6DllLoader_Loader.log`。正常时有三行：

```
[PlotFix] config read: Tourism=1 Appeal=1 TourismOverflow=1 OwnerChange=1 PlotRefresh=1 AnnexSingle=1 ResourceCount=1 Monopoly=1 MaxRing=8
[PlotFix] 1.2.1 loaded: tourism fix ON, appeal fix ON, tourism overflow fix ON, ...
[PlotFix] tile owner fix ON, tile refresh fix ON, single improvement effect fix ON, resource count fix ON, monopoly fix ON, marker for other mods ON
```

某一项写着 `NOT installed`，说明这一项在当前游戏版本上没有装上（其余照常），原因写在括号里或前面的日志里；有一行 `NOT hooking`，说明整个插件没有生效，后面写着原因。

## 给模组作者

插件开着时，游戏数据库的 `GlobalParameters` 表里会多出下面几行，界面 Lua 和游戏 Lua 都能读。没装本模组、游戏版本不对、或玩家在 INI 里关了某一项时，对应的行不存在，读出来是 `nil`。

| 名字 | 值 | 含义 |
|---|---|---|
| `BASEGAMEFIX_VERSION` | `10201` | 插件已加载，数字是版本（1.2.1；1.2.0 是 `10200`） |
| `BASEGAMEFIX_PLOT_OWNER` | `1` | `plot:SetOwner` 和世界生成器的 `SetPlotOwner` 给出去的地块，和买来的一样吃到各种加成 |
| `BASEGAMEFIX_PLOT_REFRESH` | `1` | 在境内改资源、地形、地貌后，加成马上跟着变 |
| `BASEGAMEFIX_ANNEX_SINGLE` | `1` | 买下带改良的地块，改良的效果只算一份 |
| `BASEGAMEFIX_RESOURCE_COUNT` | `1` | `ResourceBuilder.SetResourceType` 在已有改良的地块上放、换、拿走资源时，主人的资源数量跟着变 |
| `BASEGAMEFIX_MONOPOLY` | `1` | 垄断随时按地图上实际的份数判定，只有 1 份的奢侈品也看 `MONOPOLY_REQUIRED_RESOURCE_CONTROL_PERCENTAGE`；设到 100 以上就没有垄断（1.2.1 起） |
| `BASEGAMEFIX_TOURISM_OVERFLOW` | `1` | 对单个文明的旅游业绩很高时不再变成负数（1.2.1 起） |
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
