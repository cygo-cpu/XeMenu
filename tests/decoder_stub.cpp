// Private test fixture only. No data is decoded.
#include <cstdint>
using S = std::intptr_t;
extern "C" __declspec(dllexport) S __stdcall OodleLZ_Decompress(
    const void*, S, void*, S, int, int, int, void*, S, void*, void*, void*, S, int) {
    return 71;
}
