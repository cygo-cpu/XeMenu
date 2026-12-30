// XeMenu. Offline Nightreign graphics compatibility, Windows x64.
// The mesh placeholder is NEVER meant to be submitted to the GPU.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d12.h>
#include "host.h"
#include "bridge.hpp"
#include "ordinary.hpp"
#include <bit>
using xe::record;
#include <dxgi1_4.h>
#include <wrl/client.h>
#include <cstdio>
#include <cstdint>
#include <cstdarg>
#include <cwchar>
#include <atomic>
#include <initializer_list>
#include <cstring>
#include <cstddef>
using Microsoft::WRL::ComPtr;
extern "C" size_t deviceSignatureSlot();
extern "C" size_t listIndirectSlot();
extern "C" IMAGE_DOS_HEADER __ImageBase;
namespace {
#if defined(XEMENU_STANDALONE) == defined(XEMENU_ME3)
#error Choose exactly one XeMenu loader.
#endif
#ifdef XEMENU_STANDALONE
// Explicitly use the system graphics runtime. Never look for another local copy.
HMODULE systemD3D12() {
    static HMODULE const module = []() -> HMODULE {
        wchar_t path[MAX_PATH]{};
        UINT n = GetSystemDirectoryW(path, MAX_PATH);
        if (!n || n + 12 >= MAX_PATH)
            return nullptr;
        wcscat(path, L"\\d3d12.dll");
        HMODULE h =
            LoadLibraryExW(path, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32 | LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR);
        if (h == reinterpret_cast<HMODULE>(&__ImageBase))
            return nullptr;
        return h;
    }();
    return module;
}
static auto systemCreateDevice() {
    static const auto fn = std::bit_cast<decltype(&::D3D12CreateDevice)>(
        systemD3D12() ? GetProcAddress(systemD3D12(), "D3D12CreateDevice") : nullptr);
    return fn;
}
#else
HMODULE systemD3D12() {
    return GetModuleHandleW(L"d3d12.dll");
}
static auto systemCreateDevice() {
    return &D3D12CreateDevice;
}
#endif
constexpr unsigned kCapacity = 16;
using Device = ID3D12Device;
using List = ID3D12GraphicsCommandList;
using Sig = ID3D12CommandSignature;
using Desc = D3D12_COMMAND_SIGNATURE_DESC;
using Make = HRESULT(STDMETHODCALLTYPE*)(Device*, const Desc*, ID3D12RootSignature*, REFIID, void**);
using Exec = void(STDMETHODCALLTYPE*)(List*, Sig*, UINT, ID3D12Resource*, UINT64, ID3D12Resource*, UINT64);
struct DevEntry {
    void** table;
    Make make;
};
struct ListEntry {
    void** table;
    Exec exec;
};
struct Target {
    LUID luid;
};
DevEntry devs[kCapacity]{};
ListEntry lists[kCapacity]{};
Target targets[kCapacity]{};
unsigned numDev = 0, numLists = 0, numTargets = 0;
std::atomic_bool active{false};
std::atomic_uint made{0}, blocked{0}, normal{0};
alignas(64) std::atomic_uint forwarded{0};
xe::OrdinarySignatures ordinary;
constexpr GUID tag = {0x0bb3a855, 0xa08d, 0x4021, {0x89, 0xca, 0x94, 0x28, 0xa0, 0xb6, 0xbc, 0x31}};
constexpr UINT64 proof = 0x58454d454e553131ULL;
bool knownDevice(Device* d) {
    auto id = d->GetAdapterLuid();
    for (unsigned i = 0; i < numTargets; ++i)
        if (id.LowPart == targets[i].luid.LowPart && id.HighPart == targets[i].luid.HighPart)
            return true;
    return false;
}
bool isMesh(const Desc* d) {
    if (!d || !d->pArgumentDescs)
        return false;
    for (UINT i = 0; i < d->NumArgumentDescs; i++)
        if (d->pArgumentDescs[i].Type == D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH_MESH)
            return true;
    return false;
}
void STDMETHODCALLTYPE onIndirect(List* self, Sig* sig, UINT count, ID3D12Resource* a, UINT64 ao,
                                  ID3D12Resource* c, UINT64 co) {
    auto vt = *reinterpret_cast<void***>(self);
    Exec orig = nullptr;
    for (unsigned i = 0; i < numLists; ++i)
        if (lists[i].table == vt) {
            orig = lists[i].exec;
            break;
        }
    if (!orig) {
        record("unexpected command list table");
        return;
    }
    if (sig && made.load(std::memory_order_acquire) && !ordinary.contains(sig)) {
        UINT64 cookie = 0;
        UINT n = sizeof(cookie);
        if (sig->GetPrivateData(tag, &n, &cookie) == S_OK && n == sizeof(cookie) && cookie == proof) {
            auto b = ++blocked;
            if (b <= 3 || (b % 4096) == 0)
                record("MESH_EXECUTION_SKIPPED total=%u maxCount=%u", b, count);
            return;
        }
    }
    const unsigned f = forwarded.fetch_add(1, std::memory_order_relaxed) + 1;
    // Retain exact exported counts without periodic disk I/O during play.
    if (f == 1 || f == 100 || f == 10000)
        record("ordinary_execute=%u skipped=%u", f, blocked.load());
    orig(self, sig, count, a, ao, c, co);
}
HRESULT STDMETHODCALLTYPE onCreate(Device* self, const Desc* d, ID3D12RootSignature* root, REFIID iid,
                                   void** out) {
    auto vt = *reinterpret_cast<void***>(self);
    Make orig = nullptr;
    for (unsigned i = 0; i < numDev; ++i)
        if (devs[i].table == vt)
            orig = devs[i].make;
    if (!orig)
        return E_UNEXPECTED;
    const bool enabled = active.load(std::memory_order_acquire);
    const bool mesh = enabled && isMesh(d);
    if (!mesh || !knownDevice(self)) {
        HRESULT hr = orig(self, d, root, iid, out);
        if (d && d->pArgumentDescs && d->NumArgumentDescs) {
            const DWORD error = GetLastError();
            const auto type = d->pArgumentDescs[0].Type;
            bool cached = false;
            if (enabled && !mesh && hr == S_OK && out && *out && !root && d->NumArgumentDescs == 1 &&
                (type == D3D12_INDIRECT_ARGUMENT_TYPE_DRAW ||
                 type == D3D12_INDIRECT_ARGUMENT_TYPE_DRAW_INDEXED ||
                 type == D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH) &&
                IsEqualIID(iid, __uuidof(Sig)) && knownDevice(self)) {
                auto sig = static_cast<Sig*>(*out);
                UINT64 cookie{};
                UINT size = sizeof(cookie);
                if (sig->GetPrivateData(tag, &size, &cookie) == DXGI_ERROR_NOT_FOUND)
                    cached = ordinary.remember(sig);
            }
            if (++normal <= 10)
                record("ordinary_signature type=%u stride=%u hr=%08x fast=%u", unsigned(type),
                       d->ByteStride, unsigned(hr), unsigned(cached));
            SetLastError(error);
        }
        return hr;
    }
    if (out)
        *out = nullptr;
    D3D12_FEATURE_DATA_D3D12_OPTIONS7 caps{};
    HRESULT hr = self->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS7, &caps, sizeof(caps));
    if (FAILED(hr))
        return hr;
    if (caps.MeshShaderTier != D3D12_MESH_SHADER_TIER_NOT_SUPPORTED)
        return orig(self, d, root, iid, out);
    if (!out || root || d->NumArgumentDescs != 1 ||
        d->ByteStride != sizeof(D3D12_DISPATCH_MESH_ARGUMENTS) || d->NodeMask != 0 ||
        !IsEqualIID(iid, __uuidof(Sig))) {
        record("unmatched mesh request declined");
        return DXGI_ERROR_UNSUPPORTED;
    }
    // A real, tagged, non-executing backing object preserves IUnknown, GetDevice,
    // SetName, private data, and reference counting. It is not mesh emulation.
    D3D12_INDIRECT_ARGUMENT_DESC basic{};
    basic.Type = D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH;
    Desc tmp = *d;
    tmp.pArgumentDescs = &basic;
    ComPtr<Sig> object;
    hr = orig(self, &tmp, nullptr, __uuidof(Sig), reinterpret_cast<void**>(object.GetAddressOf()));
    if (FAILED(hr) || !object) {
        record("backing creation failed hr=%08x", unsigned(hr));
        return FAILED(hr) ? hr : E_FAIL;
    }
    ordinary.forget(object.Get());
    hr = object->SetPrivateData(tag, sizeof(proof), &proof);
    if (FAILED(hr)) {
        record("marker failed hr=%08x", unsigned(hr));
        return hr;
    }
    auto k = ++made;
    *out = object.Detach();
    record("MESH_GUARDED tier=0 stride=12 num=1 node=0 count=%u hr=00000000", k);
    return S_OK;
}
// Only the two named D3D12 COM entries are adjusted inside this process.
// Reject non-runtime tables and leave the original page protection intact.
bool runtimeSlot(void** slot) {
    MEMORY_BASIC_INFORMATION mi{};
    if (!VirtualQuery(slot, &mi, sizeof(mi)))
        return false;
    if (mi.Type != MEM_IMAGE) {
        record("non-image table type=%x page=%x", unsigned(mi.Type), unsigned(mi.Protect));
        return false;
    }
    auto h = static_cast<HMODULE>(mi.AllocationBase);
    if (h != systemD3D12() && h != GetModuleHandleW(L"d3d12core.dll")) {
        wchar_t file[MAX_PATH]{};
        GetModuleFileNameW(h, file, MAX_PATH);
        record("non-runtime table module %ls", wcsrchr(file, L'\\') ? wcsrchr(file, L'\\') + 1 : file);
        return false;
    }
    if (mi.Protect != PAGE_READONLY && mi.Protect != PAGE_READWRITE && mi.Protect != PAGE_WRITECOPY) {
        record("protected table %x", unsigned(mi.Protect));
        return false;
    }
    return true;
}
bool exchangeSlot(void** slot, void* oldFn, void* newFn) {
    if (!runtimeSlot(slot))
        return false;
    DWORD was = 0, tmp = 0;
    if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &was))
        return false;
    void* previous = InterlockedCompareExchangePointer(slot, newFn, oldFn);
    bool restored = !!VirtualProtect(slot, sizeof(void*), was, &tmp);
    if (!restored)
        record("ERROR page permissions not restored");
    return previous == oldFn && restored;
}
bool addList(Device* dev, D3D12_COMMAND_LIST_TYPE type) {
    ComPtr<ID3D12CommandAllocator> alloc;
    ComPtr<List> list;
    HRESULT h = dev->CreateCommandAllocator(type, IID_PPV_ARGS(alloc.GetAddressOf()));
    if (SUCCEEDED(h))
        h = dev->CreateCommandList(0, type, alloc.Get(), nullptr, IID_PPV_ARGS(list.GetAddressOf()));
    if (FAILED(h)) {
        record("list probe failed type=%u hr=%08x", (unsigned)type, unsigned(h));
        return false;
    }
    auto t = *reinterpret_cast<void***>(list.Get());
    MEMORY_BASIC_INFORMATION func{};
    VirtualQuery(t[listIndirectSlot()], &func, sizeof(func));
    record("list type=%u executes_in_core=%d in_d3d12=%d", (unsigned)type,
           func.AllocationBase == GetModuleHandleW(L"d3d12core.dll"), func.AllocationBase == systemD3D12());
    if (FAILED(list->Close()))
        return false;
    for (unsigned i = 0; i < numLists; i++)
        if (lists[i].table == t)
            return true;
    if (numLists >= kCapacity || !runtimeSlot(&t[listIndirectSlot()]))
        return false;
    lists[numLists++] = {t, reinterpret_cast<Exec>(t[listIndirectSlot()])};
    return true;
}

