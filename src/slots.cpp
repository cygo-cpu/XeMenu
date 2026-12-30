#define CINTERFACE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d12.h>
#include <stddef.h>
// Use the SDK's own interface layout; no instruction patching.
extern "C" size_t deviceSignatureSlot() {
    return offsetof(ID3D12DeviceVtbl, CreateCommandSignature) / sizeof(void*);
}
extern "C" size_t listIndirectSlot() {
    return offsetof(ID3D12GraphicsCommandListVtbl, ExecuteIndirect) / sizeof(void*);
}
