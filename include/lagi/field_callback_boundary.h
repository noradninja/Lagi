#pragma once
#include <cstdint>

namespace lagi::field_callback {
// SH-2 work-RAM addresses are data on the native host, never callable ARM
// function pointers. This deliberately detects the demonstrated guest range;
// it neither certifies arbitrary native pointers nor resolves guest functions.
constexpr bool unresolved_guest_address(std::uintptr_t address) noexcept {
    return address >= 0x06000000u && address < 0x06100000u;
}
template<class Pointer>
bool unresolved_guest_callback(Pointer callback) noexcept {
    return unresolved_guest_address(reinterpret_cast<std::uintptr_t>(callback));
}
}
