#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <cwchar>
#include <cstring>
#include <atomic>
#include "lighting.hpp"
#include "bridge.hpp"
#include "local_policy.hpp"
using xe::record;
extern "C" IMAGE_DOS_HEADER __ImageBase;
namespace {
using namespace light;
using S = std::intptr_t;
using Decoder = S(WINAPI*)(const void*, S, void*, S, int, int, int, void*, S, void*, void*, void*, S, int);
static_assert(sizeof(void*) == 8);
static Decoder realDecode = nullptr;
constexpr Policy config = Policy::Four;
// 0 = not installed, 1 = registered, 2 = fully read back, 3 = refused or mismatched.
static std::atomic_uint status{0};
static std::atomic_bool announced{false};
static std::atomic_uint binders{0}, reports{0};
static S WINAPI onDecode(const void* packed, S bytes, void* dst, S cap, int safe, int crc, int verbosity,
                         void* base, S length, void* callback, void* user, void* scratch, S scratchSize,
                         int phase) {
    const S result = realDecode(packed, bytes, dst, cap, safe, crc, verbosity, base, length, callback, user,
                                scratch, scratchSize, phase);
    if (!light::complete(dst, cap, result, phase))
        return result;
    auto* mem = static_cast<u8*>(dst);
    const bool binder = !std::memcmp(mem, "BND4", 4);
    // The frequent non-container path becomes a read-only check after the
    // first full decode. Always inspect subsequent matching containers.
    const bool first =
        !announced.load(std::memory_order_relaxed) && !announced.exchange(true, std::memory_order_relaxed);
    if (!first && !binder)
        return result;
    const DWORD err = GetLastError();
    if (first)
        record("LIGHT ACTIVE first complete decode phase=%d", phase);
    if (binder) {
        const auto count = binders.load(std::memory_order_relaxed) < 64
                               ? binders.fetch_add(1, std::memory_order_relaxed) + 1
                               : 0;
        Audit audit{};
        auto outcome = light::applyPC({mem, static_cast<size>(result)}, audit);
        if (outcome != Status::Ignore && (outcome != Status::WrongLayout || reports++ < 3)) {
            const char* labels[] = {"IGNORE",  "UNSUPPORTED", "PREMODIFIED",
                                    "INVALID", "OBSERVED",    "APPLIED"};
            record("LIGHT %s mode=%u decoded=%llu bytes_changed=%u", labels[unsigned(outcome)],
                   unsigned(config), (unsigned long long)result, audit.changes);
            if (outcome == Status::Applied) {
                unsigned matches = 0;
                for (unsigned i = 0; i < 5; ++i) {
                    const auto& row = audit.rows[i];
                    auto dstrow = mem + row.at;
                    float value{};
                    std::memcpy(&value, dstrow, 4);
                    bool verified = value == -1000.f &&
                                    dstrow[4] == (config == Policy::Four ? 0 : row.shadow) &&
                                    dstrow[5] == (config == Policy::Four ? 0 : row.forward) &&
                                    dstrow[6] == (config == Policy::Four ? 0 : row.quality);
                    matches += verified;
                    record("LIGHT CHECK row=%u distance=%.6g shadow=%u forward=%u quality=%u ok=%u", i,
                           double(value), unsigned(dstrow[4]), unsigned(dstrow[5]), unsigned(dstrow[6]),
                           unsigned(verified));
                }
                status = matches == 5 ? 2 : 3;
                record("LIGHT READBACK mode=%u matched=%u/5", unsigned(config), matches);
            }
            if (outcome == Status::Invalid || outcome == Status::AlreadyModified)
                status = 3;
            if (outcome == Status::Applied || outcome == Status::AlreadyModified) {
                for (unsigned i = 0; i < 5; i++) {
                    const auto& r = audit.rows[i];
                    record("LIGHT row=%u original distance=%.6g shadow=%u forward=%u quality=%u", i,
                           double(r.dist), unsigned(r.shadow), unsigned(r.forward), unsigned(r.quality));
                }
            }
        } else if (count == 1 || count == 64)
            record("LIGHT BINDERS checked=%u", count);
    }
    SetLastError(err);
    return result;
}
// Check the live mapping instead of relying on a particular build's disk hash.
bool mappedRange(HMODULE owner, const void* address, size bytes, bool code = false) {
    if (!owner || !address || !bytes)
        return false;
    auto p = reinterpret_cast<std::uintptr_t>(address);
    while (bytes) {
        MEMORY_BASIC_INFORMATION info{};
        if (!VirtualQuery(reinterpret_cast<void*>(p), &info, sizeof(info)) ||
            info.AllocationBase != owner || info.Type != MEM_IMAGE || info.State != MEM_COMMIT ||
            (info.Protect & PAGE_GUARD))
            return false;
        const DWORD flags = info.Protect & 0xff;
        const bool exec = flags == PAGE_EXECUTE_READ || flags == PAGE_EXECUTE_READWRITE ||
                          flags == PAGE_EXECUTE_WRITECOPY;
        if (!exec && (code || (flags != PAGE_READONLY && flags != PAGE_READWRITE &&
                              flags != PAGE_WRITECOPY)))
            return false;
        const auto delta = p - reinterpret_cast<std::uintptr_t>(info.BaseAddress);
        if (delta >= info.RegionSize)
            return false;
        const size available = info.RegionSize - delta;
        if (bytes <= available)
            return true;
        bytes -= available;
        p += available;
    }
    return true;
}

// Resolve only the game's existing, named Oodle import, checked twice:
// the expected dependency and procedure names, then the bound implementation.
// Early initialization only. No timer, live reload or post-load replacement.
unsigned char* lightingImport(HMODULE game, Decoder expected) {
    auto b = reinterpret_cast<unsigned char*>(game);
    auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(b);
    if (!expected || !mappedRange(game, dos, sizeof(*dos)) || dos->e_magic != IMAGE_DOS_SIGNATURE ||
        dos->e_lfanew < static_cast<LONG>(sizeof(*dos)))
        return nullptr;
    auto nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(b + dos->e_lfanew);
    if (!mappedRange(game, nt, sizeof(*nt)) || nt->Signature != IMAGE_NT_SIGNATURE ||
        nt->FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64 ||
        nt->FileHeader.SizeOfOptionalHeader < sizeof(IMAGE_OPTIONAL_HEADER64) ||
        nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC)
        return nullptr;
    const auto& opt = nt->OptionalHeader;
    if (opt.NumberOfRvaAndSizes <= IMAGE_DIRECTORY_ENTRY_IMPORT)
        return nullptr;
    const auto& dir = opt.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    auto valid = [&](size off, size len) {
        return off && off < opt.SizeOfImage && len <= opt.SizeOfImage - off &&
               mappedRange(game, b + off, len);
    };
    if (dir.Size < sizeof(IMAGE_IMPORT_DESCRIPTOR) || !valid(dir.VirtualAddress, dir.Size))
        return nullptr;
    unsigned char* found = nullptr;
    for (size i = 0; i < dir.Size / sizeof(IMAGE_IMPORT_DESCRIPTOR); i++) {
        IMAGE_IMPORT_DESCRIPTOR entry{};
        std::memcpy(&entry, b + dir.VirtualAddress + i * sizeof(entry), sizeof(entry));
        if (!entry.Name)
            break;
        if (!valid(entry.Name, sizeof("oo2core_9_win64.dll")) ||
            _strnicmp(reinterpret_cast<char*>(b + entry.Name), "oo2core_9_win64.dll",
                      sizeof("oo2core_9_win64.dll")))
            continue;
        if (!entry.OriginalFirstThunk || !entry.FirstThunk)
            return nullptr;
        for (size j = 0; j < 256; j++) {
            const size nameLoc = entry.OriginalFirstThunk + j * 8, target = entry.FirstThunk + j * 8;
            if (!valid(nameLoc, 8) || !valid(target, 8))
                return nullptr;
            u64 name = 0;
            std::memcpy(&name, b + nameLoc, 8);
            if (!name)
                break;
            if (IMAGE_SNAP_BY_ORDINAL64(name) || !valid(name, sizeof("OodleLZ_Decompress") + 2) ||
                std::memcmp(b + name + 2, "OodleLZ_Decompress", sizeof("OodleLZ_Decompress")))
                continue;
            if (found || std::memcmp(b + target, &expected, sizeof(expected)))
                return nullptr;
            found = b + target;
        }
    }
    return found;
}
bool install() {
    const auto me = reinterpret_cast<HMODULE>(&__ImageBase);
    HMODULE game = GetModuleHandleW(nullptr), codec = GetModuleHandleW(L"oo2core_9_win64.dll");
    if (!game || !codec) {
        record("LIGHT REFUSED missing game image or oo2core_9_win64.dll");
        return false;
    }
    const auto proc = GetProcAddress(codec, "OodleLZ_Decompress");
    if (!mappedRange(codec, std::bit_cast<void*>(proc), 1, true)) {
        record("LIGHT REFUSED missing or incompatible decoder");
        return false;
    }
    realDecode = std::bit_cast<Decoder>(proc);
    auto slot = lightingImport(game, realDecode);
    if (!slot) {
        record("LIGHT REFUSED unsupported or already replaced decoder");
        return false;
    }
    MEMORY_BASIC_INFORMATION mbi{};
    if (!VirtualQuery(slot, &mbi, sizeof(mbi)) || mbi.Type != MEM_IMAGE || mbi.State != MEM_COMMIT ||
        mbi.AllocationBase != game ||
        slot + sizeof(Decoder) > static_cast<u8*>(mbi.BaseAddress) + mbi.RegionSize) {
        record("LIGHT REFUSED image ownership or range");
        return false;
    }
    if (!light::writable(mbi.Protect)) {
        record("LIGHT REFUSED page not already writable protection=%lx", mbi.Protect);
        return false;
    }
    HMODULE keep = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                            reinterpret_cast<LPCWSTR>(me), &keep))
        return false;
    // This game's import is not naturally aligned. A live update would be
    // unsafe. No late initializer, no in-game switching and no runtime unload.
    // Only accept an already writable data slot. Do not request any page changes.
    SYSTEM_INFO sys{};
    GetSystemInfo(&sys);
    auto ptr = reinterpret_cast<std::uintptr_t>(slot);
    if (!sys.dwPageSize || ptr / sys.dwPageSize != (ptr + sizeof(Decoder) - 1) / sys.dwPageSize) {
        record("LIGHT REFUSED cross-page import");
        return false;
    }
    if (std::memcmp(slot, &realDecode, sizeof(realDecode))) {
        record("LIGHT REFUSED changed binding");
        return false;
    }
    Decoder cb = onDecode;
    std::memcpy(slot, &cb, sizeof(cb));
    if (std::memcmp(slot, &cb, sizeof(cb))) {
        record("LIGHT REFUSED binding readback");
        return false;
    }
    unsigned empty = 0;
    status.compare_exchange_strong(empty, 1u);
    record("LIGHT READY mode=%u protection=%lx unchanged waiting for PC table", unsigned(config),
           mbi.Protect);
    return true;
}
} // namespace
namespace xe {
bool registerLighting() {
    static const bool result = install();
    if (!result)
        status = 3;
    return result;
}
unsigned lightingStatus() {
    return status.load();
}
} // namespace xe
