# Build XeMenu 0.7

Windows x64. Tested with Python 3.12, llvm-mingw UCRT x86_64 and Clang 19.1.7. The Windows headers and import libraries are from llvm-mingw. The scripts use the Python standard library and do not download dependencies. Choose new or empty output directories for each build.

## Production

Run these commands from the repository root with llvm-mingw on PATH. An absolute compiler path can be supplied using `--compiler`.

```powershell
python -I build.py --output build
python -I package.py --input build --output dist
```

The builder runs compile-time tests and creates `build/Standalone/d3d12.dll` and `build/me3/XeMenu.dll`. The packager writes one archive, `dist/XeMenu-0.7-x64.zip`. It contains separate Standalone and me3 folders, a bilingual quick start, and a SHA-256 manifest of the included files. Publish the one ZIP and include the archive digest in the release notes. GitHub automatically offers source archives separately.

For a local reproducibility check, run the builder again in a different empty output directory and compare the DLL hashes. Identical tools and inputs matter. The repository contains no locally compiled executable.

## Isolated tests

```powershell
python -I build.py --test-build --output checks
.\checks\roundtrip.exe
.\checks\Standalone\xe-check.exe
.\checks\me3\xe-check.exe
.\checks\both\xe-check.exe
.\checks\both\xe-check.exe standalone-first
```

The build script never runs the generated programs. The test-only DLLs recognize the local xe-check.exe fixture. Production DLLs do not recognize this fixture. Each graphics test requires an Intel 8086:46A6 adapter and a usable D3D12 runtime. The test records commands on local lists without submitting GPU work or launching the game. The lighting callback test exercises a synthetic resource and stub decoder only. Test outputs must never be distributed as the release binaries.

The optional read-only host test accepts paths to the ordinary game image, an existing verified alternate copy, a different file and an inert, same-size negative fixture. It does not launch any of these files. Skip this check if a fixture is unavailable. Do not rename a protected launcher.

## Implementation notes

- `src/XeMenu.cpp` contains common device checks and graphics callbacks. Only the standalone build forwards Direct3D exports to the system runtime. Only the me3 build exports the native mod entry point.
- `src/LocalLight.cpp` installs the local resource callback during startup. `src/lighting.hpp` checks the BND4 directory, PC parameter type, row layout, ranges and input values before changing an in-memory buffer.
- The standalone path initializes on first successful device creation, outside DllMain. One observed game session showed a gap between D3D12 initialization and the first complete parameter decode. That observation is not a timing guarantee.
- The game and codec must match their known file digests. Lighting registration requires a writable, existing named import belonging to the verified image. No hot-loading or live updates are supported. Both builds pin the callbacks for the process lifetime.
- The game-directory version takes priority when both integrated versions are present. An older 0.4 proxy can trigger a migration path that leaves its graphics callbacks alone. Use one integrated build for normal operation.

Review the code and SDK conventions before porting to other versions. A matching filename alone cannot establish compatibility. Do not remove the version and layout checks to force an update.

## CPU and lifetime tests

The standard test build includes perf.exe. Run `./checks/perf.exe --stress` to test lifetime, fallback and parallel object construction. Run `./checks/perf.exe` for CPU-only timing. Requires the test machine's Intel 8086:46A6 and D3D12. No graphics queue submissions or game launches. The benchmark calls the source functions directly with a counting sink instead of the driver submission path. It uses real command signatures, a stub decoder and an in-memory logging stub.

For the previous-version control, keep the 0.6 source in a sibling directory named XeMenu06 and use the same 0.7 harness. Keep the binary in a folder without any proxy DLL. The default benchmark is built with the same optimization settings.

```powershell
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -static "-Wl,--no-insert-timestamp" -DXEMENU_ME3 -I../XeMenu06/src tests/performance.cpp ../XeMenu06/src/slots.cpp -o checks/perf06.exe -ld3d12 -ldxgi -ldxguid -lbcrypt
```

See [method and results](docs/PERFORMANCE.zh-CN.md) and [raw timings](docs/timings.csv). Run the two binaries in alternating order. The final field of each sample line is the elapsed time per call in nanoseconds.
