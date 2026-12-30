#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "bridge.hpp"
#include <cwchar>
#include <cstdarg>
#include <cstdio>
#include <cstring>
extern "C" IMAGE_DOS_HEADER __ImageBase;
namespace xe {
wchar_t logpath[1024]{};
SRWLOCK guard = SRWLOCK_INIT;
void record(const char* fmt, ...) {
    if (!*logpath)
        return;
    DWORD err = GetLastError();
    char line[512];
    int n = snprintf(line, sizeof(line), "%llu ", (unsigned long long)GetTickCount64());
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line + n, sizeof(line) - n - 3, fmt, ap);
    va_end(ap);
    size_t len = strlen(line);
    line[len++] = '\r';
    line[len++] = '\n';
    AcquireSRWLockExclusive(&guard);
    HANDLE h = CreateFileW(logpath, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                           OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h != INVALID_HANDLE_VALUE) {
        DWORD w;
        WriteFile(h, line, (DWORD)len, &w, nullptr);
        CloseHandle(h);
    }
    ReleaseSRWLockExclusive(&guard);
    SetLastError(err);
}
bool openLog(bool testing) {
    wchar_t local[840]{};
    DWORD len = 0;
    if (testing) {
        len = GetModuleFileNameW(reinterpret_cast<HMODULE>(&__ImageBase), logpath, 980);
        if (!len || len >= 980 ||
            !wcsrchr(logpath, L'\\')) {
            logpath[0] = 0;
            return false;
        }
        wcscpy(wcsrchr(logpath, L'\\') + 1, L"test.log");
    } else {
        len = GetEnvironmentVariableW(L"LOCALAPPDATA", local, 840);
        if (!len || len >= 840)
            return false;
        swprintf(logpath, 1024, L"%ls\\XeMenu", local);
        if (!CreateDirectoryW(logpath, nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) {
            logpath[0] = 0;
            return false;
        }
        wcscat(logpath, L"\\XeMenu.log");
    }
    return true;
}
} // namespace xe
