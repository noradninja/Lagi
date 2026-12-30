#include "lagi/native_sound_owner_count.h"
#include <cassert>
#include <cstdint>
#include <limits>

int main()
{
    std::uint8_t count = 0;
    // Regression: unmatched releases must not poison the next zero gate.
    for (unsigned i = 0; i < 8; ++i) {
        lagi::nativeSoundOwnerRelease(count);
        assert(count == 0);
    }
    for (unsigned i = 0; i < 8; ++i) {
        assert(count == 0);
        lagi::nativeSoundOwnerAcquire(count);
        assert(count == 1);
        lagi::nativeSoundOwnerRelease(count);
    }
    // Overlapping legitimate owners still use the same zero gate.
    for (unsigned i = 0; i < 8; ++i) lagi::nativeSoundOwnerAcquire(count);
    for (unsigned i = 8; i > 0; --i) {
        assert(count == i);
        lagi::nativeSoundOwnerRelease(count);
    }
    assert(count == 0);
    count = std::numeric_limits<decltype(count)>::max();
    lagi::nativeSoundOwnerAcquire(count);
    assert(count == 255);
    for (unsigned i = 255; i > 0; --i) {
        assert(count == i);
        lagi::nativeSoundOwnerRelease(count);
    }
    assert(count == 0);
}
