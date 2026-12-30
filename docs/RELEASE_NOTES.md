## XeMenu 0.7.0-rc.1 · Windows x64

《艾尔登法环 黑夜君临》Intel Iris Xe 离线兼容修复。一个 DLL 同时处理启动白屏闪退和大面积红影，无需另装 525。局部光源和阴影可能减少。

**下载下列一个 ZIP。** 首次使用推荐游戏目录版。使用前备份旧文件与存档，停用其他 XeMenu 和光照修复。只用于已有的离线环境。

| 文件 | 安装方法与验证范围 |
| --- | --- |
| `XeMenu-0.7.0-rc.1-Standalone-x64.zip` | 复制 `d3d12.dll` 到 `Game` 下游戏程序旁。已通过游戏内验证 |
| `XeMenu-0.7.0-rc.1-me3-x64.zip` | 移出直放版，用 me3 加载随包的 `XeMenu.me3`。独立测试通过，单独进入游戏待验证 |

测试环境为 Iris Xe `8086:46A6`、驱动 `32.0.101.7092`、游戏 `1.3.3.0`。两轮游戏均由直放版处理并完成光照回读。第二轮验证了 me3 能避免重复接管。普通命令快速缓存已登记，实际帧率变化未测量。

[中文安装与卸载](https://github.com/cygo-cpu/XeMenu/blob/v0.7.0-rc.1/README.md) · [测试记录](https://github.com/cygo-cpu/XeMenu/blob/v0.7.0-rc.1/docs/TESTING.md)

## English

Addresses the Intel Iris Xe startup crash and red halos in ELDEN RING NIGHTREIGN. Local lighting and shadows may be reduced. No separate 525 mod is needed.

- **Standalone** is the recommended download. Place `d3d12.dll` next to the game executable in `Game`. Verified in game.
- **me3** is experimental. Remove the standalone copy first and load `XeMenu.me3`. Isolated loader tests passed. In the mixed in-game session, me3 detected the standalone DLL and yielded to it. A separate me3-only playtest is pending.

Use one loader in an existing offline setup. Back up your files and saves first. The DLLs are unsigned. Check the ZIP against `SHA256SUMS.txt` and keep security software enabled. The CPU improvements were measured in isolation. No in-game FPS gain is claimed.

[English installation guide](https://github.com/cygo-cpu/XeMenu/blob/v0.7.0-rc.1/README.en.md) · [Test results](https://github.com/cygo-cpu/XeMenu/blob/v0.7.0-rc.1/docs/TESTING.md)
