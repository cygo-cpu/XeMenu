# Changelog

## 0.7.1

- Evaluate Mesh Shader support per hardware adapter, including Intel UHD and non-Intel models. The probe no longer requires feature level 12_1. The game still requests its own feature level.
- Decide lighting and startup independently. Check the live decoder import and decoded PC lighting table instead of comparing game and codec file digests against one build.
- Identify the optional alternate game copy by comparison with its sibling game file. Leave unrelated launchers alone.
- Report adapter IDs, probe results and registration for each feature. Allow startup even if diagnostics cannot be opened.

## 0.7

- Ship one Windows x64 ZIP with separate Standalone and me3 folders, offline profiles and a checksum manifest.
- Include the D3D12 startup guard and the in-memory local lighting fix in both loaders.
- Track up to eight ordinary command signatures. Retire entries when their owners release the lifetime marker and keep the original marker check on a miss.
- Preserve submission counters while reducing repeated logging and work after unrelated resource decodes.
- Document offline setup, restoration, [technical checks](docs/TESTING.md) and [research credits](README.en.md).

## Earlier development

- 0.6 combined the startup and lighting fixes in each loader.
- 0.5c.1 adjusted five rows of the PC lighting table in memory.
- 0.4 supported standalone and me3 startup guards.
