#include "lagi/field_callback_boundary.h"
#include <cassert>
#include <cstdint>
static void callable() {}
int main() {
    using namespace lagi::field_callback;
    static_assert(!unresolved_guest_address(0));
    static_assert(!unresolved_guest_address(0x05ffffff));
    static_assert(unresolved_guest_address(0x06000000));
    static_assert(unresolved_guest_address(0x06055b74));
    static_assert(unresolved_guest_address(0x060fffff));
    static_assert(!unresolved_guest_address(0x06100000));
    static_assert(!unresolved_guest_address(0x81000001));
    assert(!unresolved_guest_callback(&callable));
    assert(unresolved_guest_callback(reinterpret_cast<void*>(std::uintptr_t(0x06055b74))));
}
