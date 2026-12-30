#pragma once
#include <windows.h>
#include <bcrypt.h>
#include <cstring>
#include <cwchar>

// The alternate name is accepted only when the file is the known 1.3.3.0
// Nightreign game image. A stock launcher or another program must never match.
namespace xehost {
enum class Kind { Other, Game, VerifiedCopy, Test };

inline bool verifiedGameImage(const wchar_t* path) {
    constexpr LONGLONG expectedSize = 118835320;
    static constexpr BYTE expectedDigest[32] = {
        0x95, 0x45, 0xe8, 0x73, 0x29, 0x19, 0xbb, 0x6a, 0x63, 0x90, 0x4c, 0xb7, 0x32, 0x23, 0x64, 0x1b,
        0x3c, 0x4f, 0x9a, 0x67, 0x86, 0x9b, 0xe5, 0x72, 0x26, 0x12, 0xac, 0xca, 0x41, 0x3e, 0x8b, 0x3a};
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr,
                              OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    LARGE_INTEGER size{};
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    bool ok = GetFileSizeEx(file, &size) && size.QuadPart == expectedSize &&
              BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) >= 0 &&
              BCryptCreateHash(alg, &hash, nullptr, 0, nullptr, 0, 0) >= 0;
    BYTE buf[16384], digest[32]{};
    LONGLONG total = 0;
    while (ok && total < expectedSize) {
        DWORD n = 0;
        ok = ReadFile(file, buf, sizeof(buf), &n, nullptr) && n && BCryptHashData(hash, buf, n, 0) >= 0;
        total += n;
    }
    ok = ok && total == expectedSize && BCryptFinishHash(hash, digest, sizeof(digest), 0) >= 0 &&
         !std::memcmp(digest, expectedDigest, sizeof(digest));
    if (hash)
        BCryptDestroyHash(hash);
    if (alg)
        BCryptCloseAlgorithmProvider(alg, 0);
    CloseHandle(file);
    return ok;
}

inline Kind classify(const wchar_t* path) {
    if (!path || !*path)
        return Kind::Other;
    const wchar_t* sep = std::wcsrchr(path, L'\\');
    if (!sep)
        return Kind::Other;
    const wchar_t* name = sep + 1;
    if (!_wcsicmp(name, L"nightreign.exe"))
        return Kind::Game;
#ifdef XEMENU_TESTING
    if (!_wcsicmp(name, L"xe-check.exe"))
        return Kind::Test;
#endif
    if (!_wcsicmp(name, L"start_protected_game.exe") && verifiedGameImage(path))
        return Kind::VerifiedCopy;
    return Kind::Other;
}

// me3 may load its copy after the application has already imported XeMenu's
// local d3d12.dll. Only one of the two should register graphics callbacks.
inline HMODULE standaloneLoaded(const wchar_t* path) {
    const wchar_t* sep = std::wcsrchr(path, L'\\');
    if (!sep)
        return nullptr;
    const size_t n = static_cast<size_t>(sep + 1 - path);
    wchar_t sibling[1056]{};
    if (n + 10 >= 1056)
        return nullptr;
    std::wmemcpy(sibling, path, n);
    std::wcscpy(sibling + n, L"d3d12.dll");
    HMODULE h = GetModuleHandleW(sibling);
    return h && GetProcAddress(h, "XeMenuCovers") && GetProcAddress(h, "XeMenuCount") &&
                   GetProcAddress(h, "XeMenuInit")
               ? h
               : nullptr;
}
} // namespace xehost