bool isIris(unsigned vendor, unsigned device, const wchar_t* name) {
    if (vendor != 0x8086)
        return false;
    if (device == 0x46a6)
        return true;
    wchar_t tmp[160]{};
    unsigned n = 0;
    for (const wchar_t* s = name; *s && n < 159; ++s) {
        wchar_t ch = *s;
        if (ch == L'(') {
            while (s[1] && s[1] != L')')
                ++s;
            if (s[1])
                ++s;
            continue;
        }
        if (ch >= L'A' && ch <= L'Z')
            ch += 32;
        if ((ch >= L'a' && ch <= L'z') || (ch >= L'0' && ch <= L'9'))
            tmp[n++] = ch;
    }
    return !wcscmp(tmp, L"intelirisxegraphics") || !wcscmp(tmp, L"intelirisxe");
}
#ifdef XEMENU_ME3
bool hasIrisAdapter() {
    ComPtr<IDXGIFactory1> f;
    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(f.GetAddressOf()))))
        return false;
    for (UINT i = 0; i < 32; ++i) {
        ComPtr<IDXGIAdapter1> a;
        DXGI_ADAPTER_DESC1 v{};
        if (FAILED(f->EnumAdapters1(i, a.GetAddressOf())))
            break;
        if (SUCCEEDED(a->GetDesc1(&v)) && !(v.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) &&
            isIris(v.VendorId, v.DeviceId, v.Description))
            return true;
    }
    return false;
}
#endif
bool inspect() {
    ComPtr<IDXGIFactory1> fac;
    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(fac.GetAddressOf()))))
        return false;
    for (UINT i = 0; i < 32; i++) {
        ComPtr<IDXGIAdapter1> ad;
        if (FAILED(fac->EnumAdapters1(i, ad.GetAddressOf())))
            break;
        DXGI_ADAPTER_DESC1 desc{};
        if (FAILED(ad->GetDesc1(&desc)) || !isIris(desc.VendorId, desc.DeviceId, desc.Description) ||
            (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE))
            continue;
        ComPtr<Device> device;
        auto create = systemCreateDevice();
        if (!create)
            return false;
        HRESULT hr = create(ad.Get(), D3D_FEATURE_LEVEL_12_1, IID_PPV_ARGS(device.GetAddressOf()));
        if (FAILED(hr)) {
            record("adapter %u unavailable hr=%08x", i, unsigned(hr));
            continue;
        }
        auto dev = device.Get();
        D3D12_FEATURE_DATA_D3D12_OPTIONS7 caps{};
        hr = dev->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS7, &caps, sizeof(caps));
        record("adapter %u 8086:%04X options7=%08x tier=%u", i, unsigned(desc.DeviceId), unsigned(hr),
               unsigned(caps.MeshShaderTier));
        if (FAILED(hr) || caps.MeshShaderTier != D3D12_MESH_SHADER_TIER_NOT_SUPPORTED)
            continue;
        auto t = *reinterpret_cast<void***>(dev);
        if (!runtimeSlot(&t[deviceSignatureSlot()])) {
            record("unknown device table");
            return false;
        }
        for (auto type : {D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_TYPE_COMPUTE,
                          D3D12_COMMAND_LIST_TYPE_BUNDLE})
            if (!addList(dev, type)) {
                record("unknown list table: %u", unsigned(type));
                return false;
            }
        if (numTargets >= kCapacity)
            return false;
        targets[numTargets++] = {dev->GetAdapterLuid()};
        bool seen = false;
        for (unsigned z = 0; z < numDev; z++)
            if (devs[z].table == t)
                seen = true;
        if (!seen)
            devs[numDev++] = {t, reinterpret_cast<Make>(t[deviceSignatureSlot()])};
    }
    return numDev > 0 && numLists > 0;
}
bool init() {
    wchar_t exe[1024]{};
    DWORD len = GetModuleFileNameW(nullptr, exe, 1024);
    if (!len || len >= 1024 || !wcsrchr(exe, L'\\'))
        return false;
    const wchar_t* name = wcsrchr(exe, L'\\') + 1;
    const auto host = xehost::classify(exe);
    if (host == xehost::Kind::Other)
        return false;
    const bool testing = host == xehost::Kind::Test;
    if (!xe::openLog(testing))
        return false;
#ifdef XEMENU_STANDALONE
    record("XeMenu v" XEMENU_LABEL " standalone begin %ls pid=%lu", name, GetCurrentProcessId());
#else
    record("XeMenu v" XEMENU_LABEL " me3 begin %ls pid=%lu", name, GetCurrentProcessId());
#endif
    const bool copy = host == xehost::Kind::VerifiedCopy;
    if (copy)
        record("VERIFIED_GAME_COPY version=1.3.3.0");
#ifdef XEMENU_ME3
    if (HMODULE first = xehost::standaloneLoaded(exe)) {
        if (GetProcAddress(first, "XeMenuLocalLightStatus")) {
            record("STANDALONE_PRESENT integrated game directory plugin owns graphics and lighting");
        } else {
            record("LEGACY_STANDALONE legacy graphics copy detected, use one integrated build only");
            // Allow migration from the tested 0.4 + me3 arrangement without
            // touching the graphics callbacks already owned by the old DLL.
            if (!testing && hasIrisAdapter())
                xe::registerLighting(exe, copy);
        }
        return true;
    }
#endif
    if (!inspect()) {
        record("no compatible target or table");
        return false;
    }
    // The runtime and this non-unloadable session extension must outlive the tables.
    HMODULE keep = nullptr;
    for (auto p : {static_cast<void*>(&__ImageBase), static_cast<void*>(devs[0].table),
                   static_cast<void*>(lists[0].table)})
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                                reinterpret_cast<LPCWSTR>(p), &keep))
            return false;
    for (unsigned i = 0; i < numLists; i++) {
        if (!exchangeSlot(&lists[i].table[listIndirectSlot()], reinterpret_cast<void*>(lists[i].exec),
                          reinterpret_cast<void*>(&onIndirect))) {
            record("cannot register list observer");
            return false;
        }
    }
    for (unsigned i = 0; i < numDev; i++) {
        if (!exchangeSlot(&devs[i].table[deviceSignatureSlot()], reinterpret_cast<void*>(devs[i].make),
                          reinterpret_cast<void*>(&onCreate))) {
            record("cannot register signature observer");
            return false;
        }
    }
    active.store(true, std::memory_order_release);
    record("READY devices=%u tables=%u list_tables=%u", numTargets, numDev, numLists);
    // Both entry points use the same lighting component. If this optional
    // stage fails closed, keep the working graphics guard active.
    if (!testing && !xe::registerLighting(exe, copy))
        record("LIGHTING_UNAVAILABLE mesh guard remains active");

    return true;
}
} // namespace
extern "C" __declspec(dllexport) bool XeMenuInit() {
    static const bool ok = init();
    return ok;
}
extern "C" __declspec(dllexport) unsigned XeMenuCount(unsigned item) {
    return item == 0 ? made.load() : item == 1 ? blocked.load() : forwarded.load();
}

