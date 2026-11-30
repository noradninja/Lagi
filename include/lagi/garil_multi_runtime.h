#pragma once
#include <cstdint>
struct s_workAreaCopy;

// Formation-owned mailbox, not a borrowed pointer into a disposable actor.
// The controller may set native command bits in flags while a member lives.
struct LagiGarilMultiMemberLink {
    enum class State : std::uint8_t { Empty, Pending, Ready, Failed, Retired };
    std::uint32_t flags{};
    State state=State::Empty;
};
// Native 0605D37C normal path (R6/R7 == 0). Both link and sharedFlags must
// outlive the scheduled child task. The caller owns the slot-2 allocation.
bool lagiCreateGarilMultiMember(s_workAreaCopy* formation,
    LagiGarilMultiMemberLink& link,const std::uint16_t& sharedFlags,
    unsigned index,bool variant);
