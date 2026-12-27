#pragma once
#include <type_traits>

namespace lagi::field_callback {

// The shared dispatcher has an exact two-argument function type. Bind only
// compile-time native handlers with an audited owner/context pairing. A
// one-argument handler is called with one argument, not via a mismatched
// function-pointer cast. The caller must register the real base-subobject
// pointer and the original model context, both alive for the invocation.
// This is a native forwarding thunk, not an owner lookup or lifetime manager.
template<class BaseOwner, class DispatchTarget, class Owner, class Model, auto Handler>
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

    static void invoke(BaseOwner* base, DispatchTarget* published) {
        auto* owner = static_cast<Owner*>(base);
        if constexpr (two_arguments) {
            // The model publisher previously converted this original pointer
            // to DispatchTarget*. Round-trip back before using the Model.
            Handler(owner, reinterpret_cast<Model*>(published));
        } else if constexpr (one_argument) {
            Handler(owner);
        }
    }

    static constexpr Dispatch callback() noexcept { return &invoke; }
};

} // namespace lagi::field_callback
