// Build with -std=c++20 -fsyntax-only. All checks run inside the compiler.
#include "lighting.hpp"
#include <array>
using namespace light;
constexpr void d(u8* p, unsigned x) {
    for (int k = 0; k < 4; k++)
        p[k] = u8(x >> (8 * k));
}
constexpr void ascii(u8* p, const char* s) {
    while (*s)
        *p++ = u8(*s++);
}
constexpr void wide(u8* p, const char* s) {
    while (*s) {
        *p = u8(*s++);
        p += 2;
    }
}
constexpr auto synthetic() {
    std::array<u8, 8192> b{};
    auto m = b.data();
    d(m, 0x34444e42);
    d(m + 12, 20);
    d(m + 16, 64);
    d(m + 32, 36);
    d(m + 40, 3200);
    m[48] = 1;
    m[49] = 0x74;
    for (unsigned i = 0; i < 20; i++) {
        auto h = m + 64 + i * 36;
        *h = 64;
        d(h + 8, i == 5 ? 255 : 32);
        d(h + 16, i == 5 ? 255 : 32);
        d(h + 24, i == 5 ? 5000 : 3200 + 32 * i);
        d(h + 32, 800 + 100 * i);
        wide(m + 800 + 100 * i, i == 5   ? "data/Gconfig_LightingQuality.param"
                                : i == 3 ? "Gconfig_LightingQuality_ps5.param"
                                : i == 2 ? "CommonSystemParam.param"
                                         : "other.param");
    }
    auto p = m + 5000;
    p[8] = 1;
    p[10] = 5;
    p[45] = 0x85;
    p[46] = 7;
    d(p + 16, 224);
    d(p + 48, 184);
    ascii(p + 224, "CS_LIGHTING_QUALITY_DETAIL");
    for (unsigned i = 0; i < 5; i++) {
        d(p + 64 + 24 * i, 4 - i);
        d(p + 72 + 24 * i, 184 + 8 * i);
        auto r = p + 184 + 8 * i;
        d(r, std::bit_cast<u32>(i % 2 ? .75f : 1.f));
        r[4] = r[5] = 1;
        r[6] = u8(i + 1);
        r[7] = u8(252 - i);
    }
    return b;
}
template <class Data> constexpr bool check_good(Data source, Policy how) {
    auto a = source;
    Audit q{};
    auto result = edit({a.data(), a.size()}, how, q);
    if (!q.table || !q.rows[0].at)
        return false;
    if (how == Policy::Observe)
        return result == Status::Observed && source == a;
    if (result != Status::Applied || !q.changes)
        return false;
    unsigned changes = 0;
    for (auto r : q.rows) {
        if (Span{a.data(), a.size()}.dword(r.at) != std::bit_cast<u32>(-1000.f))
            return false;
        if (how == Policy::Four && (a[r.at + 4] || a[r.at + 5] || a[r.at + 6]))
            return false;
        for (unsigned j = 0; j < (how == Policy::Four ? 7u : 4u); j++) {
            changes += a[r.at + j] != source[r.at + j];
            a[r.at + j] = source[r.at + j];
        }
    }
    return changes == q.changes && a == source;
}
constexpr bool refuse(unsigned i) {
    auto b = synthetic();
    auto p = b.data() + 5000;
    size n = b.size();
    switch (i) {
    case 0:
        n = 80;
        break;
    case 1:
        b[0] = 'Q';
        break;
    case 2:
        p[10] = 4;
        break;
    case 3:
        p[224] = 'Z';
        break;
    case 4:
        d(p + 64, 2);
        break;
    case 5:
        d(p + 72, 192);
        break;
    case 6:
        d(p + 72, 0xfffffff0);
        break;
    case 7:
        d(p + 184 + 8 * 4, 0x7f800000);
        break;
    case 8:
        d(p + 184 + 8 * 4, std::bit_cast<u32>(-1000.f));
        break;
    case 9:
        b[800 + 5 * 100 + 12] = 'T';
        break;
    case 10:
        d(b.data() + 64 + 24, 5002);
        break;
    case 11:
        p[184 + 6] = 9;
        break;
    case 12:
        d(b.data() + 64 + 32, 1300);
        break;
    case 13:
        b[800 + 300] = 0;
        break;
    case 14:
        d(b.data() + 40, 8000);
        break;
    case 15:
        b[800 + 200] = 'X';
        break;
    case 16:
        p[184 + 8 * 4 + 4] = 4;
        break;
    case 17:
        n = 5100;
        break;
    case 18:
        d(p + 184 + 8 * 4, std::bit_cast<u32>(-200.f));
        break;
    case 19:
        p[45] = 0;
        break;
    default:
        return false;
    }
    auto z = b;
    Audit q{};
    return edit({b.data(), n}, Policy::Four, q) != Status::Applied && z == b && !q.changes;
}
static_assert(check_good(synthetic(), Policy::Distance));
static_assert(check_good(synthetic(), Policy::Four));
static_assert(check_good(synthetic(), Policy::Observe));
static_assert([] {
    for (int i = 0; i < 20; i++)
        if (!refuse(i))
            return false;
    return true;
}());

#include "local_policy.hpp"
// Recreate the five observed field sets in an invented, reordered container.
constexpr bool regression() {
    auto bytes = synthetic();
    auto table = bytes.data() + 5000;
    constexpr float distances[] = {.5f, .5f, .75f, 1.f, 1.2f};
    for (unsigned id = 0; id < 5; id++) {
        auto r = table + 184 + (4 - id) * 8;
        d(r, std::bit_cast<u32>(distances[id]));
        r[4] = r[5] = id >= 2;
        r[6] = 5;
    }
    auto before = bytes;
    Audit q{};
    if (applyPC({bytes.data(), bytes.size()}, q) != Status::Applied || q.changes != 23)
        return false;
    for (unsigned id = 0; id < 5; id++) {
        size a = q.rows[id].at;
        if (q.rows[id].dist != distances[id] || q.rows[id].quality != 5 || q.rows[id].shadow != (id >= 2) ||
            q.rows[id].forward != (id >= 2))
            return false;
        if (Span{bytes.data(), bytes.size()}.dword(a) != std::bit_cast<u32>(-1000.f) || bytes[a + 4] ||
            bytes[a + 5] || bytes[a + 6] || bytes[a + 7] != before[a + 7])
            return false;
        for (size j = 0; j < 7; j++)
            before[a + j] = bytes[a + j];
    }
    if (before != bytes)
        return false;
    return applyPC({bytes.data(), bytes.size()}, q) == Status::AlreadyModified && before == bytes;
}
static_assert(regression());
static_assert(complete("valid", 96809, 96809, 3));
static_assert(complete("valid", 96809, 96809, 2));
static_assert(!complete("partial", 96809, 96809, 1));
static_assert(!complete("short", 96809, 82000, 3));
static_assert(!complete(nullptr, 96809, 96809, 3));
static_assert(!complete("tiny", 8, 8, 3));
static_assert(!complete("huge", 524289, 524289, 3));
static_assert(!complete("unknown", 96809, 96809, 0));
static_assert(writable(PAGE_READWRITE) && writable(PAGE_EXECUTE_READWRITE));
static_assert(!writable(PAGE_READONLY) && !writable(PAGE_EXECUTE_READ) &&
              !writable(PAGE_GUARD | PAGE_READWRITE));
