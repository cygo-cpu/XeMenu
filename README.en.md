# XeMenu

**Intel Iris Xe compatibility fixes for ELDEN RING NIGHTREIGN** · Windows x64 · [简体中文](README.md)

XeMenu addresses a white-screen crash at startup and intense red halos around characters, lights and objects. A single DLL provides both fixes without a driver downgrade.

## Download

**[Download XeMenu 0.7 for Windows x64](https://github.com/cygo-cpu/XeMenu/releases/download/v0.7/XeMenu-0.7-x64.zip)** · [Release notes and checksum](https://github.com/cygo-cpu/XeMenu/releases/tag/v0.7)

Extract the archive and choose one loader. Both folders contain the same fixes.

| Folder | How to load |
| --- | --- |
| `Standalone` | Place `d3d12.dll` beside the game executable |
| `me3` | Open `XeMenu.me3` with me3 to load `XeMenu.dll` |

> [!IMPORTANT]
> For offline play only. Close the game and back up your saves before installing. Online play with mods can put your account at risk. If Easy Anti-Cheat reports an error or an “Untrusted system file” warning, exit and check your setup.

## Installation

### Option 1 · Standalone

Browse the local game files in Steam and open the `Game` folder containing `nightreign.exe`. Back up any existing `d3d12.dll` outside the game directory. Copy `Standalone/d3d12.dll` next to `nightreign.exe`. Keep it out of Windows system folders.

**Offline launch** — The DLL does not change the game's online settings. Keep your existing offline setup if you have one. For a manual offline setup, follow these steps.

1. Check that `start_protected_game.exe` is the original launcher. Rename it to `start_protected_game_original.exe` and keep that backup. If a backup already exists, check your files before proceeding. Never overwrite the backup.
2. Make a copy of `nightreign.exe`. Rename **only the copy** to `start_protected_game.exe`. Keep the original `nightreign.exe` in place.
3. Start through Steam and play offline only. This setup runs the game without the original Easy Anti-Cheat launcher.

**Removal and restoration** — Close the game and move XeMenu's `d3d12.dll` out of the game directory. If you used the manual method, move the renamed game copy out and restore the original launcher as `start_protected_game.exe`. Before returning to official online play, restore the original files and verify game integrity in Steam.

### Option 2 · me3

me3 includes an offline launch option. Both [bundled profiles](profiles/XeMenu.me3) set `start_online = false` to prevent connections to official multiplayer matchmaking servers. No manual executable renaming is needed. See the [me3 configuration reference](https://github.com/garyttierney/me3/blob/main/docs/configuration-reference.md).

1. If switching from standalone, close the game, move XeMenu's `d3d12.dll` out of `Game` and restore the original launcher if you renamed it.
2. Extract the `me3` folder separately. Keep `XeMenu.dll` beside the two profiles.
3. Open `XeMenu.me3` with me3 for the default save, or `XeMenu-Test.me3` for the separate `Xe05Test.sl2` save. Choose one profile.

For a custom profile, follow the [example](profiles/XeMenu.me3) to register `XeMenu.dll` as an early native module. To uninstall, exit the game and disable the profile or remove its native module.

## How it works

- **Startup** — When a device reports no mesh shader support and the game requests a particular `DISPATCH_MESH` indirect command signature, XeMenu creates a marked placeholder. The `ExecuteIndirect` guard blocks accidental submission of that object. The original feature level is preserved. XeMenu cannot emulate mesh shaders, so content requiring a real mesh dispatch may be missing.
- **Red lighting** — After the game decompresses its resources, XeMenu adjusts local lighting settings in memory for all five quality presets. Some local lights and shadows may be reduced. Game archives on disk stay unchanged.
- **CPU overhead** — XeMenu tracks up to eight ordinary signatures and retires entries when their owners release them. A cache hit avoids a private data query. Misses still go through the marker check. The plugin also reduces repeated log writes and bookkeeping for unrelated data. [CPU measurements](docs/PERFORMANCE.zh-CN.md) cover individual callbacks, with no in-game FPS claim.

## Logs and feedback

Open `%LOCALAPPDATA%\XeMenu\XeMenu.log` and locate the most recent `XeMenu v0.7` session.

| Entry | Meaning |
| --- | --- |
| `MESH_GUARDED` with `hr=00000000` | A placeholder was created for the target signature |
| `LIGHT APPLIED` and `LIGHT READBACK mode=2 matched=5/5` | The five lighting rows were updated and verified. `LIGHT READY` only indicates initialization |
| `ordinary_signature ... fast=1` | A normal signature was registered for the fast path |
| `STANDALONE_PRESENT` | Both loaders are present and the standalone DLL owns the fixes |
| `LIGHT REFUSED`, `LIGHTING_UNAVAILABLE` or `LIGHT PREMODIFIED` | Check the game build, decoder and lighting table. The startup guard may still operate |
| `MESH_EXECUTION_SKIPPED` | A placeholder submission was blocked. Check the scene for missing effects |

The DLLs are unsigned. If security software flags a file, stop using it, keep protection enabled and verify the source and checksum. When [reporting a problem](https://github.com/cygo-cpu/XeMenu/issues/new), include the GPU, driver, game version, loader, reproduction steps and relevant log lines. Remove account details, usernames, private paths and save information.

## Test environment and future research

Windows 11 · Intel Iris Xe `8086:46A6` · Driver `32.0.101.7092` · Game `1.3.3.0`. The lighting adjustment checks the executable and decoder library against known file hashes. A game update may leave this part inactive.

Targeted replacement of `R11G11B10_FLOAT` lighting targets with `R16G16B16A16_FLOAT` might preserve more local lighting and shadows at a higher memory and bandwidth cost. Whether the format causes the red artifacts remains unconfirmed. XeMenu 0.7 keeps the original formats.

[Testing](docs/TESTING.md) · [Build instructions](BUILD.md) · [Changelog](CHANGELOG.md)

## Credits and references

XeMenu began on **December 24, 2026**. The first local crash investigation and the XeMenu 0.1 startup fix were completed that day. The following projects contributed ideas, evidence or useful comparisons.

- **Bonavie20 · [Nightreign No Red artifacts, Nexus #525](https://www.nexusmods.com/eldenringnightreign/mods/525)** helped identify local lighting as a way to remove red halos while retaining outdoor sunlight. XeMenu implements its own in-memory parameter adjustment and ships none of the mod's files.
- **wgpu · [Issue #8296](https://github.com/gfx-rs/wgpu/issues/8296) and [fix #8297](https://github.com/gfx-rs/wgpu/pull/8297)** documented an access violation during device creation on Iris Xe. Checking mesh shader support before creating the mesh signature fixed the problem. See the [wgpu-hal 27.0.2 release notes](https://github.com/gfx-rs/wgpu/releases/tag/v27.0.2).
- **NVIDIA NVRHI · [Issue #137](https://github.com/NVIDIA-RTX/NVRHI/issues/137)** traced an Intel driver crash to unconditional creation of a `DISPATCH_MESH` signature. An Alder Lake Iris Xe user reported that gating creation on hardware support restored initialization.
- **[kartiiyy](https://www.youtube.com/@kartiiyy)** shared Iris Xe game fixes and tests that informed the investigation of resource formats, shaders and ways to preserve the original lighting.
- **tuffee88 · [d3d12ProxyEdrDx11_0](https://github.com/tuffee88/d3d12ProxyEdrDx11_0)** demonstrated local `d3d12.dll` forwarding and device creation interception. That project adjusts the requested feature level. XeMenu handles command signatures.
- **thahright · [Intel Iris Xe White Screen Crash Fix, Nexus #1082](https://www.nexusmods.com/eldenringnightreign/mods/1082)** provided a comparison for the same startup crash. Version 1, published December 28, 2026, targets `8086:9A49` with driver `32.0.101.6632` and Mesh Shader Tier 0. Those checks exclude the XeMenu test machine. Static inspection found a regular `DISPATCH` placeholder and no apparent downstream `ExecuteIndirect` guard for it. If later submitted, the placeholder could be interpreted as a compute dispatch. This risk was not reproduced in game.
