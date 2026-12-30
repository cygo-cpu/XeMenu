## XeMenu 0.7.1

**[下载 XeMenu-0.7.1-x64.zip](https://github.com/cygo-cpu/XeMenu/releases/download/v0.7.1/XeMenu-0.7.1-x64.zip)** · Windows x64 · 仅限离线游玩

本次更新扩大了《艾尔登法环 黑夜君临》启动白屏闪退和红影修复的适用范围。

- **启动修复**　移除显卡厂商、型号和名称限制，按设备报告的 Mesh Shader 能力判断是否需要保护。游戏请求的 Direct3D 功能级别保持不变。
- **红影修复**　取消对游戏和解压库固定哈希的要求，改为检查实际解压接口和光照参数表。两项修复独立启用。
- **日志**　新增 `FEATURES`，分别记录启动保护与光照回调的注册状态。

解压后任选一种方式。升级时替换原先使用的 DLL 即可。

- **Standalone**　将 `Standalone/d3d12.dll` 放在 `nightreign.exe` 旁，按[离线启动说明](https://github.com/cygo-cpu/XeMenu/blob/v0.7.1/README.md)运行。
- **me3**　直接导入 `me3/XeMenu.dll`，也可打开随包的 `XeMenu.me3`。

0.7.1 已通过[独立测试](https://github.com/cygo-cpu/XeMenu/blob/v0.7.1/docs/TESTING.md)，尚未进行游戏内验证。其他显卡和游戏版本的兼容性仍待确认。光照修复可能减少部分局部光源和阴影。

## English

**[Download XeMenu-0.7.1-x64.zip](https://github.com/cygo-cpu/XeMenu/releases/download/v0.7.1/XeMenu-0.7.1-x64.zip)** · Windows x64 · Offline play only

This update lets more players try the startup crash and red lighting fixes for ELDEN RING NIGHTREIGN.

- **Startup** — XeMenu now checks Mesh Shader support on each GPU without filtering by vendor, model or name. The game still requests its original Direct3D feature level.
- **Lighting** — XeMenu checks the loaded decoder and lighting table instead of requiring specific game and decoder file hashes. The two fixes can now run independently.
- **Logs** — The new `FEATURES` line shows whether each fix registered.

Choose one loader. If you already use XeMenu, replace the DLL you currently use.

- **Standalone** — Place `Standalone/d3d12.dll` next to `nightreign.exe` and follow the [offline setup guide](https://github.com/cygo-cpu/XeMenu/blob/v0.7.1/README.en.md).
- **me3** — Import `me3/XeMenu.dll` directly or open the bundled `XeMenu.me3` profile.

Version 0.7.1 passed [isolated tests](https://github.com/cygo-cpu/XeMenu/blob/v0.7.1/docs/TESTING.md). It has yet to be tested in-game. Compatibility with other GPUs and game builds remains unconfirmed. The lighting fix may reduce some local lighting and shadows.

**SHA-256 · XeMenu-0.7.1-x64.zip**

```text
92f6649230a6e85b1738c404c56c8d92a543097b5e4bd75b8aef9329a8d961e2
```
