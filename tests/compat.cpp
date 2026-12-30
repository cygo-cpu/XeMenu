// Isolated test. The linked decoder is our test stub. Inspect the import
// without changing it. No game or third-party library is required.
#include <XeMenu.cpp>
#include <LocalLight.cpp>

bool xe::openLog(bool) { return false; }
void xe::record(const char*, ...) {}
extern "C" __declspec(dllimport) S WINAPI OodleLZ_Decompress(
    const void*, S, void*, S, int, int, int, void*, S, void*, void*, void*, S, int);

static_assert(needsMeshGuard(S_OK, D3D12_MESH_SHADER_TIER_NOT_SUPPORTED));
static_assert(!needsMeshGuard(S_OK, D3D12_MESH_SHADER_TIER_1));
static_assert(!needsMeshGuard(E_INVALIDARG, D3D12_MESH_SHADER_TIER_NOT_SUPPORTED));
static_assert(!needsMeshGuard(E_FAIL, D3D12_MESH_SHADER_TIER_NOT_SUPPORTED));

int main() {
    for (int mode = 0; mode < 4; ++mode) {
        int lightCalls = 0, meshCalls = 0;
        const bool ok = startFeatures(false, [&] { ++lightCalls; return bool(mode & 1); },
                                             [&] { ++meshCalls; return bool(mode & 2); });
        if (!ok || lightCalls != 1 || meshCalls != 1)
            return 1;
    }
    std::puts("PASS independent startup and lighting in all 4 combinations");
    const auto exe = GetModuleHandleW(nullptr);
    const auto codec = GetModuleHandleW(L"oo2core_9_win64.dll");
    if (!exe || !codec || OodleLZ_Decompress(nullptr, 0, nullptr, 0, 0, 0, 0, nullptr, 0,
                                              nullptr, nullptr, nullptr, 0, 0) != 71)
        return 2;
    auto proc = GetProcAddress(codec, "OodleLZ_Decompress");
    if (!proc || !mappedRange(codec, std::bit_cast<void*>(proc), 1, true) ||
        mappedRange(exe, std::bit_cast<void*>(proc), 1, true) ||
        mappedRange(exe, exe, 1, true) || mappedRange(exe, nullptr, 1))
        return 3;
    Decoder want = std::bit_cast<Decoder>(proc);
    auto slot = lightingImport(exe, want);
    if (!slot || std::memcmp(slot, &want, sizeof(want)) ||
        lightingImport(exe, onDecode) || lightingImport(exe, nullptr) ||
        lightingImport(codec, want) || lightingImport(nullptr, want))
        return 4;
    std::puts("PASS unlisted test image and stub decoder, wrong address and owner rejected");
    return 0;
}
