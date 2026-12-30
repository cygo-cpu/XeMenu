// Isolated CPU microbenchmark. Compile this translation unit against either
// release's src. No game, import edits, device table edits or queue submission.
#include <XeMenu.cpp>
#include <LocalLight.cpp>
#include <algorithm>
#include <array>
#include <cstdlib>
#include <vector>
#include <thread>
#if __has_include(<ordinary.hpp>)
#define HAS_ORDINARY 1
#else
#define HAS_ORDINARY 0
#endif

// The counters below keep the test stubs observable. No file I/O in timed samples.
static volatile unsigned messages = 0;
static volatile unsigned sinkCalls = 0;
static volatile UINT64 sinkOffset = 0;
static volatile unsigned decodeCalls = 0;
bool xe::openLog(bool) {
    return false;
}
__declspec(noinline) void xe::record(const char*, ...) {
    messages = messages + 1;
}
static HRESULT STDMETHODCALLTYPE nativeCreate(Device* device, const Desc* desc, ID3D12RootSignature* root,
                                              REFIID iid, void** result) {
    return device->CreateCommandSignature(desc, root, iid, result);
}
__declspec(noinline) static void STDMETHODCALLTYPE sink(List*, Sig*, UINT, ID3D12Resource*, UINT64 offset,
                                                        ID3D12Resource*, UINT64) {
    sinkCalls = sinkCalls + 1;
    sinkOffset = offset;
}
__declspec(noinline) static S WINAPI decoded(const void*, S, void*, S n, int, int, int, void*, S, void*,
                                             void*, void*, S, int) {
    decodeCalls = decodeCalls + 1;
    return n;
}
// Keep the same indirect call boundary in both binaries.
static Exec volatile call = onIndirect;
static Decoder volatile decode = onDecode;
static LARGE_INTEGER freq;
static long long tick() {
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t.QuadPart;
}
static void report(const char* path, int sample, unsigned n, long long elapsed) {
    if (sample >= 0)
        std::printf("sample,%s,%d,%u,%.4f\n", path, sample, n, 1e9 * elapsed / freq.QuadPart / n);
}
#define REQUIRE(expr)                                                                                      \
    do {                                                                                                   \
        if (!(expr)) {                                                                                     \
            std::printf("FAIL line=%d\n", __LINE__);                                                       \
            return 1;                                                                                      \
        }                                                                                                  \
    } while (0)