extern "C" __declspec(dllexport) bool XeMenuCovers(Device* d, List* l) {
    if (!active.load() || !d || !knownDevice(d))
        return false;
    if ((*reinterpret_cast<void***>(d))[deviceSignatureSlot()] != reinterpret_cast<void*>(&onCreate))
        return false;
    return !l ||
           (*reinterpret_cast<void***>(l))[listIndirectSlot()] == reinterpret_cast<void*>(&onIndirect);
}

extern "C" __declspec(dllexport) unsigned XeMenuLocalLightStatus() {
    return xe::lightingStatus();
}
#ifdef XEMENU_STANDALONE
extern "C" HRESULT WINAPI D3D12CreateDevice(IUnknown* adapter, D3D_FEATURE_LEVEL level, REFIID iid,
                                            void** out) {
    auto fn = systemCreateDevice();
    if (!fn)
        return HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND);
    HRESULT hr = fn(adapter, level, iid, out);
    // Initialize once outside the loader lock, before handing the device back.
    if (SUCCEEDED(hr) && out && *out)
        XeMenuInit();
    return hr;
}

extern "C" HRESULT WINAPI D3D12GetDebugInterface(REFIID iid, void** out) {
    static const auto fn = std::bit_cast<decltype(&::D3D12GetDebugInterface)>(
        systemD3D12() ? GetProcAddress(systemD3D12(), "D3D12GetDebugInterface") : nullptr);
    if (!fn)
        return HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND);
    return fn(iid, out);
}

