#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <wrl/client.h>
#include <cstdio>
#include <initializer_list>
using Microsoft::WRL::ComPtr;
extern "C" __declspec(dllimport) bool XeMenuInit();
extern "C" __declspec(dllimport) unsigned XeMenuCount(unsigned);
extern "C" __declspec(dllimport) bool XeMenuCovers(ID3D12Device*, ID3D12GraphicsCommandList*);
#define CHECK(x)                                                                                           \
    do {                                                                                                   \
        if (!(x)) {                                                                                        \
            printf("FAIL line=%d\n", __LINE__);                                                            \
            return 1;                                                                                      \
        }                                                                                                  \
    } while (0)
struct ModEngineConnectorShim {};
struct ModEngineExtension;
extern "C" __declspec(dllimport) bool modengine_ext_init(const ModEngineConnectorShim*,
                                                         ModEngineExtension**);
int main(int argc, char**) {
    ModEngineConnectorShim host{};
    ModEngineExtension* unused = nullptr;
    if (argc == 1)
        CHECK(modengine_ext_init(&host, &unused) && !unused);

    D3D12_ROOT_SIGNATURE_DESC rs{};
    ComPtr<ID3DBlob> blob;
    CHECK(SUCCEEDED(
        D3D12SerializeRootSignature(&rs, D3D_ROOT_SIGNATURE_VERSION_1, blob.GetAddressOf(), nullptr)));
    ComPtr<ID3D12RootSignatureDeserializer> rsd;
    CHECK(SUCCEEDED(D3D12CreateRootSignatureDeserializer(blob->GetBufferPointer(), blob->GetBufferSize(),
                                                         IID_PPV_ARGS(rsd.GetAddressOf()))));
    CHECK(rsd->GetRootSignatureDesc()->NumParameters == 0);
    printf("PASS root signature roundtrip\n");
    ComPtr<IDXGIFactory1> fac;
    CHECK(SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(fac.GetAddressOf()))));
    unsigned tests = 0;
    for (UINT i = 0; i < 32; i++) {
        ComPtr<IDXGIAdapter1> a;
        if (FAILED(fac->EnumAdapters1(i, a.GetAddressOf())))
            break;
        DXGI_ADAPTER_DESC1 id{};
        CHECK(SUCCEEDED(a->GetDesc1(&id)));
        if (id.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
            continue;
        ComPtr<ID3D12Device> d;
        if (FAILED(D3D12CreateDevice(a.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(d.GetAddressOf()))) || !d)
            continue;
        D3D12_FEATURE_DATA_D3D12_OPTIONS7 caps{};
        if (FAILED(d->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS7, &caps, sizeof(caps))) ||
            caps.MeshShaderTier != D3D12_MESH_SHADER_TIER_NOT_SUPPORTED)
            continue;
        if (argc > 1 && !tests)
            CHECK(modengine_ext_init(&host, &unused) && !unused);
        ComPtr<ID3D12CommandSignature> sig[4];
        UINT sizes[] = {16, 20, 12, 12};
        unsigned k = 0;
        for (auto t : {D3D12_INDIRECT_ARGUMENT_TYPE_DRAW, D3D12_INDIRECT_ARGUMENT_TYPE_DRAW_INDEXED,
                       D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH, D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH_MESH}) {
            D3D12_INDIRECT_ARGUMENT_DESC arg{};
            arg.Type = t;
            D3D12_COMMAND_SIGNATURE_DESC desc{sizes[k], 1, &arg, 0};
            if (k == 3)
                CHECK(XeMenuCovers(d.Get(), nullptr));
            CHECK(S_OK == d->CreateCommandSignature(&desc, nullptr, IID_PPV_ARGS(sig[k].GetAddressOf())));
            CHECK(sig[k] && arg.Type == t && desc.ByteStride == sizes[k]);
            ComPtr<ID3D12Device> owner;
            CHECK(SUCCEEDED(sig[k]->GetDevice(IID_PPV_ARGS(owner.GetAddressOf()))) &&
                  owner.Get() == d.Get());
            CHECK(SUCCEEDED(sig[k]->SetName(L"safe graphics check")));
            k++;
        }
        CHECK(sig[2].Get() != sig[3].Get() && XeMenuCount(0) == tests + 1);
        ComPtr<ID3D12CommandAllocator> alloc;
        ComPtr<ID3D12GraphicsCommandList> list;
        CHECK(SUCCEEDED(
            d->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(alloc.GetAddressOf()))));
        CHECK(SUCCEEDED(d->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc.Get(), nullptr,
                                             IID_PPV_ARGS(list.GetAddressOf()))));
        CHECK(XeMenuCovers(d.Get(), list.Get()));
        D3D12_HEAP_PROPERTIES hp{};
        hp.Type = D3D12_HEAP_TYPE_DEFAULT;
        hp.CreationNodeMask = 1;
        hp.VisibleNodeMask = 1;
        D3D12_RESOURCE_DESC buf{};
        buf.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        buf.Width = 256;
        buf.Height = 1;
        buf.DepthOrArraySize = 1;
        buf.MipLevels = 1;
        buf.SampleDesc.Count = 1;
        buf.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        ComPtr<ID3D12Resource> args;
        CHECK(SUCCEEDED(d->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &buf,
                                                   D3D12_RESOURCE_STATE_INDIRECT_ARGUMENT, nullptr,
                                                   IID_PPV_ARGS(args.GetAddressOf()))));
        // Record only. No queue is created and no GPU work is submitted.
        list->ExecuteIndirect(sig[3].Get(), 1, args.Get(), 0, nullptr, 0);
        CHECK(XeMenuCount(1) == tests + 1 && XeMenuCount(2) == tests);
        list->ExecuteIndirect(sig[2].Get(), 1, args.Get(), 0, nullptr, 0);
        CHECK(XeMenuCount(1) == tests + 1 && XeMenuCount(2) == tests + 1);
        CHECK(SUCCEEDED(list->Close()) && d->GetDeviceRemovedReason() == S_OK);
        tests++;
        printf("PASS adapter=%u basic=3 mesh_guarded=1 mesh_not_recorded=1 ordinary_recorded=1 "
               "queue_submissions=0\n",
               i);
    }
    return tests ? 0 : 2;
}
