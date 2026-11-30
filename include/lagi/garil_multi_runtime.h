#pragma once
#include <cstdint>
#include <array>
struct s_workAreaCopy;

// Formation-owned mailbox, not a borrowed pointer into a disposable actor.
// The controller may set native command bits in flags while a member lives.
struct LagiGarilMultiMemberLink {
    enum class State : std::uint8_t { Empty, Pending, Ready, Failed, Retired };
    std::uint32_t flags{};
    State state=State::Empty;
    s_workAreaCopy* task{}; // current generation, cleared by its Delete callback
    std::array<std::int32_t,3> world{};
};
// Native 0605D37C normal path (R6/R7 == 0). Both link and sharedFlags must
// outlive the scheduled child task. The caller owns the slot-2 allocation.
bool lagiCreateGarilMultiMember(s_workAreaCopy* formation,
    LagiGarilMultiMemberLink& link,const std::uint16_t& sharedFlags,
    unsigned index,bool variant);
// 06057EAA phase 2: replace a defeated member using R6=1, R7=side.
bool lagiRespawnGarilMultiMember(s_workAreaCopy* formation,
    LagiGarilMultiMemberLink& link,const std::uint16_t& sharedFlags,
    unsigned index,bool variant,bool negativeZ);

// 0605565C. Slot A and the mailbox are owned by the formation.
bool lagiCreateGarilMultiLead(s_workAreaCopy* formation,
    LagiGarilMultiMemberLink& link,bool variant);

struct sVec3_FP;
// 06056144. The owner retains a liveness flag until projectile retirement.
bool lagiCreateGarilMultiProjectile(s_workAreaCopy* owner,const sVec3_FP& source,
    const sVec3_FP& target,bool& active);

// 06058724. The formation sets the returned fade byte once.
std::uint8_t* lagiCreateGarilMultiPalette();

// 060585E8. Called by native overlay dispatch after the controller is wired.
s_workAreaCopy* lagiCreateGarilMultiFormation(s_workAreaCopy* owner,std::int32_t argument);