static bool createSig(Device* d, ComPtr<Sig>& sig, D3D12_INDIRECT_ARGUMENT_TYPE type) {
    D3D12_INDIRECT_ARGUMENT_DESC arg{};
    arg.Type = type;
    const UINT stride = type == D3D12_INDIRECT_ARGUMENT_TYPE_DRAW           ? 16u
                        : type == D3D12_INDIRECT_ARGUMENT_TYPE_DRAW_INDEXED ? 20u
                                                                            : 12u;
    Desc desc{stride, 1, &arg, 0};
    return onCreate(d, &desc, nullptr, __uuidof(Sig),
                    reinterpret_cast<void**>(sig.ReleaseAndGetAddressOf())) == S_OK &&
           sig;
}
static int evaluate(Device* device, List* list, bool stress) {
    targets[0] = {device->GetAdapterLuid()};
    numTargets = 1;
    devs[0] = {*reinterpret_cast<void***>(device), nativeCreate};
    numDev = 1;
    lists[0] = {*reinterpret_cast<void***>(list), sink};
    // Reproduce a three-table setup. Only the matching entry may be called.
    lists[1] = {nullptr, nullptr};
    lists[2] = {nullptr, nullptr};
    numLists = 3;
    active.store(true, std::memory_order_release);
    realDecode = decoded;
    ComPtr<Sig> sig[4];
    REQUIRE(createSig(device, sig[0], D3D12_INDIRECT_ARGUMENT_TYPE_DRAW));
    REQUIRE(createSig(device, sig[1], D3D12_INDIRECT_ARGUMENT_TYPE_DRAW_INDEXED));
    REQUIRE(createSig(device, sig[2], D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH));
    REQUIRE(createSig(device, sig[3], D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH_MESH));
    auto execute = [&](Sig* s, UINT64 offset) { call(list, s, 1, nullptr, offset, nullptr, 0); };
    ComPtr<Sig> alias;
    REQUIRE(sig[3]->QueryInterface(IID_PPV_ARGS(&alias)) == S_OK);
    execute(sig[3].Get(), 1);
    execute(alias.Get(), 2);
    REQUIRE(sinkCalls == 0 && XeMenuCount(1) == 2);
    for (unsigned i = 0; i < 3; i++)
        execute(sig[i].Get(), i);
    REQUIRE(sinkCalls == 3 && sinkOffset == 2 && XeMenuCount(2) == 3);
#if HAS_ORDINARY
    REQUIRE(ordinary.contains(sig[0].Get()) && ordinary.contains(sig[1].Get()) &&
            ordinary.contains(sig[2].Get()));
    REQUIRE(!ordinary.contains(sig[3].Get()) && !ordinary.contains(alias.Get()) &&
            !ordinary.contains(nullptr));
    if (stress) {
        ComPtr<Sig> extra[8];
        for (auto& x : extra)
            REQUIRE(createSig(device, x, D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH));
        REQUIRE(ordinary.contains(extra[4].Get()) && !ordinary.contains(extra[5].Get()));
        execute(extra[5].Get(), 5);
        execute(alias.Get(), 6);
        REQUIRE(sinkCalls == 4 && sinkOffset == 5 && XeMenuCount(1) == 3);
        for (auto& x : extra) {
            auto key = x.Get();
            x.Reset();
            REQUIRE(!ordinary.contains(key));
        }
        // Explicitly simulate the invalidation step for a reused address.
        REQUIRE(createSig(device, extra[0], D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH));
        REQUIRE(ordinary.contains(extra[0].Get()));
        ordinary.forget(extra[0].Get());
        REQUIRE(!ordinary.contains(extra[0].Get()));
        execute(extra[0].Get(), 7);
        REQUIRE(sinkCalls == 5 && sinkOffset == 7);
        extra[0].Reset();
        unsigned reused = 0;
        for (unsigned i = 0; i < 256; i++) {
            ComPtr<Sig> a, b;
            REQUIRE(createSig(device, a, D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH));
            auto k = a.Get();
            REQUIRE(ordinary.contains(k));
            a.Reset();
            REQUIRE(!ordinary.contains(k));
            REQUIRE(createSig(device, b, D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH_MESH));
            reused += k == b.Get();
            REQUIRE(!ordinary.contains(b.Get()));
            execute(b.Get(), 9);
        }
        REQUIRE(sinkCalls == 5 && XeMenuCount(1) == 259);
        // Native object creation/destruction on four threads, constant live
        // keys plus new ones. No concurrent writes to the recording sink.
        std::atomic_uint errors{0};
        std::thread workers[4];
        for (auto& worker : workers)
            worker = std::thread([&]() {
                for (int i = 0; i < 512; i++) {
                    ComPtr<Sig> x;
                    if (!createSig(device, x, D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH) ||
                        !ordinary.contains(x.Get()) || !ordinary.contains(sig[0].Get()) ||
                        ordinary.contains(alias.Get()))
                        ++errors;
                }
            });
        for (auto& worker : workers)
            worker.join();
        REQUIRE(!errors.load());
        std::printf("PASS hit, alias, overflow, release, revoke, 256 guard cycles, address_reuse=%u, "
                    "concurrent=2048\n",
                    reused);
        return 0;
    }
#else
    (void)stress;
#endif

    // One uncached ordinary object, created directly by the unmodified device.
    D3D12_INDIRECT_ARGUMENT_DESC basic{};
    basic.Type = D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH;
    Desc desc{12, 1, &basic, 0};
    ComPtr<Sig> other;
    REQUIRE(device->CreateCommandSignature(&desc, nullptr, IID_PPV_ARGS(&other)) == S_OK);
#if HAS_ORDINARY
    REQUIRE(!ordinary.contains(other.Get()));
#endif
    Sig* stream[] = {sig[0].Get(), sig[1].Get(), sig[2].Get(), sig[2].Get()};
    std::array<unsigned char, 8192> raw{};
    constexpr unsigned n = 400000;
    for (int sample = -2; sample < 9; ++sample) {
        unsigned before = sinkCalls;
        auto start = tick();
        for (unsigned i = 0; i < n; ++i)
            execute(stream[i & 3], i);
        report("ordinary", sample, n, tick() - start);
        REQUIRE(sinkCalls == before + n && sinkOffset == n - 1);
        start = tick();
        for (unsigned i = 0; i < n / 4; i++)
            execute(other.Get(), i);
        report("uncached", sample, n / 4, tick() - start);
        REQUIRE(sinkCalls == before + n + n / 4 && sinkOffset == n / 4 - 1);
        unsigned skipped = XeMenuCount(1);
        start = tick();
        for (unsigned i = 0; i < n / 8; i++)
            execute(sig[3].Get(), i);
        report("guard", sample, n / 8, tick() - start);
        REQUIRE(XeMenuCount(1) == skipped + n / 8 && sinkCalls == before + n + n / 4);
        auto prior = decodeCalls;
        start = tick();
        for (unsigned i = 0; i < n; ++i)
            decode(nullptr, 0, raw.data(), raw.size(), 1, 0, 0, nullptr, 0, nullptr, nullptr, nullptr, 0,
                   3);
        report("nonbinder", sample, n, tick() - start);
        REQUIRE(decodeCalls == prior + n);
        // Compare setup work independently from the frequent recording path.
        start = tick();
        for (unsigned i = 0; i < 512; ++i) {
            ComPtr<Sig> tmp;
            REQUIRE(createSig(device, tmp, D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH));
        }
        report("create_release", sample, 512, tick() - start);
    }
    REQUIRE(XeMenuCount(2) == sinkCalls);
    std::printf("PASS version=%s forwarded=%u blocked=%u queue_submissions=0\n", XEMENU_VERSION,
                XeMenuCount(2), XeMenuCount(1));
    return 0;
}
int main(int argc, char** argv) {
    REQUIRE(QueryPerformanceFrequency(&freq));
    ComPtr<IDXGIFactory1> f;
    REQUIRE(SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&f))));
    for (UINT i = 0; i < 32; i++) {
        ComPtr<IDXGIAdapter1> a;
        if (FAILED(f->EnumAdapters1(i, &a)))
            break;
        DXGI_ADAPTER_DESC1 id{};
        REQUIRE(SUCCEEDED(a->GetDesc1(&id)));
        if (id.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
            continue;
        ComPtr<Device> d;
        if (FAILED(D3D12CreateDevice(a.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&d))) || !d)
            continue;
        D3D12_FEATURE_DATA_D3D12_OPTIONS7 caps{};
        if (FAILED(d->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS7, &caps, sizeof(caps))) ||
            caps.MeshShaderTier != D3D12_MESH_SHADER_TIER_NOT_SUPPORTED)
            continue;
        ComPtr<ID3D12CommandAllocator> alloc;
        ComPtr<List> list;
        REQUIRE(SUCCEEDED(d->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&alloc))));
        REQUIRE(SUCCEEDED(d->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc.Get(), nullptr,
                                               IID_PPV_ARGS(&list))));
        const int rc = evaluate(d.Get(), list.Get(), argc == 2 && !std::strcmp(argv[1], "--stress"));
        REQUIRE(SUCCEEDED(list->Close()) && d->GetDeviceRemovedReason() == S_OK);
        return rc;
    }
    return 2;
}
