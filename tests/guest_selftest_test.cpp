#include "lagi/guest_selftest.h"
#include <cstdio>
int main() {
    auto r=lagi::guest::selftest();
    std::printf("GuestCompatProbe passed=%02X expected=%02X serviceInstructions=%u loopInstructions=%u\n",
                unsigned(r.passed),unsigned(r.expected_mask),
                unsigned(r.service_instructions),unsigned(r.loop_instructions));
    return r.ok() ? 0 : 1;
}
