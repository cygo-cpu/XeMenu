// Local callback test. Feed invented data to the production callback through
// an in-process decoder stub. No game, codec, renderer or import edit runs.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "../src/LocalLight.cpp"
#include "lighting_checks.cpp"

#include <string>
#include <cstdarg>
static std::string trace;
void xe::record(const char* fmt, ...) {
    char text[512]{};
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(text, sizeof(text), fmt, ap);
    va_end(ap);
    trace += text;
    trace += '\n';
    SetLastError(9999);
}
static S WINAPI stub(const void* packed, S bytes, void* raw, S cap, int safe, int crc, int verbosity,
                     void* base, S length, void* cb, void* user, void* scratch, S memory, int phase) {
    if (!packed || !raw || cap < bytes || safe != 1 || crc != 0 || verbosity != 0 || base || length || cb ||
        user || scratch || memory || phase < 1 || phase > 3)
        return 0;
    std::memcpy(raw, packed, bytes);
    SetLastError(1234);
    return bytes;
}
#define REQUIRE(x)                                                                                         \
    do {                                                                                                   \
        if (!(x)) {                                                                                        \
            std::printf("FAIL line %d\n", __LINE__);                                                       \
            return 1;                                                                                      \
        }                                                                                                  \
    } while (0)
int main() {
    auto source = synthetic();
    auto dest = source;
    float realRows[] = {.5f, .5f, .75f, 1.f, 1.2f};
    for (unsigned i = 0; i < 5; i++) {
        auto r = source.data() + 5000 + 184 + (4 - i) * 8;
        d(r, std::bit_cast<u32>(realRows[i]));
        r[4] = r[5] = i >= 2;
        r[6] = 5;
    }
    realDecode = stub;
    auto call = [&](S n, int phase) {
        return onDecode(source.data(), n, dest.data(), dest.size(), 1, 0, 0, nullptr, 0, nullptr, nullptr,
                        nullptr, 0, phase);
    };
    REQUIRE(call(8192, 1) == 8192 && dest == source && trace.empty());
    REQUIRE(call(8191, 3) == 8191 && dest == source && trace.empty());
    REQUIRE(call(8192, 3) == 8192 && GetLastError() == 1234);
    REQUIRE(xe::lightingStatus() == 2 &&
            trace.find("APPLIED mode=2 decoded=8192 bytes_changed=23") != trace.npos);
    REQUIRE(trace.find("READBACK mode=2 matched=5/5") != trace.npos);
    auto expected = source;
    for (unsigned i = 0; i < 5; i++) {
        unsigned char* p = expected.data() + 5000 + 184 + 8 * i;
        constexpr unsigned char out[7] = {0, 0, 0x7a, 0xc4, 0, 0, 0};
        std::memcpy(p, out, 7);
    }
    REQUIRE(expected == dest);
    trace.clear();
    source = dest;
    REQUIRE(call(8192, 3) == 8192 && dest == source && trace.find("PREMODIFIED") != trace.npos);
    trace.clear();
    source = synthetic();
    source[5000 + 10] = 0;
    REQUIRE(call(8192, 3) == 8192 && dest == source && trace.find("APPLIED") == trace.npos);
    // Interleave many irrelevant decodes, then a fresh, valid binder.
    source.fill(0);
    trace.clear();
    for (int i = 0; i < 128; i++) {
        REQUIRE(call(8192, 3) == 8192 && dest == source && GetLastError() == 1234);
    }
    REQUIRE(trace.empty());
    d(source.data(), 0x34444e42);
    for (int i = 0; i < 100; i++)
        REQUIRE(call(8192, 3) == 8192 && dest == source);
    trace.clear();
    source = synthetic();
    expected = source;
    for (unsigned i = 0; i < 5; ++i) {
        auto r = expected.data() + 5000 + 184 + 8 * i;
        d(r, std::bit_cast<u32>(-1000.f));
        r[4] = r[5] = r[6] = 0;
    }
    REQUIRE(call(8192, 3) == 8192 && dest == expected && GetLastError() == 1234);
    REQUIRE(trace.find("READBACK mode=2 matched=5/5") != trace.npos);
    trace.clear();
    source = synthetic();
    source[5000 + 10] = 0;
    REQUIRE(call(8192, 3) == 8192 && dest == source);
    std::puts("PASS late binder, malformed lighting table");
    std::puts("PASS callback, partial, short, 23 modified bytes, five readbacks, preserved other bytes, "
              "preserved last error, repeat, malformed");
    return 0;
}
