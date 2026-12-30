# XeMenu

**《艾尔登法环 黑夜君临》Intel Iris Xe 离线兼容插件**　·　Windows x64　·　[English](README.en.md)

XeMenu 处理启动白屏后闪退、角色和灯光周围出现大片红影这两个问题。一个 DLL 包含两项修复，无需回退驱动或另装 525。

> [!IMPORTANT]
> 仅用于已有的离线模组环境。插件不会将正常启动切换到离线模式。不要在线使用，不要修改启动器或 Windows 系统文件。首次测试前请备份存档和现有模组。

## 下载 0.7.0-rc.1

[预发布说明](https://github.com/cygo-cpu/XeMenu/releases/tag/v0.7.0-rc.1)　·　[SHA-256](https://github.com/cygo-cpu/XeMenu/releases/download/v0.7.0-rc.1/SHA256SUMS.txt)

**只选一个压缩包。** 以下两种安装方式包含相同的修复。GitHub 自动生成的 Source code 仅供开发使用。

| 下载 | 适合谁 | 本版验证情况 |
| --- | --- | --- |
| [游戏目录版 · 推荐](https://github.com/cygo-cpu/XeMenu/releases/download/v0.7.0-rc.1/XeMenu-0.7.0-rc.1-Standalone-x64.zip) | 直接使用 `d3d12.dll` | 已在游戏内验证 |
| [me3 版 · 测试中](https://github.com/cygo-cpu/XeMenu/releases/download/v0.7.0-rc.1/XeMenu-0.7.0-rc.1-me3-x64.zip) | 使用 me3 管理 `XeMenu.dll` | 独立测试通过。游戏内验证了与直放版共存时的防重复机制，单独运行仍待确认 |

已测试环境为 Windows 11、Intel Iris Xe `8086:46A6`、驱动 `32.0.101.7092`、《黑夜君临》`1.3.3.0`。其他硬件、驱动和版本尚未验证。光照修复只在已核对的游戏程序和解压库上启用。

## 安装和卸载

退出游戏。停用旧版 XeMenu、XeLight、XeLocalLight、525 和其他修改同一光照表的模组。已有同名 DLL 时，先备份到游戏目录以外。

### 游戏目录版

1. 在 Steam 中浏览本地文件，打开 `Game` 文件夹。
2. 只复制压缩包中的 `d3d12.dll`，与 `nightreign.exe` 放在同一目录。切勿复制到 Windows 系统目录。
3. 使用已有的离线方式启动。卸载时退出游戏，移出本包的 DLL，按需恢复备份。

### me3 版

1. 确认 `Game` 中没有 XeMenu 的 `d3d12.dll`。解压到独立文件夹，保持 `XeMenu.dll` 和两个配置文件在一起。
2. 通过 me3 加载 `XeMenu.me3` 使用默认存档，或选择 `XeMenu-Test.me3` 使用单独的 `Xe05Test.sl2`。只选一个配置。
3. 使用自建 me3 配置时，将 `XeMenu.dll` 注册为原生模块，建议提前加载。可参考[示例配置](profiles/XeMenu.me3)。卸载时停用对应配置或移除原生模块。

## 如何判断修复是否生效

打开 `%LOCALAPPDATA%\XeMenu\XeMenu.log`。先找最后一次 `XeMenu v0.7.0-rc.1` 的进程号，再查看同一次启动的记录。

| 日志片段 | 含义 |
| --- | --- |
| `MESH_GUARDED` 且 `hr=00000000` | 创建了带标记的占位签名，已避开已知的崩溃请求 |
| `LIGHT APPLIED` 和 `LIGHT READBACK mode=2 matched=5/5` | 光照表已写入，五个档位均回读一致。仅出现 `LIGHT READY` 时还无法确认 |
| `ordinary_signature ... fast=1` | 普通签名已登记到快速缓存。未命中时仍检查原标记 |
| `STANDALONE_PRESENT` | me3 已让游戏目录版接管。想单独测试 me3，请先退出游戏并移出直放版 |
| `LIGHT REFUSED`、`LIGHTING_UNAVAILABLE` 或 `LIGHT PREMODIFIED` | 检查游戏版本、解压库与其他光照模组。启动保护可能仍然有效 |
| `MESH_EXECUTION_SKIPPED` | 游戏尝试使用占位对象，插件已阻止提交。请记录发生场景并检查有无缺失的绘制 |

## 取舍与反馈

- 仅处理已识别的单参数 `DISPATCH_MESH` 请求。保留原功能级别，不提供 Mesh Shader 模拟。若游戏依赖真正的网格调度，可能出现漏绘。
- 光照修复调整解压后的 PC 光照表，可能减少局部光源和阴影效果。不会改写磁盘上的游戏资源。
- 0.7 降低了常见间接调用和资源检查的 CPU 耗时。游戏帧率和帧时间提升尚未测量。
- DLL 无数字签名。遇到安全告警请暂停使用，核对文件来源和校验值，保留安全防护。
- [反馈问题](https://github.com/cygo-cpu/XeMenu/issues/new)时，请附游戏版本、显卡 ID、驱动版本、加载方式、复现步骤和相关日志片段。请先删除用户名、账号、完整路径和存档信息。

[测试记录与已知限制](docs/TESTING.md) · [性能对照](docs/PERFORMANCE.zh-CN.md) · [源码构建](BUILD.md) · [变更记录](CHANGELOG.md)

## 后续研究

一种待验证的思路是仅把异常光照管线涉及的 `R11G11B10_FLOAT` 目标换成 `R16G16B16A16_FLOAT`，尝试保留更多原有局部光影。这样可能增加显存和带宽压力。现有证据不能证明输出格式是红影根因，本版没有启用格式替换。

感谢 [No Red artifacts](https://www.nexusmods.com/eldenringnightreign/mods/525) 提供的光照问题排查线索。XeMenu 包中不含该模组、游戏资源或第三方启动器。
