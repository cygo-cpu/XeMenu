# XeMenu

**Offline Intel Iris Xe compatibility fixes for ELDEN RING NIGHTREIGN** · Windows x64 · [简体中文](README.md)

XeMenu addresses a white-screen crash during startup and intense red halos around characters and light sources. Both fixes ship in a single DLL. No driver downgrade or separate lighting mod is required.

> [!IMPORTANT]
> Use an existing offline mod setup. XeMenu does not put the game into offline mode. Avoid online play and protected launchers. Leave Windows system files intact. Back up saves and existing mods before testing.

## Download 0.7.0-rc.1

[Prerelease notes](https://github.com/cygo-cpu/XeMenu/releases/tag/v0.7.0-rc.1) · [SHA-256 checksums](https://github.com/cygo-cpu/XeMenu/releases/download/v0.7.0-rc.1/SHA256SUMS.txt)

**Choose one archive.** Each includes both fixes. GitHub's automatic source archives are for developers.

| Download | Installation | Verification |
| --- | --- | --- |
| [Standalone · recommended](https://github.com/cygo-cpu/XeMenu/releases/download/v0.7.0-rc.1/XeMenu-0.7.0-rc.1-Standalone-x64.zip) | Place `d3d12.dll` in the game folder | Verified in game |
| [me3 · experimental](https://github.com/cygo-cpu/XeMenu/releases/download/v0.7.0-rc.1/XeMenu-0.7.0-rc.1-me3-x64.zip) | Load `XeMenu.dll` with me3 | Passed isolated tests and yielded to the standalone loader in game. An independent in-game run is still pending |

Tested on Windows 11, Intel Iris Xe `8086:46A6`, driver `32.0.101.7092` and game version `1.3.3.0`. Other hardware, driver and game combinations remain unverified. Lighting edits require a verified executable and decoder library.

## Install or remove

Close the game. Disable older XeMenu, XeLight, XeLocalLight, 525 and other overrides of the same lighting table. Back up existing DLLs outside the game folder.

### Standalone

1. Browse the local game files in Steam and open `Game`.
2. Copy only `d3d12.dll` next to `nightreign.exe`. Never place this file in a Windows system directory.
3. Use your existing offline launch method. To uninstall, close the game and remove this copy. Restore previous files as needed.

### me3

1. Remove the XeMenu copy of `d3d12.dll` from `Game`. Extract to a separate folder and keep `XeMenu.dll` beside the two profiles.
2. Load `XeMenu.me3` with me3 for your default save, or `XeMenu-Test.me3` for the separate `Xe05Test.sl2` save. Choose one profile.
3. For custom profiles, add the native DLL and enable early loading. See the [example profile](profiles/XeMenu.me3). To uninstall, disable the profile or remove its native module.

## Check your log

Open `%LOCALAPPDATA%\XeMenu\XeMenu.log` and locate the latest `XeMenu v0.7.0-rc.1` run. Group entries by the process ID in the startup header.

| Entry | Meaning |
| --- | --- |
| `MESH_GUARDED` with `hr=00000000` | A marked placeholder was created for the known startup request |
| `LIGHT APPLIED` and `LIGHT READBACK mode=2 matched=5/5` | All five quality rows were edited and verified. `LIGHT READY` alone only indicates initialization |
| `ordinary_signature ... fast=1` | A normal signature was registered for the fast path. A cache miss retains the marker check |
| `STANDALONE_PRESENT` | me3 yielded to the standalone loader. Remove that DLL before testing me3 alone |
| `LIGHT REFUSED`, `LIGHTING_UNAVAILABLE` or `LIGHT PREMODIFIED` | Check the game build, decoder and lighting overrides. The startup guard can still operate |
| `MESH_EXECUTION_SKIPPED` | A placeholder submission was blocked. Check for missing effects and report the scene |

## Limitations and support

The startup guard handles a known single-argument `DISPATCH_MESH` signature on devices without mesh support. It preserves the feature level and cannot emulate mesh shaders. If the game needs real mesh dispatch, rendering may be incomplete.

The in-memory lighting adjustment can reduce local lighting and shadows. It leaves game archives unchanged. The lower CPU cost of the common signature and resource checks has been measured in isolation. In-game FPS gains have not been measured.

The DLLs are unsigned. If security software flags a file, stop using it, verify the source and checksum, and keep protection enabled.

When [reporting an issue](https://github.com/cygo-cpu/XeMenu/issues/new), include game version, GPU ID, driver, loader, reproduction steps and relevant log lines. Remove usernames, account IDs, private paths and save details.

[Testing and limits](docs/TESTING.md) · [CPU measurements](docs/PERFORMANCE.zh-CN.md) · [Build instructions](BUILD.md) · [Changelog](CHANGELOG.md)

## Future research

Targeted replacement of `R11G11B10_FLOAT` lighting targets with `R16G16B16A16_FLOAT` might preserve more local lighting and shadow detail at a higher memory and bandwidth cost. Whether the format causes the red artifacts in NIGHTREIGN remains unconfirmed. This release keeps the original formats.

[No Red artifacts](https://www.nexusmods.com/eldenringnightreign/mods/525) helped guide the lighting investigation. XeMenu ships without that mod, game assets or third-party launchers.