extern "C" HRESULT WINAPI D3D12CreateRootSignatureDeserializer(const void* data, SIZE_T size, REFIID iid,
                                                               void** out) {
    static const auto fn = std::bit_cast<decltype(&::D3D12CreateRootSignatureDeserializer)>(
        systemD3D12() ? GetProcAddress(systemD3D12(), "D3D12CreateRootSignatureDeserializer") : nullptr);
    if (!fn)
        return HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND);
    return fn(data, size, iid, out);
}

extern "C" HRESULT WINAPI D3D12CreateVersionedRootSignatureDeserializer(const void* data, SIZE_T size,
                                                                        REFIID iid, void** out) {
    static const auto fn = std::bit_cast<decltype(&::D3D12CreateVersionedRootSignatureDeserializer)>(
        systemD3D12() ? GetProcAddress(systemD3D12(), "D3D12CreateVersionedRootSignatureDeserializer")
                      : nullptr);
    if (!fn)
        return HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND);
    return fn(data, size, iid, out);
}

extern "C" HRESULT WINAPI D3D12EnableExperimentalFeatures(UINT n, const IID* ids, void* configs,
                                                          UINT* sizes) {
    static const auto fn = std::bit_cast<decltype(&::D3D12EnableExperimentalFeatures)>(
        systemD3D12() ? GetProcAddress(systemD3D12(), "D3D12EnableExperimentalFeatures") : nullptr);
    if (!fn)
        return HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND);
    return fn(n, ids, configs, sizes);
}

