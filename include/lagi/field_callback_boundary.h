#pragma once
#include <cstdint>
#include <type_traits>

namespace lagi::field_callback {
// SH-2 work-RAM addresses are data on the native host, never callable ARM
// function pointers. This deliberately detects the demonstrated guest range;
// it does not certify arbitrary native pointers.
constexpr bool unresolved_guest_address(std::uintptr_t address) noexcept {
    return address >= 0x06000000u && address < 0x06100000u;
}

// Resolve only the currently published native field context. The caller owns
// the lifetime of each non-null pointer; this is not a stale-pointer verifier.
// No publication or work-area dereference is possible while the field, its
// subfield or the interaction list has not been created (or is being cleared).
template<class Field>
auto publication_list(Field* field) noexcept -> decltype(field->m8_pSubFieldData->m340_pLCS) {
    if (!field || !field->m8_pSubFieldData) return nullptr;
    return field->m8_pSubFieldData->m340_pLCS;
}

enum class CallbackKind { none, native_candidate, unresolved_guest };

template<class Pointer>
CallbackKind classify(Pointer callback) noexcept {
    static_assert(std::is_pointer_v<Pointer>);
    if (!callback) return CallbackKind::none;
    return unresolved_guest_address(reinterpret_cast<std::uintptr_t>(callback))
        ? CallbackKind::unresolved_guest : CallbackKind::native_candidate;
}

template<class Pointer>
bool unresolved_guest_callback(Pointer callback) noexcept {
    return classify(callback) == CallbackKind::unresolved_guest;
}

// Image identity is supplied by the runtime owner, not derived from the
// address alone. Different images may overlap the same guest address range.
// No global registry, dynamic lookup, or address-only cross-image fallback.
struct GuestIdentity {
    const void* image = nullptr;
    std::uintptr_t address = 0;
};

enum class BindingResult { unchanged, bound, unavailable };

template<class Pointer>
struct Registration {
    Pointer callback;
    BindingResult result;
};

// Existing native and intentionally null callbacks must remain unchanged.
// An unresolved guest address is preserved, never converted to null or to a
// dummy callback. The two-argument API below is the explicit typed handoff
// for an upstream-owned handler at its registration site.
template<class Pointer>
Registration<Pointer> prepare_registration(Pointer input) noexcept {
    return {input, unresolved_guest_callback(input)
        ? BindingResult::unavailable : BindingResult::unchanged};
}

template<class Fn>
struct NativeBinding {
    static_assert(std::is_pointer_v<Fn> &&
                  std::is_function_v<std::remove_pointer_t<Fn>>);
    GuestIdentity guest;
    Fn handler;
};

template<class Fn>
Registration<Fn> prepare_registration(Fn input, GuestIdentity guest,
                                      NativeBinding<Fn> binding) noexcept {
    auto result = prepare_registration(input);
    if (result.result != BindingResult::unavailable) return result;
    if (!guest.image || guest.image != binding.guest.image ||
        guest.address != reinterpret_cast<std::uintptr_t>(input) ||
        guest.address != binding.guest.address ||
        classify(binding.handler) != CallbackKind::native_candidate)
        return result;
    return {binding.handler, BindingResult::bound};
}
}
