#pragma once
#include "lagi/garil_gigralyph_initial_rig.h"
#include <array>
#include <cstdint>

namespace lagi {
struct GigralyphInitialTarget {
    std::uint32_t flags{}, radiusBits{};
    std::uint8_t bone{},point{};
};
struct GigralyphInitialTargetGroup {
    std::array<GigralyphInitialTarget,6> entries{};
    std::uint8_t count{};
};
struct GigralyphInitialTargets {
    std::array<GigralyphInitialTargetGroup,4> large{};
    GigralyphInitialTargetGroup small{};
};
// 0605AEA4..0605AF68 and 060585EC..0605866C iterate group, bone,
// then point. The native metadata record is 20 bytes, not a host struct.
template<class Read32>
bool readGigralyphInitialTargets(const GigralyphInitialRig& rig,
    Read32 lng,GigralyphInitialTargets& out) {
    GigralyphInitialTargets result{};
    auto readGroup=[&](const GigralyphInitialModel& model,GigralyphInitialTargetGroup& group) {
        if(!model.hotpoints || !model.bones || model.targetCount>group.entries.size())return false;
        for(unsigned bone=0;bone<model.bones;++bone) {
            const auto p=lng(model.hotpoints+bone*8), n=lng(model.hotpoints+bone*8+4);
            if(n>group.entries.size()-group.count || (n && (p<0x06054000 || p>0x060ba610-20*n)))return false;
            for(unsigned point=0;point<n;++point) {
                auto& entry=group.entries[group.count++];
                entry={lng(p+20*point),lng(p+20*point+16),
                    static_cast<std::uint8_t>(bone),static_cast<std::uint8_t>(point)};
            }
        }
        return group.count==model.targetCount;
    };
    for(unsigned i=0;i<result.large.size();++i)
        if(!readGroup(rig.groups[i],result.large[i]))return false;
    if(!readGroup(rig.gigra,result.small))return false;
    out=result;return true;
}
// 06059D60: form +3BE, group index and current absolute quadrant
// select m60. Form 1 uses the all-ten row; keep the table lookup.
template<class Read8>
std::uint8_t gigralyphInitialWeight(unsigned group,unsigned quadrant,Read8 byte) {
    return group<4 && quadrant<4 ? byte(0x060B0854+16+4*group+quadrant):0;
}
// 0605AEE4..0605AEF8: one RNG call per LARGE target, before registration.
template<class Random,class Modulo>
std::int16_t gigralyphInitialHitValue(Random random,Modulo modulo) {
    return static_cast<std::int16_t>(20+modulo(10,random()));
}
}
