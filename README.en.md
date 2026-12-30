# XeMenu

**Intel Iris Xe compatibility fixes for ELDEN RING NIGHTREIGN** · Windows x64 · [简体中文](README.md)

XeMenu addresses a white-screen crash at startup and intense red halos around characters, lights and objects.

## Download

**[Download XeMenu 0.7.1 for Windows x64](https://github.com/cygo-cpu/XeMenu/releases/download/v0.7.1/XeMenu-0.7.1-x64.zip)** · [Release notes and checksum](https://github.com/cygo-cpu/XeMenu/releases/tag/v0.7.1)

Extract the archive and choose one loader. Both folders contain the same fixes.

| Folder | How to load |
| --- | --- |
| `Standalone` | Place `d3d12.dll` beside the game executable |
| `me3` | Import `XeMenu.dll` directly or open the bundled `XeMenu.me3` profile |

> [!IMPORTANT]
> For offline play only. Close the game and back up your saves before installing. If Easy Anti-Cheat reports an error or an “Untrusted system file” warning, exit and check your setup.

## Installation

### Option 1 · Standalone

Browse the local game files in Steam and open the `Game` folder containing `nightreign.exe`. Back up any existing `d3d12.dll` outside the game directory. Copy `Standalone/d3d12.dll` next to `nightreign.exe`. Keep it out of Windows system folders.

**Offline launch** — The DLL does not change the game's online settings. Keep your existing offline setup if you have one. For a manual offline setup, follow these steps.

1. Check that `start_protected_game.exe` is the original launcher. Rename it to `start_protected_game_original.exe` and keep that backup. If a backup already exists, check your files before proceeding. Never overwrite the backup.
2. Make a copy of `nightreign.exe`. Rename **only the copy** to `start_protected_game.exe`. Keep the original `nightreign.exe` in place.
3. Start through Steam and play offline only. This setup runs the game without the original Easy Anti-Cheat launcher.

**Removal and restoration** — Close the game and move XeMenu's `d3d12.dll` out of the game directory. If you used the manual method, move the renamed game copy out and restore the original launcher as `start_protected_game.exe`. Before returning to official online play, restore the original files and verify game integrity in Steam.

### Option 2 · me3

me3 supports offline play without renaming game files. Choose either method.

- **Import the DLL directly.** Add `me3/XeMenu.dll` as a native module in your existing me3 profile. The bundled `.me3` files are optional.
- **Use a bundled profile.** Open [`XeMenu.me3`](profiles/XeMenu.me3) for the default save or [`XeMenu-Test.me3`](profiles/XeMenu-Test.me3) for the separate `Xe05Test.sl2` save. Both profiles set `start_online = false`. See the [me3 configuration reference](https://github.com/garyttierney/me3/blob/main/docs/configuration-reference.md).

To uninstall, close the game and remove the imported module or disable the profile.

## How it works

Starting with 0.7.1, XeMenu checks each GPU's reported Mesh Shader support, so owners of other GPU models can try the fix. The lighting fix runs independently and can work across updates if the decoder interface and lighting table layout remain compatible.

- **Startup** — When a device reports no mesh shader support and the game requests a particular `DISPATCH_MESH` indirect command signature, XeMenu creates a marked placeholder. The `ExecuteIndirect` guard blocks accidental submission of that object. The original feature level is preserved.
- **Red lighting** — After the game decompresses its resources, XeMenu adjusts lighting settings in memory. Some local lights and shadows may be reduced. Game archives on disk stay unchanged.
- **CPU overhead** — XeMenu tracks up to eight ordinary signatures and retires entries when their owners release them. A cache hit avoids a private data query. Misses still go through the marker check. The plugin also reduces repeated log writes and bookkeeping for unrelated data.

## Logs and feedback

Open `%LOCALAPPDATA%\XeMenu\XeMenu.log` and locate the most recent `XeMenu v0.7.1` session.

| Entry | Meaning |
| --- | --- |
| `FEATURES mesh_guard=… lighting_registered=…` | The two values show initialization separately. Check the entries below for actual use. |
| `MESH_GUARDED` with `hr=00000000` | A placeholder was created for the target signature |
| `LIGHT APPLIED` and `LIGHT READBACK mode=2 matched=5/5` | The five lighting rows were updated and verified. `LIGHT READY` only indicates initialization |
| `ordinary_signature ... fast=1` | A normal signature was registered for the fast path |
| `STANDALONE_PRESENT` | Both loaders are present and the standalone DLL owns the fixes |
| `LIGHT REFUSED`, `LIGHTING_UNAVAILABLE` or `LIGHT PREMODIFIED` | Check the game build, decoder and lighting table. The startup guard may still operate |
| `MESH_EXECUTION_SKIPPED` | A placeholder submission was blocked. Check the scene for missing effects |

The DLLs are unsigned. If security software flags a file, stop using it, keep protection enabled and verify the source and checksum. When [reporting a problem](https://github.com/cygo-cpu/XeMenu/issues/new), include the GPU, driver, game version, loader, reproduction steps and relevant log lines. Remove account details, usernames, private paths and save information.

## Test environment and future research

The original 0.7 game tests used Windows 11, Intel Iris Xe `8086:46A6`, driver `32.0.101.7092` and game `1.3.3.0`. Testing of 0.7.1 so far is limited to isolated checks. GPU brand, model and game file hashes no longer determine eligibility. Lighting depends on the actual decoder binding and the PC table layout.

Targeted replacement of `R11G11B10_FLOAT` lighting targets with `R16G16B16A16_FLOAT` might preserve more local lighting and shadows at a higher memory and bandwidth cost. Whether the format causes the red artifacts remains unconfirmed. XeMenu 0.7.1 keeps the original formats.

Future ports to other games would need to check for actual mesh shader draws. A placeholder signature cannot perform those draws, so objects that depend on them could be missing in those games.

[Testing](docs/TESTING.md) · [Build instructions](BUILD.md) · [Changelog](CHANGELOG.md)

## Credits and references

XeMenu began on **December 24, 2026**. The first local crash investigation and the XeMenu 0.1 startup fix were completed that day. The following projects contributed ideas, evidence or useful comparisons.

- **Bonavie20 · [Nightreign No Red artifacts, Nexus #525](https://www.nexusmods.com/eldenringnightreign/mods/525)** helped identify local lighting as a way to remove red halos while retaining outdoor sunlight. XeMenu implements its own in-memory parameter adjustment and ships none of the mod's files.
- **wgpu · [Issue #8296](https://github.com/gfx-rs/wgpu/issues/8296) and [fix #8297](https://github.com/gfx-rs/wgpu/pull/8297)** documented an access violation during device creation on Iris Xe. Checking mesh shader support before creating the mesh signature fixed the problem. See the [wgpu-hal 27.0.2 release notes](https://github.com/gfx-rs/wgpu/releases/tag/v27.0.2).
- **NVIDIA NVRHI · [Issue #137](https://github.com/NVIDIA-RTX/NVRHI/issues/137)** traced an Intel driver crash to unconditional creation of a `DISPATCH_MESH` signature. An Alder Lake Iris Xe user reported that gating creation on hardware support restored initialization.
- **[kartiiyy](https://www.youtube.com/@kartiiyy)** shared Iris Xe game fixes and tests that informed the investigation of resource formats, shaders and ways to preserve the original lighting.
- **tuffee88 · [d3d12ProxyEdrDx11_0](https://github.com/tuffee88/d3d12ProxyEdrDx11_0)** demonstrated local `d3d12.dll` forwarding and device creation interception. That project adjusts the requested feature level. XeMenu handles command signatures.
- **thahright · [Intel Iris Xe White Screen Crash Fix, Nexus #1082](https://www.nexusmods.com/eldenringnightreign/mods/1082)** provided a comparison for the same startup crash. Version 1, published December 28, 2026, targets `8086:9A49` with driver `32.0.101.6632` and Mesh Shader Tier 0. Those checks exclude the XeMenu test machine.
