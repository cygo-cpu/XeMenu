# Changelog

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
