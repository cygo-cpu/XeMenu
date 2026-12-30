# XeMenu

**《艾尔登法环 黑夜君临》Intel Iris Xe 离线兼容插件**　·　Windows x64　·　[English](README.en.md)

XeMenu 用于解决启动时白屏后闪退，以及人物、火光和场景物体周围出现大片红影的问题。

## 下载

**[下载 XeMenu 0.7.1 · Windows x64](https://github.com/cygo-cpu/XeMenu/releases/download/v0.7.1/XeMenu-0.7.1-x64.zip)**　·　[发行说明与校验值](https://github.com/cygo-cpu/XeMenu/releases/tag/v0.7.1)

解压后选择一种加载方式。两个文件夹提供相同的修复功能。

| 文件夹 | 使用方式 |
| --- | --- |
| `Standalone` | 将 `d3d12.dll` 放在游戏程序旁 |
| `me3` | 直接导入 `XeMenu.dll`，或用 me3 打开随包的 `XeMenu.me3` |

> [!IMPORTANT]
> 仅限离线游玩。安装前退出游戏并备份存档。如果出现 Easy Anti-Cheat 或 “Untrusted system file” 提示，请退出并核对安装方式。

## 安装

### 方式一　Standalone

在 Steam 中浏览游戏的本地文件，打开含有 `nightreign.exe` 的 `Game` 目录。若已有同名 DLL，先将它备份到游戏目录以外。把 `Standalone/d3d12.dll` 复制到 `nightreign.exe` 旁。不要放到 Windows 系统目录。

**离线启动**　DLL 本身不会切换游戏的联网状态。已有离线配置时可以直接沿用。需要手动配置时，按下面的顺序操作。

1. 确认 `start_protected_game.exe` 是原版启动器，将它改名为 `start_protected_game_original.exe` 并保留。如果以前已做过备份，请先核对文件，不要覆盖原备份。
2. 复制一份 `nightreign.exe`，仅将**副本**改名为 `start_protected_game.exe`。原来的 `nightreign.exe` 留在原处。
3. 从 Steam 启动游戏，仅在离线模式游玩。该方式不会通过原版 Easy Anti-Cheat 启动器启动游戏。

**卸载和还原**　退出游戏，移出 XeMenu 的 `d3d12.dll`。若采用了手动离线方式，移出刚才改名的游戏副本，将备份的原启动器还原为 `start_protected_game.exe`。恢复官方联机前请确认已还原原版文件，并在 Steam 中验证完整性。

### 方式二　me3

me3 自带离线启动选项，无需手动改名游戏文件。任选一种方式加载插件。

- **直接导入 DLL**　将 `me3/XeMenu.dll` 作为原生模块导入现有的 me3 配置即可，无需随包的 `.me3` 文件。
- **使用随包配置**　打开 [`XeMenu.me3`](profiles/XeMenu.me3) 使用默认存档，或打开 [`XeMenu-Test.me3`](profiles/XeMenu-Test.me3) 使用独立存档 `Xe05Test.sl2`。两份配置都已设置 `start_online = false`。[me3 配置参考](https://github.com/garyttierney/me3/blob/main/docs/configuration-reference.md)

卸载时退出游戏，移除导入的模块或停用对应配置。

## 工作原理

从 0.7.1 起，XeMenu 根据每块显卡报告的 Mesh Shader 能力决定是否启用启动保护。其他型号的显卡也可尝试。光照修复单独判断，游戏或解压库更新后，只要接口与参数表结构仍兼容，就可以继续应用。

- **启动修复**　当设备报告不支持 Mesh Shader，游戏仍请求创建特定的 `DISPATCH_MESH` 间接命令签名时，XeMenu 创建带标记的占位对象，并在 `ExecuteIndirect` 提交时阻止它被误执行。保留原有 Feature Level。
- **红影修复**　在游戏解压资源后，调整内存中的光照参数。部分局部光源和阴影可能减少。磁盘上的游戏资源保持原样。
- **性能优化**　缓存最多八个普通命令签名，在对象释放时撤销登记。命中时可省去一次私有标记查询，未命中仍走原检查。另减少了重复日志写入和非目标资源检查的开销。

## 日志与反馈

打开 `%LOCALAPPDATA%\XeMenu\XeMenu.log`，从最近一次 `XeMenu v0.7.1` 启动记录开始查看。

| 日志片段 | 含义 |
| --- | --- |
| `FEATURES mesh_guard=… lighting_registered=…` | 两项分别表示启动保护和光照回调是否注册。实际命中请看下面两项 |
| `MESH_GUARDED` 且 `hr=00000000` | 已为目标请求创建占位签名 |
| `LIGHT APPLIED` 和 `LIGHT READBACK mode=2 matched=5/5` | 已修改光照表并核对全部五行。单独出现 `LIGHT READY` 只表示初始化完成 |
| `ordinary_signature ... fast=1` | 普通签名已登记到快速缓存 |
| `STANDALONE_PRESENT` | 两个入口同时存在，直放版接管了修复 |
| `LIGHT REFUSED`、`LIGHTING_UNAVAILABLE` 或 `LIGHT PREMODIFIED` | 请核对游戏版本、解压库和光照表。启动修复仍可能生效 |
| `MESH_EXECUTION_SKIPPED` | 游戏尝试使用占位签名，插件已阻止该次提交。请检查场景中是否有缺失效果 |

DLL 未签名。遇到安全软件告警请暂停使用，保留防护并核对来源和校验值。[提交问题](https://github.com/cygo-cpu/XeMenu/issues/new)时请提供显卡、驱动、游戏版本、加载方式、复现步骤和相关日志片段。请先删去账号、用户名、私人路径和存档信息。

## 测试环境与后续研究

0.7 原版的游戏测试环境为 Windows 11、Intel Iris Xe `8086:46A6`、驱动 `32.0.101.7092`、游戏 `1.3.3.0`。0.7.1 目前仅做独立测试。插件不按显卡品牌、型号或游戏文件哈希筛选。光照修复取决于实际解压接口与 PC 参数表结构。

一种保留更多原始光影的研究方向是，仅将相关管线的 `R11G11B10_FLOAT` 渲染目标替换为 `R16G16B16A16_FLOAT`。这可能增加显存和带宽压力。红影是否源于该格式仍需验证，0.7.1 保留原始格式。

如果将来把启动修复用于其他游戏，需要检查这些游戏是否依赖实际的 Mesh Shader 绘制。占位签名无法执行这类绘制，届时可能出现漏绘。

[测试记录](docs/TESTING.md) · [构建方法](BUILD.md) · [变更记录](CHANGELOG.md)

## 贡献与参考

XeMenu 项目始于 **2026 年 12 月 24 日**。当日完成本机崩溃排查和第一版启动修复，打包了 XeMenu 0.1。以下资料帮助定位问题、选择实现方式或对照其他方案。

- **Bonavie20 · [Nightreign No Red artifacts，Nexus #525](https://www.nexusmods.com/eldenringnightreign/mods/525)**　提供了关键的局部光照处理思路。对照时，调整这部分光照可以让红影消退，同时保留室外日光。XeMenu 自行在解压后的内存中调整参数，不包含该模组的文件。
- **wgpu · [Issue #8296](https://github.com/gfx-rs/wgpu/issues/8296) 与 [修复 #8297](https://github.com/gfx-rs/wgpu/pull/8297)**　记录了 Iris Xe 创建设备时的访问冲突。修复在创建网格命令签名前检查设备能力，已列入 [wgpu-hal 27.0.2 发行说明](https://github.com/gfx-rs/wgpu/releases/tag/v27.0.2)。
- **NVIDIA NVRHI · [Issue #137](https://github.com/NVIDIA-RTX/NVRHI/issues/137)**　报告将 Intel 驱动崩溃定位到无条件创建 `DISPATCH_MESH` 签名。讨论中的 Alder Lake Iris Xe 用户反馈，加入能力判断后设备初始化恢复正常。
- **[kartiiyy](https://www.youtube.com/@kartiiyy)**　其 Iris Xe 游戏修复和测试为资源格式替换、着色器排查及保留原始光照的研究提供了参考。
- **tuffee88 · [d3d12ProxyEdrDx11_0](https://github.com/tuffee88/d3d12ProxyEdrDx11_0)**　展示了通过本地 `d3d12.dll` 转发系统调用并介入设备创建的方法。该项目主要调整请求的 Feature Level，XeMenu 则处理命令签名。
- **thahright · [Intel Iris Xe White Screen Crash Fix，Nexus #1082](https://www.nexusmods.com/eldenringnightreign/mods/1082)**　2026 年 12 月 28 日发布的 v1 为同一启动故障提供了对照。其修复仅对 `8086:9A49`、驱动 `32.0.101.6632` 且 Mesh Shader Tier 0 的设备启用，因此会跳过本项目的测试机。
