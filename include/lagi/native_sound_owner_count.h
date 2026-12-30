#pragma once
#include <limits>
#include <type_traits>

namespace lagi {
// A native unsigned owner count must never wrap on an unmatched release.
// Keep existing callers responsible for their own resource requests.
template<class Count>
constexpr void nativeSoundOwnerAcquire(Count& count) noexcept
{
    static_assert(std::is_unsigned_v<Count> && !std::is_same_v<Count, bool>);
    if (count < std::numeric_limits<Count>::max()) ++count;
}

template<class Count>
constexpr void nativeSoundOwnerRelease(Count& count) noexcept
{
    static_assert(std::is_unsigned_v<Count> && !std::is_same_v<Count, bool>);
    if (count != 0) --count;
}
}
