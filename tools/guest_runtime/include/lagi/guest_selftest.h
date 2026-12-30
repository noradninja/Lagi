#pragma once
#include "lagi/guest_host_only.h"
#include <cstdint>
namespace lagi::guest {
struct SelfTestReport {
    static constexpr std::uint32_t expected_mask=0x1fu;
    std::uint32_t passed=0;
    std::uint32_t service_instructions=0;
    std::uint32_t loop_instructions=0;
    bool ok() const noexcept { return passed==expected_mask; }
};
// Original synthetic fixtures only; no disc or game state is accessed.
SelfTestReport selftest();
}
