#define WIN32_LEAN_AND_MEAN
#include "host.h"
#include <cstdio>

int wmain(int argc, wchar_t** argv) {
    using namespace xehost;
    if (argc != 5) {
        std::puts("Args: game-path verified-copy-path different-file-path wrong-digest-path");
        return 2;
    }
    bool pass = true;
    auto check = [&](const char* name, bool result) {
        std::printf("%s %s\n", result ? "PASS" : "FAIL", name);
        pass = pass && result;
    };
    check("normal game path", classify(argv[1]) == Kind::Game);
    check("known game digest", verifiedGameImage(argv[1]));
    check("verified game under alternate name", classify(argv[2]) == Kind::VerifiedCopy);
    check("different file rejected by digest", !verifiedGameImage(argv[3]));
    check("incorrect content of same size rejected",
          classify(argv[4]) == Kind::Other && !verifiedGameImage(argv[4]));
    check("case insensitive", classify(L"C:\\example\\NIGHTREIGN.EXE") == Kind::Game);
    check("unrelated name rejected", classify(L"C:\\example\\other.exe") == Kind::Other);
    check("missing image rejected",
          classify(L"C:\\nonexistent-xe-test\\start_protected_game.exe") == Kind::Other);
    check("empty path rejected", classify(L"") == Kind::Other);
    return pass ? 0 : 1;
}
