#pragma once
#include "lagi/garil_gigralyph_initial_targets.h"
namespace lagi {
struct GigralyphFormTargets {
    std::array<std::uint32_t,4> tables{};
    std::array<GigralyphInitialTargetGroup,4> groups{};
};
// 0605F746/06059CA8: replace hotpoint tables and target FLAGS in place.
// Original target objects, positions, radius and randomized hit values survive.
template<class Read32>
bool readGigralyphFormTargets(unsigned form,Read32 lng,GigralyphFormTargets& out) {
    if(form<1 || form>4)return false;
    GigralyphFormTargets result{};
    constexpr unsigned bones[]={1,2,2,6},counts[]={1,6,6,6};
    for(unsigned g=0;g<4;++g) {
        const auto list=lng(0x060AFC54+4*g);
        if(list<0x06054000 || list>0x060ba610-20)return false;
        const auto table=lng(list+4*form);result.tables[g]=table;
        if(table<0x06054000 || table>0x060ba610-8*bones[g])return false;
        auto& group=result.groups[g];
        for(unsigned bone=0;bone<bones[g];++bone) {
            const auto p=lng(table+8*bone),n=lng(table+8*bone+4);
            if(n>6u-group.count || (n && (p<0x06054000 || p>0x060ba610-20*n)))return false;
            for(unsigned point=0;point<n;++point)
                group.entries[group.count++]={lng(p+20*point),lng(p+20*point+16),
                    static_cast<std::uint8_t>(bone),static_cast<std::uint8_t>(point)};
        }
        if(group.count!=counts[g])return false;
    }
    out=result;return true;
}
}
