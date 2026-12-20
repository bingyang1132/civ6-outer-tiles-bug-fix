# 远郊地块bug修复

[English](README.en.md)

《文明 VI：风云变幻》模组：城市工作范围之外、但属于本城的地块，改良的旅游业绩照常计入、能带来游客，魅力也跟着城市的魅力加成更新。基于 [Civ6DllLoader](https://github.com/sociometry/Civ6DllLoader) 的 GameCore 插件，加载器已随附。

版本 1.0.0。创意工坊：<https://steamcommunity.com/sharedfiles/filedetails/?id=3858639574>

## 效果

城市能拥有工作范围之外的地块：原版工作范围是 3 环，文化边界最远长到 5 环；和而不同（HD）的边界最远 8 环。原版里这些远处地块有两个问题：

| 问题 | 原版 | 装了本模组 | INI 键 |
|---|---|---|---|
| 旅游（原版第 4 环起） | 工作范围之外的地块上的改良（海滨度假区、滑雪场、巨石像、长城、高尔夫球场等）和地貌不计入旅游业绩，也就带不来游客 | 和近处一样照常计入，每回合累计成游客 | `Tourism` |
| 魅力（原版第 5 环起） | 城市的魅力加成（埃菲尔铁塔、伟人等）只刷新到工作范围外一环（原版第 4 环），再往外的地块魅力停在旧值，只有地块本身或相邻格有变化（建区域、放改良等）时才更新一次 | 和近处一样随城市的加成更新 | `Appeal` |

- 国家公园、区域、奇观、巨作的旅游本来就不受影响，本模组不改它们。
- 不属于任何城市的地块不在修复范围内：它们本来就不吃城市的加成。

## 安装

1. 二选一：
   - 在创意工坊订阅（链接见本页开头）；
   - 或从 [Releases](https://github.com/bingyang1132/civ6-outer-tiles-bug-fix/releases) 下载 `PlotFix-1.0.0.zip`，把里面的 `PlotFix` 文件夹解压到游戏的 Mods 文件夹（`文档\My Games\Sid Meier's Civilization VI\Mods\`）。
2. 在游戏的“额外内容”里启用“远郊地块bug修复”。
3. 开一局（新游戏或读档都行）。第一次会自动装好加载器 Civ6DllLoader 并提示重启游戏，重启一次即可，以后加载器会自动更新。主菜单右上角齿轮面板里的“启用游戏核心插件”要勾上。
4. 已经装过加载器的（主菜单右上角有齿轮按钮）：启用后完全退出游戏，再重新启动。

## 设置

用记事本打开模组文件夹里的 `Binaries\Win64\Plugins\GameCore\PlotFix.ini`：

| 键 | 默认 | 含义 |
|---|---|---|
| `Tourism` | `1` | 远处地块的旅游修复，`0` 关闭 |
| `Appeal` | `1` | 远处地块的魅力修复，`0` 关闭 |
| `MaxRing` | `8` | 最远检查到第几环（4～15），一般不用改 |

保存后完全退出游戏再进入才生效。删掉这个文件等于使用默认值。创意工坊更新本模组时会覆盖这个文件，更新后要重新改一次。

## 兼容性和注意事项

- 会轻微改变数值：远处地块多出旅游，远处魅力会变化。不想要哪一项，就在 INI 里关掉。
- 需要“风云变幻”。只支持当前游戏版本；游戏更新后，插件发现版本不对会自动不生效、写一行日志，游戏照原版运行。
- 不替换任何界面文件，也不改游戏规则数据，所以和“和而不同”（HD）这类模组不冲突。
- **与不基于 Civ6DllLoader 的 DLL 模组（整体替换游戏核心的模组）不保证兼容；基于 Civ6DllLoader 的 DLL 模组原则上都兼容。遇到 bug 时，请优先检查是否启用了不基于 Civ6DllLoader 的 DLL 模组。**
- 存档不依赖本模组，随时可以开关。
- 联机没有测试过，建议单机使用。
- 遇到问题请在创意工坊评论区或本仓库的 Issues 里反馈，最好附上日志。

日志：游戏用户文件夹（文档下的文明6文件夹）里的 `Logs\Civ6DllLoader_Loader.log`。正常时有两行：

```
[PlotFix] config read: Tourism=1 Appeal=1 MaxRing=8
[PlotFix] 1.0.0 loaded: tourism fix ON, appeal fix ON, ...
```

某一项写着 `NOT installed`，说明这一项在当前游戏版本上没有装上（其余照常）；有一行 `NOT hooking`，说明整个插件没有生效，后面写着原因。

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
