#include "lagi/native_quadrant_observation.h"
#include "lagi/native_weak_marker_visibility.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

int main()
{
    for (unsigned q = 0; q < 4; ++q) {
        assert(lagi::nativeRadarQuadrantBit(q) == (1u << q));
        assert(lagi::nativeTargetQuadrantBit(q) == (0x80000000u >> q));
        for (unsigned status = 0; status < 65536; ++status) {
            const auto observed = lagi::observeNativeRadar(status, q);
            assert(observed.safe == (status & 15));
            assert(observed.danger == ((status >> 4) & 15));
            assert(observed.attack == ((status >> 8) & 15));
            assert(observed.quadrantBit == (1u << q));
        }
        for (unsigned mask = 0; mask < 16; ++mask) {
            const auto flags = std::uint32_t(mask) << 28;
            const bool expected = (flags & lagi::nativeTargetQuadrantBit(q)) != 0;
            assert(lagi::nativeTargetQuadrantEligible(flags, 1, q) == expected);
            assert(lagi::nativeWeakMarkerVisible(flags | 0x200000u, 1, q) == expected);
            assert(!lagi::nativeTargetQuadrantEligible(flags, 0, q));
        }
    }
    for (unsigned q : {4u, 255u, ~0u}) {
        assert(lagi::nativeRadarQuadrantBit(q) == 0);
        assert(lagi::nativeTargetQuadrantBit(q) == 0);
        assert(!lagi::nativeTargetQuadrantEligible(0xf0000000u, 1, q));
    }
    std::puts("PASS: radar nibble and target bit conventions stay distinct");
}
