#pragma once
#include <windows.h>
#include <cstring>
#include <cwchar>

namespace xehost {
enum class Kind { Other, Game, VerifiedCopy, Test };

// Only the optional offline copy needs a file comparison. No release-specific
// fingerprint or size list. An ordinary launcher is not a copy of the game.
inline bool identicalFiles(const wchar_t* left, const wchar_t* right) {
    struct File {
        HANDLE h;
        explicit File(const wchar_t* path)
            : h(CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr,
                            OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, nullptr)) {}
        ~File() {
            if (h != INVALID_HANDLE_VALUE)
                CloseHandle(h);
        }
        File(const File&) = delete;
        File& operator=(const File&) = delete;
    };
    File a(left), b(right);
    LARGE_INTEGER as{}, bs{};
    if (a.h == INVALID_HANDLE_VALUE || b.h == INVALID_HANDLE_VALUE ||
        !GetFileSizeEx(a.h, &as) || !GetFileSizeEx(b.h, &bs) ||
        as.QuadPart <= 0 || as.QuadPart != bs.QuadPart)
        return false;
    BYTE x[32768], y[32768];
    for (LONGLONG remaining = as.QuadPart; remaining > 0;) {
        DWORD gotA = 0, gotB = 0;
        const DWORD need = remaining < LONGLONG(sizeof(x)) ? DWORD(remaining) : DWORD(sizeof(x));
        if (!ReadFile(a.h, x, need, &gotA, nullptr) || gotA != need ||
            !ReadFile(b.h, y, need, &gotB, nullptr) || gotB != need || std::memcmp(x, y, need))
            return false;
        remaining -= need;
    }
    return true;
}

inline bool currentGameCopy(const wchar_t* path, const wchar_t* name) {
    wchar_t sibling[1024]{};
    constexpr wchar_t expected[] = L"nightreign.exe";
    const size_t prefix = size_t(name - path);
    if (prefix + _countof(expected) > _countof(sibling))
        return false;
    std::wmemcpy(sibling, path, prefix);
    std::wmemcpy(sibling + prefix, expected, _countof(expected));
    return identicalFiles(path, sibling);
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
    if (!_wcsicmp(name, L"start_protected_game.exe") && currentGameCopy(path, name))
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