extern "C" HRESULT WINAPI D3D12GetInterface(REFCLSID cls, REFIID iid, void** out) {
    static const auto fn = std::bit_cast<decltype(&::D3D12GetInterface)>(
        systemD3D12() ? GetProcAddress(systemD3D12(), "D3D12GetInterface") : nullptr);
    if (!fn)
        return HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND);
    return fn(cls, iid, out);
}

extern "C" HRESULT WINAPI D3D12SerializeRootSignature(const D3D12_ROOT_SIGNATURE_DESC* desc,
                                                      D3D_ROOT_SIGNATURE_VERSION version, ID3DBlob** blob,
                                                      ID3DBlob** error) {
    static const auto fn = std::bit_cast<decltype(&::D3D12SerializeRootSignature)>(
        systemD3D12() ? GetProcAddress(systemD3D12(), "D3D12SerializeRootSignature") : nullptr);
    if (!fn)
        return HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND);
    return fn(desc, version, blob, error);
}

extern "C" HRESULT WINAPI D3D12SerializeVersionedRootSignature(
    const D3D12_VERSIONED_ROOT_SIGNATURE_DESC* desc, ID3DBlob** blob, ID3DBlob** error) {
    static const auto fn = std::bit_cast<decltype(&::D3D12SerializeVersionedRootSignature)>(
        systemD3D12() ? GetProcAddress(systemD3D12(), "D3D12SerializeVersionedRootSignature") : nullptr);
    if (!fn)
        return HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND);
    return fn(desc, blob, error);
}

#else
// me3 0.13/0.14 default native ABI (no 'initializer' in the profile).
// The host calls this after loading the library. It does not use the output
// object. The graphics state has process lifetime, with no per-frame callbacks.
struct ModEngineConnectorShim;
struct ModEngineExtension;
extern "C" __declspec(dllexport) bool modengine_ext_init(const ModEngineConnectorShim* connector,
                                                         ModEngineExtension** extension) {
    if (!connector || !extension)
        return false;
    *extension = nullptr;
    return XeMenuInit();
}
#endif
