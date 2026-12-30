#pragma once
#include <type_traits>

namespace lagi::field_callback {

// Optional bounded observation for an already-bound native forwarding site.
// One serial identifies the begin/return of a synchronous invocation. No
// context is dereferenced by the observer, and a return is not a claim that
// the interaction or a later scene transition succeeded. Scheduler-thread only.
template<class Site, auto Log, unsigned Limit = 64>
struct BoundedNativeModelTrace {
    static inline unsigned recorded = 0;
    static unsigned begin(const void* owner, const void* context) {
        if (recorded >= Limit) return 0;
        const unsigned serial = ++recorded;
        Log("[NativeModelCallback] site=%s serial=%u stage=begin owner=%p context=%p\n",
            Site::name, serial, const_cast<void*>(owner), const_cast<void*>(context));
        return serial;
    }
    static void end(unsigned serial) {
        if (serial)
            Log("[NativeModelCallback] site=%s serial=%u stage=return\n", Site::name, serial);
    }
};

// The shared dispatcher has an exact two-argument function type. Bind only
// compile-time native handlers with an audited owner/context pairing. A
// one-argument handler is called with one argument, not via a mismatched
// function-pointer cast. The caller must register the real base-subobject
// pointer and the original model context, both alive for the invocation.
// This is a native forwarding thunk, not an owner lookup or lifetime manager.
template<class BaseOwner, class DispatchTarget, class Owner, class Model, auto Handler, class Observer = void>
struct NativeModelThunk {
    using Dispatch = void(*)(BaseOwner*, DispatchTarget*);
    static constexpr bool two_arguments =
        std::is_same_v<decltype(Handler), void(*)(Owner*, Model*)>;
    static constexpr bool one_argument =
        std::is_same_v<decltype(Handler), void(*)(Owner*)>;
    static_assert(two_arguments || one_argument, "native model handler signature mismatch");
    static_assert(Handler != nullptr, "native model handler must exist");
    static_assert(std::is_base_of_v<BaseOwner, Owner>);
    static_assert(sizeof(Model) == sizeof(DispatchTarget));
    static_assert(alignof(Model) == alignof(DispatchTarget));

    static void forward(BaseOwner* base, DispatchTarget* published) {
        auto* owner = static_cast<Owner*>(base);
        if constexpr (two_arguments) {
            // The model publisher previously converted this original pointer
            // to DispatchTarget*. Round-trip back before using the Model.
            Handler(owner, reinterpret_cast<Model*>(published));
        } else if constexpr (one_argument) {
            Handler(owner);
        }
    }

    static void invoke(BaseOwner* base, DispatchTarget* published) {
        if constexpr (std::is_void_v<Observer>) {
            forward(base, published);
        } else {
            const unsigned serial = Observer::begin(base, published);
            forward(base, published);
            Observer::end(serial);
        }
    }

    static constexpr Dispatch callback() noexcept { return &invoke; }
};

} // namespace lagi::field_callback
