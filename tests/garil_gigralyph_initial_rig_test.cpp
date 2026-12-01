#include "lagi/garil_gigralyph_initial_rig.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <set>
#include <vector>
int main(int argc,char** argv) {
    assert(argc==3);
    std::ifstream p(argv[1],std::ios::binary),m(argv[2],std::ios::binary);
    const std::vector<unsigned char> prg((std::istreambuf_iterator<char>(p)),{}),bundle((std::istreambuf_iterator<char>(m)),{});
    assert(prg.size()==419380 && bundle.size()==347868);
    auto byte=[&](std::uint32_t a){return unsigned(prg.at(a-0x06054000));};
    auto word=[&](std::uint32_t a){return byte(a)*256+byte(a+1);};
    auto lng=[&](std::uint32_t a){return word(a)*65536+word(a+2);};
    auto mcb=[&](std::uint32_t a){return (std::uint32_t(bundle.at(a))<<24)|(std::uint32_t(bundle.at(a+1))<<16)|(std::uint32_t(bundle.at(a+2))<<8)|bundle.at(a+3);};
    auto nodes=[&](auto&& self,std::uint32_t a,std::set<std::uint32_t>& seen)->unsigned {
        if(!a)return 0;
        assert(a+12<=bundle.size() && seen.insert(a).second && mcb(a)<bundle.size());
        return 1+self(self,mcb(a+4),seen)+self(self,mcb(a+8),seen);
    };
    lagi::GigralyphInitialRig d;
    assert(lagi::readGigralyphInitialRig(d,byte,word,lng));
    assert(d.npcSlot==8 && d.largeMeterEntry==24 && d.smallMeterEntry==23 && d.paletteEA==0x060AEF04);
    unsigned total=0;
    auto check=[&](const lagi::GigralyphInitialModel& model){
        std::set<std::uint32_t> seen;
        assert(nodes(nodes,mcb(model.hierarchy),seen)==model.bones);
        auto pose=mcb(model.pose);assert(pose && pose+36u*model.bones<=bundle.size());
        total+=model.targetCount;
    };
    check(d.core);for(const auto& group:d.groups)check(group);check(d.gigra);
    assert(total==23);
    assert((d.groups[0].localPositionBits==std::array<std::uint32_t,3>{0,0xffff94cd,0x1000}));
    assert((d.groups[1].localPositionBits==std::array<std::uint32_t,3>{0x999,0,0x1000}));
    assert((d.groups[2].localPositionBits==std::array<std::uint32_t,3>{0xfffff667,0,0x1000}));
    assert((d.groups[3].localPositionBits==std::array<std::uint32_t,3>{0,0xfffffb34,0xfffff99a}));
    auto bad=[&](std::uint32_t a){return a==0x060AF8B8?0u:lng(a);};
    assert(!lagi::readGigralyphInitialRig(d,byte,word,bad));
}
