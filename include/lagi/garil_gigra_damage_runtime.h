#pragma once
#include <cstdint>

namespace lagi {
// 06058BDA..06058F4E. Keep the native signed-word stores, rather
// than accumulate damage in a host-width counter or saturate the sum.
inline std::int16_t gigraSignedWord(std::int32_t n) {
    const auto bits=static_cast<std::uint16_t>(n);
    return static_cast<std::int16_t>(bits<0x8000u?bits:static_cast<std::int32_t>(bits)-0x10000);
}
struct GigraDamageState {
    std::int16_t hp=600,pending{},burstBudget{};
};
inline bool gigraDamageBlocked(std::uint32_t flags) { return (flags&0x10000000u)!=0; }
inline bool gigraAcceptHit(std::uint32_t flags,std::uint32_t targetFlags) {
    return !(flags&0x90000000u) && (targetFlags&0x80000u);
}
struct GigraHitEffects {
    bool burst{},particle{},flash{},hitNumber{};
};
// Called after the hit flag test, before effects/sound and HP update.
// Nonstandard impact types still decrement the signed burst budget.
inline GigraHitEffects beginGigraHit(GigraDamageState& state,std::uint32_t& targetFlags,
    unsigned impact,unsigned form) {
    targetFlags&=~0xa0000u;
    state.burstBudget=gigraSignedWord(state.burstBudget-1);
    const bool particle=impact>=1 && impact<=3;
    const bool burst=particle && state.burstBudget>0;
    if(particle && !burst)state.burstBudget=0;
    return {burst,particle,impact==1||impact==2,form==1};
}
inline void accountGigraHit(GigraDamageState& state,std::int16_t damage) {
    state.hp=gigraSignedWord(state.hp-damage);
    if(state.hp<=0)state.hp=0;
    state.pending=gigraSignedWord(state.pending+damage);
}
enum class GigraDamageAction { None, Clear, RecreateMeter, Display, DisplayAndSignal };
// 06058E82 uses the engine gate and a strictly positive signed sum.
// Form 0 lethal damage requests the scripted transition, not victory.
inline GigraDamageAction gigraPendingDamage(const GigraDamageState& state,
    std::uint32_t flags,bool displayGate,unsigned form) {
    if(gigraDamageBlocked(flags)||!displayGate||state.pending<=0)return GigraDamageAction::None;
    if(form==0)return state.hp>0?GigraDamageAction::Clear:GigraDamageAction::RecreateMeter;
    return state.hp>0?GigraDamageAction::Display:GigraDamageAction::DisplayAndSignal;
}
// Execute the selected original meter/display/signal callbacks FIRST;
// 06058F44 resets the sum and burst budget only after they return.
inline void finishGigraPendingDamage(GigraDamageState& state,GigraDamageAction action) {
    if(action!=GigraDamageAction::None){state.pending=0;state.burstBudget=6;}
}
}
