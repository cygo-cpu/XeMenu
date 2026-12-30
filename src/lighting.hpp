// XeMenu. Pure, bounds-checked editor for one Windows lighting table.
// No absolute archive offsets, game assets, archive reader dependencies or I/O.
#pragma once
#include <cstdint>
#include <cstddef>
#include <bit>
namespace light {
using u8 = std::uint8_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;
using size = std::size_t;
enum class Policy : unsigned { Observe, Distance, Four };
enum class Status : unsigned { Ignore, WrongLayout, AlreadyModified, Invalid, Observed, Applied };
struct Row {
    size at{};
    float dist{};
    u8 shadow{}, forward{}, quality{};
};
struct Audit {
    Row rows[5]{};
    size table{};
    unsigned changes{};
};
struct Span {
    u8* b;
    size n;
    constexpr bool range(size pos, size len) const { return pos <= n && len <= n - pos; }
    // Integers below are read only after checking the containing structure.
    constexpr u32 word(size i) const { return b[i] | (u32(b[i + 1]) << 8); }
    constexpr u32 dword(size i) const { return word(i) | (word(i + 2) << 16); }
    constexpr u64 qword(size i) const { return dword(i) | (u64(dword(i + 4)) << 32); }
    constexpr bool text(size i, const char* t) const {
        do {
            if (i >= n || b[i++] != static_cast<u8>(*t))
                return false;
        } while (*t++);
        return true;
    }
    constexpr bool name(size pos, size end, const char* t) const {
        if (pos >= end || end > n || (pos & 1))
            return false;
        size last = pos;
        for (size i = pos; i + 1 < end && i - pos < 1024; i += 2) {
            auto ch = word(i);
            if (ch == '/' || ch == '\\')
                last = i + 2;
            if (!ch) {
                for (; *t; t++, last += 2)
                    if (last >= i || word(last) != static_cast<unsigned>(*t))
                        return false;
                return last == i;
            }
        }
        return false;
    }
};
constexpr Status edit(Span m, Policy how, Audit& log) {
    log = {};
    if (!m.b || m.n < 4096 || m.n > 512 * 1024 || m.dword(0) != 0x34444e42)
        return Status::Ignore;
    const auto count = m.dword(12);
    if (count < 20 || count > 128 || m.qword(16) != 64 || m.qword(32) != 36 || m.b[9] != 0 ||
        m.b[48] != 1 || m.b[49] != 0x74)
        return Status::Ignore;
    const size header = m.qword(40), firstName = 64 + 36 * count;
    if (header < firstName || header >= m.n)
        return Status::WrongLayout;
    size pos = 0, len = 0;
    bool common = false, platform = false;
    for (unsigned i = 0; i < count; i++) {
        size e = 64 + 36 * i, nt = m.dword(e + 32);
        if (nt < firstName || nt >= header)
            return Status::WrongLayout;
        common |= m.name(nt, header, "CommonSystemParam.param");
        platform |= m.name(nt, header, "Gconfig_LightingQuality_ps5.param");
        if (!m.name(nt, header, "Gconfig_LightingQuality.param"))
            continue;
        if (pos || m.b[e] != 0x40 || m.qword(e + 8) != m.qword(e + 16))
            return Status::WrongLayout;
        pos = m.dword(e + 24);
        len = m.qword(e + 8);
        if (pos < header || !m.range(pos, len) || len < 251 || len > 4096)
            return Status::WrongLayout;
    }
    if (!pos || !common || !platform)
        return Status::Ignore;
    // Refuse overlapping ranges even if all names are valid.
    for (unsigned i = 0; i < count; i++) {
        size e = 64 + 36 * i, off = m.dword(e + 24), len2 = m.qword(e + 8);
        if (off < header || !m.range(off, len2))
            return Status::WrongLayout;
        if (!m.name(m.dword(e + 32), header, "Gconfig_LightingQuality.param") && off < pos + len &&
            pos < off + len2)
            return Status::WrongLayout;
    }
    Span p{m.b + pos, len};
    const size data = p.qword(48), ty = p.qword(16);
    if (p.word(8) != 1 || p.word(10) != 5 || p.b[44] != 0 || p.b[45] != 0x85 || p.b[46] != 7 ||
        data != 64 + 5 * 24 || ty != data + 5 * 8 || !p.text(ty, "CS_LIGHTING_QUALITY_DETAIL"))
        return Status::WrongLayout;
    log.table = pos;
    unsigned ids = 0, slots = 0;
    for (unsigned i = 0; i < 5; i++) {
        size h = 64 + 24 * i;
        unsigned id = p.dword(h);
        size a = p.qword(h + 8);
        if (id >= 5 || a < data || a >= ty || ((a - data) % 8) || !p.range(a, 8))
            return Status::WrongLayout;
        unsigned slot = unsigned((a - data) / 8);
        if ((ids & (1u << id)) || (slots & (1u << slot)))
            return Status::WrongLayout;
        ids |= 1u << id;
        slots |= 1u << slot;
        float d = std::bit_cast<float>(p.dword(a));
        log.rows[id] = {pos + a, d, p.b[a + 4], p.b[a + 5], p.b[a + 6]};
    }
    if (ids != 31 || slots != 31)
        return Status::WrongLayout;
    for (auto& row : log.rows) {
        if (row.dist == -1000.f || row.dist == -200.f)
            return Status::AlreadyModified;
        if (!(row.dist >= 0.50f && row.dist <= 1.20f) || row.shadow > 1 || row.forward > 1 ||
            row.quality > 5)
            return Status::Invalid;
    }
    if (how == Policy::Observe)
        return Status::Observed;
    if (how != Policy::Distance && how != Policy::Four)
        return Status::Invalid;
    // All five rows are validated before the first store. Preserve the padding byte.
    const u32 dist = std::bit_cast<u32>(-1000.0f);
    for (auto& r : log.rows) {
        for (unsigned j = 0; j < (how == Policy::Four ? 7u : 4u); j++) {
            u8 to = j < 4 ? static_cast<u8>(dist >> (8 * j)) : 0;
            auto& v = m.b[r.at + j];
            if (v != to) {
                v = to;
                ++log.changes;
            }
        }
    }
    return Status::Applied;
}
} // namespace light
