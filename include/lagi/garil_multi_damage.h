#pragma once
#include <cstdint>
#include <cstddef>

namespace lagi {
struct GarilMultiDamageState {
    std::int16_t health{}, pending{};
    bool pendingDisplay{};
};
constexpr std::int16_t garilMultiDamageWord(std::uint32_t bits) {
    const auto low=bits&0xffffu;
    return static_cast<std::int16_t>(low<0x8000u?int(low):int(low)-0x10000);
}
// 0607166C, 0607154A, 0607172C. Works directly on typed model groups
// and targetables; model storage is not allocated or retired here.
// Hooks: hitNumber(target), hitEffect(target), recordImpact(model,index),
// displayWindow(), damageNumber(value). Hit effects always run; individual
// damage numbers are suppressed for an aggregate lethal batch.
template<class Models,class Hooks>
bool garilMultiUpdateDamage(Models& models,GarilMultiDamageState& state,
    std::uint32_t& flags,std::uint8_t& meterFlags,Hooks& hooks) {
    if(flags&2u)return false;
    std::uint32_t sum=0;
    for(auto& model:models)for(unsigned i=0;i<model.m52_targetableCount;++i){
        const auto& t=model.m54_targetables[i];
        if(t.m50_flags&0x80000u)sum+=std::uint32_t(t.m58);
    }
    const bool individual=garilMultiDamageWord(sum)<state.health;
    bool hit=false;
    std::uint16_t consumed=0;
    for(std::size_t m=0;m<models.size();++m){
        auto& model=models[m];
        for(unsigned i=0;i<model.m52_targetableCount;++i){
            auto& t=model.m54_targetables[i];
            if(!(t.m50_flags&0x80000u))continue;
            hit=true;consumed=std::uint16_t(std::uint32_t(consumed)+std::uint32_t(t.m58));
            if(individual)hooks.hitNumber(t);
            meterFlags|=2u;
            t.m50_flags&=~0xA0000u;
            hooks.hitEffect(t);
            if(t.m5E_impactForce==1||t.m5E_impactForce==2)hooks.recordImpact(m,i);
        }
    }
    if(hit){
        state.health=garilMultiDamageWord(std::uint32_t(state.health)-consumed);
        state.pending=garilMultiDamageWord(std::uint32_t(state.pending)+consumed);
        state.pendingDisplay=true;
    }
    if((state.pendingDisplay&&hooks.displayWindow())||state.health<=0){
        hooks.damageNumber(state.pending);state.pending=0;state.pendingDisplay=false;
    }
    if(state.health<=0)flags|=2u;
    return hit;
}
} // namespace lagi
