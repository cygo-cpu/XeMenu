#define WIN32_LEAN_AND_MEAN
#include "host.h"
#include <cstdio>

int wmain(int argc, wchar_t** argv) {
    using namespace xehost;
    if (argc != 3) {
        std::puts("Args: alternate-path match|reject");
        return 2;
    }
    const bool match = !std::wcscmp(argv[2], L"match");
    if (!match && std::wcscmp(argv[2], L"reject"))
        return 2;
    bool pass = true;
    auto check = [&](const char* name, bool result) {
        std::printf("%s %s\n", result ? "PASS" : "FAIL", name);
        pass = pass && result;
    };
    check(match ? "matching game copy" : "different or missing game copy",
          classify(argv[1]) == (match ? Kind::VerifiedCopy : Kind::Other));
    check("case insensitive", classify(L"C:\\example\\NIGHTREIGN.EXE") == Kind::Game);
    check("unrelated name rejected", classify(L"C:\\example\\other.exe") == Kind::Other);
    check("missing image rejected",
          classify(L"C:\\nonexistent-xe-test\\start_protected_game.exe") == Kind::Other);
    check("empty path rejected", classify(L"") == Kind::Other);
    return pass ? 0 : 1;
}
