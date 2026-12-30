# XeMenu

**《艾尔登法环 黑夜君临》Intel Iris Xe 离线兼容插件**　·　Windows x64　·　[English](README.en.md)

XeMenu 用于解决启动时白屏后闪退，以及人物、火光和场景物体周围出现大片红影的问题。两项修复都包含在同一个 DLL 中，无需回退显卡驱动。

## 下载

**[下载 XeMenu 0.7 · Windows x64](https://github.com/cygo-cpu/XeMenu/releases/download/v0.7/XeMenu-0.7-x64.zip)**　·　[发行说明与校验值](https://github.com/cygo-cpu/XeMenu/releases/tag/v0.7)

解压后选择一种加载方式。两个文件夹提供相同的修复功能。

| 文件夹 | 使用方式 |
| --- | --- |
| `Standalone` | 将 `d3d12.dll` 放在游戏程序旁 |
| `me3` | 用 me3 加载随包的 `XeMenu.me3`，由配置载入 `XeMenu.dll` |

> [!IMPORTANT]
> 仅限离线游玩。安装前退出游戏并备份存档。使用模组联机可能有账号风险。如果出现 Easy Anti-Cheat 或 “Untrusted system file” 提示，请退出并核对安装方式。

## 安装

### 方式一　Standalone

在 Steam 中浏览游戏的本地文件，打开含有 `nightreign.exe` 的 `Game` 目录。若已有同名 DLL，先将它备份到游戏目录以外。把 `Standalone/d3d12.dll` 复制到 `nightreign.exe` 旁。不要放到 Windows 系统目录。

**离线启动**　DLL 本身不会切换游戏的联网状态。已有离线配置时可以直接沿用。需要手动配置时，按下面的顺序操作。

1. 确认 `start_protected_game.exe` 是原版启动器，将它改名为 `start_protected_game_original.exe` 并保留。如果以前已做过备份，请先核对文件，不要覆盖原备份。
2. 复制一份 `nightreign.exe`，仅将**副本**改名为 `start_protected_game.exe`。原来的 `nightreign.exe` 留在原处。
3. 从 Steam 启动游戏，仅在离线模式游玩。该方式不会通过原版 Easy Anti-Cheat 启动器启动游戏。

**卸载和还原**　退出游戏，移出 XeMenu 的 `d3d12.dll`。若采用了手动离线方式，移出刚才改名的游戏副本，将备份的原启动器还原为 `start_protected_game.exe`。恢复官方联机前请确认已还原原版文件，并在 Steam 中验证完整性。

### 方式二　me3

me3 自带离线启动选项，使用此方式无需手动改名游戏文件。[随包配置](profiles/XeMenu.me3)已设置 `start_online = false`，阻止连接官方多人匹配服务器。[me3 配置参考](https://github.com/garyttierney/me3/blob/main/docs/configuration-reference.md)

1. 如果之前使用过直放版，先退出游戏，移出 `Game` 中的 XeMenu `d3d12.dll`，并还原手动改名的启动器。
2. 将 `me3` 文件夹解压到独立目录，保持 `XeMenu.dll` 和两个配置文件在一起。
3. 通过 me3 加载 `XeMenu.me3` 使用默认存档，或选择 `XeMenu-Test.me3` 使用独立存档 `Xe05Test.sl2`。两份配置任选一份。

已有自建配置时，可参照[示例](profiles/XeMenu.me3)将 `XeMenu.dll` 添加为提前加载的原生模块。卸载时退出游戏，停用对应配置或移除该模块。

## 工作原理

- **启动修复**　当设备报告不支持 Mesh Shader，游戏仍请求创建特定的 `DISPATCH_MESH` 间接命令签名时，XeMenu 创建带标记的占位对象，并在 `ExecuteIndirect` 提交时阻止它被误执行。保留原有 Feature Level。插件无法模拟 Mesh Shader，依赖真实网格调度的内容可能漏绘。
- **红影修复**　在游戏解压资源后，调整内存中五个画质档位的局部光照参数。部分局部光源和阴影可能减少。磁盘上的游戏资源保持原样。
- **性能优化**　缓存最多八个普通命令签名，在对象释放时撤销登记。命中时可省去一次私有标记查询，未命中仍走原检查。另减少了重复日志写入和非目标资源检查的开销。[CPU 测量结果](docs/PERFORMANCE.zh-CN.md)不代表游戏帧率增幅。

## 日志与反馈

打开 `%LOCALAPPDATA%\XeMenu\XeMenu.log`，从最近一次 `XeMenu v0.7` 启动记录开始查看。

| 日志片段 | 含义 |
| --- | --- |
| `MESH_GUARDED` 且 `hr=00000000` | 已为目标请求创建占位签名 |
| `LIGHT APPLIED` 和 `LIGHT READBACK mode=2 matched=5/5` | 已修改光照表并核对全部五行。单独出现 `LIGHT READY` 只表示初始化完成 |
| `ordinary_signature ... fast=1` | 普通签名已登记到快速缓存 |
| `STANDALONE_PRESENT` | 两个入口同时存在，直放版接管了修复 |
| `LIGHT REFUSED`、`LIGHTING_UNAVAILABLE` 或 `LIGHT PREMODIFIED` | 请核对游戏版本、解压库和光照表。启动修复仍可能生效 |
| `MESH_EXECUTION_SKIPPED` | 游戏尝试使用占位签名，插件已阻止该次提交。请检查场景中是否有缺失效果 |

DLL 未签名。遇到安全软件告警请暂停使用，保留防护并核对来源和校验值。[提交问题](https://github.com/cygo-cpu/XeMenu/issues/new)时请提供显卡、驱动、游戏版本、加载方式、复现步骤和相关日志片段。请先删去账号、用户名、私人路径和存档信息。

## 测试环境与后续研究

Windows 11 · Intel Iris Xe `8086:46A6` · 驱动 `32.0.101.7092` · 游戏 `1.3.3.0`。光照修复会核对游戏程序和解压库的版本指纹。游戏更新后，光照修复可能停止启用。

一种保留更多原始光影的研究方向是，仅将相关管线的 `R11G11B10_FLOAT` 渲染目标替换为 `R16G16B16A16_FLOAT`。这可能增加显存和带宽压力。红影是否源于该格式仍需验证，0.7 保留原始格式。

[测试记录](docs/TESTING.md) · [构建方法](BUILD.md) · [变更记录](CHANGELOG.md)

## 贡献与参考

XeMenu 项目始于 **2026 年 12 月 24 日**。当日完成本机崩溃排查和第一版启动修复，打包了 XeMenu 0.1。以下资料帮助定位问题、选择实现方式或对照其他方案。

- **Bonavie20 · [Nightreign No Red artifacts，Nexus #525](https://www.nexusmods.com/eldenringnightreign/mods/525)**　提供了关键的局部光照处理思路。对照时，调整这部分光照可以让红影消退，同时保留室外日光。XeMenu 自行在解压后的内存中调整参数，不包含该模组的文件。
- **wgpu · [Issue #8296](https://github.com/gfx-rs/wgpu/issues/8296) 与 [修复 #8297](https://github.com/gfx-rs/wgpu/pull/8297)**　记录了 Iris Xe 创建设备时的访问冲突。修复在创建网格命令签名前检查设备能力，已列入 [wgpu-hal 27.0.2 发行说明](https://github.com/gfx-rs/wgpu/releases/tag/v27.0.2)。
- **NVIDIA NVRHI · [Issue #137](https://github.com/NVIDIA-RTX/NVRHI/issues/137)**　报告将 Intel 驱动崩溃定位到无条件创建 `DISPATCH_MESH` 签名。讨论中的 Alder Lake Iris Xe 用户反馈，加入能力判断后设备初始化恢复正常。
- **[kartiiyy](https://www.youtube.com/@kartiiyy)**　其 Iris Xe 游戏修复和测试为资源格式替换、着色器排查及保留原始光照的研究提供了参考。
- **tuffee88 · [d3d12ProxyEdrDx11_0](https://github.com/tuffee88/d3d12ProxyEdrDx11_0)**　展示了通过本地 `d3d12.dll` 转发系统调用并介入设备创建的方法。该项目主要调整请求的 Feature Level，XeMenu 则处理命令签名。
- **thahright · [Intel Iris Xe White Screen Crash Fix，Nexus #1082](https://www.nexusmods.com/eldenringnightreign/mods/1082)**　2026 年 12 月 28 日发布的 v1 为同一启动故障提供了对照。其修复仅对 `8086:9A49`、驱动 `32.0.101.6632` 且 Mesh Shader Tier 0 的设备启用，因此会跳过本项目的测试机。静态分析显示该版使用普通 `DISPATCH` 占位签名，未发现针对占位对象的后续 `ExecuteIndirect` 保护。若游戏以后提交该对象，可能按计算调度解释参数。该风险未在游戏中复现。
