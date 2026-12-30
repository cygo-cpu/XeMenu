#pragma once
#include <atomic>
#include <d3d12.h>

namespace xe {
// Cache only known ordinary objects, never a negative GetPrivateData result.
// D3D12 owns one reference to the ticket, not the other way round. On owner
// destruction or replacement of the private value the ticket loses its last
// reference and retracts the key. The published pointers are never dereferenced.
class OrdinarySignatures {
    using Signature = ID3D12CommandSignature;
    using Key = std::atomic<Signature*>;
    static_assert(Key::is_always_lock_free);
    static constexpr unsigned capacity = 8;
    static constexpr GUID lifetime = {
        0x09bd85de, 0xd68c, 0x4296, {0x99, 0x8b, 0x34, 0xdb, 0x76, 0xd1, 0x1c, 0x97}};
    class Ticket final : public IUnknown {
        std::atomic_bool busy{false};
        std::atomic<ULONG> refs{0};
        Key* key = nullptr;

      public:
        HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** out) override {
            if (!out)
                return E_POINTER;
            *out = nullptr;
            if (!IsEqualIID(iid, __uuidof(IUnknown)))
                return E_NOINTERFACE;
            *out = static_cast<IUnknown*>(this);
            AddRef();
            return S_OK;
        }
        ULONG STDMETHODCALLTYPE AddRef() override {
            return refs.fetch_add(1, std::memory_order_relaxed) + 1;
        }
        ULONG STDMETHODCALLTYPE Release() override {
            const ULONG left = refs.fetch_sub(1, std::memory_order_acq_rel) - 1;
            if (!left) {
                key->store(nullptr, std::memory_order_release);
                // Never access this ticket again after making it reusable.
                busy.store(false, std::memory_order_release);
            }
            return left;
        }
        bool reserve(Key& dest) {
            if (busy.exchange(true, std::memory_order_acquire))
                return false;
            key = &dest;
            refs.store(1, std::memory_order_relaxed);
            return true;
        }
        bool install(Signature* owner) {
            // Keep our reservation until publication is complete. If storage
            // fails or no reference was retained, leave the slot unpublished.
            const bool held = owner->SetPrivateDataInterface(lifetime, this) == S_OK &&
                              refs.load(std::memory_order_acquire) > 1;
            if (held)
                key->store(owner, std::memory_order_release);
            Release();
            return held;
        }
    };
    alignas(64) Key keys[capacity]{};
    alignas(64) Ticket tickets[capacity]{};

  public:
    bool contains(Signature* sig) const {
        if (!sig)
            return false;
        for (const auto& key : keys)
            if (key.load(std::memory_order_acquire) == sig)
                return true;
        return false;
    }
    // Extra guard against address reuse even if another component retained
    // a ticket. Do this before any marked signature can escape onCreate.
    void forget(Signature* sig) {
        for (auto& key : keys) {
            Signature* match = sig;
            key.compare_exchange_strong(match, nullptr, std::memory_order_acq_rel);
        }
    }
    bool remember(Signature* sig) {
        if (!sig)
            return false;
        if (contains(sig))
            return true;
        // IUnknown and ID3D12CommandSignature can be different views of a
        // native object. Require the same signature view on a round trip.
        IUnknown* identity = nullptr;
        if (sig->QueryInterface(IID_PPV_ARGS(&identity)) != S_OK || !identity)
            return false;
        Signature* roundtrip = nullptr;
        const auto hr = identity->QueryInterface(IID_PPV_ARGS(&roundtrip));
        const bool same = hr == S_OK && roundtrip == sig;
        if (roundtrip)
            roundtrip->Release();
        identity->Release();
        if (!same)
            return false;
        for (unsigned i = 0; i < capacity; ++i)
            if (tickets[i].reserve(keys[i]))
                return tickets[i].install(sig);
        return false;
    }
};
} // namespace xe
