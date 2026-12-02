#include "lagi/garil_boss_growth_resources.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <string>
using namespace lagi;
static std::vector<std::uint8_t> load(const std::string& path) {
    std::ifstream f(path,std::ios::binary);
    return {std::istreambuf_iterator<char>(f),{}};
}
static std::uint32_t be32(const std::vector<std::uint8_t>& b,std::size_t i) {
    return (std::uint32_t(b.at(i))<<24)|(std::uint32_t(b.at(i+1))<<16)|
        (std::uint32_t(b.at(i+2))<<8)|b.at(i+3);
}
int main(int argc,char** argv) {
    assert(argc==4);
    const auto common=load(argv[1]),main=load(argv[2]);const std::string dir=argv[3];
    auto l=[&](unsigned a){return be32(main,a-0x06006000);};
    assert(l(0x0600b6e0)==0x00206510 && l(0x0600b6f0)==0x060100f2);
    assert(l(0x0600b6e4)==0x06010312 && l(0x0600b9f4)==0x06010312 && l(0x0600b9fc)==0x06010406);
    assert(l(0x0600b6d8)==0x16500 && l(0x0600b9e0)==0x00220ea4 && l(0x0600b9f8)==0x25c12000);
    auto filename=[&](unsigned level,unsigned column)->const char* {
        const auto ea=be32(common,0x6510+24*level+4*column);
        if(!ea)return nullptr;
        const auto i=ea-0x00200000;assert(i<common.size());
        return reinterpret_cast<const char*>(common.data()+i);
    };
    for(unsigned level=0;level<=8;++level) {
        const unsigned next=level<7?level+1:0;
        BossGrowthFilePlan plan{level,next,{filename(level,0),filename(level,1)},
            {filename(level,4),filename(level,5)},{filename(next,0),filename(next,1)}};
        assert(bool(plan.transition.mcb)==(level<5));
        std::vector<std::string> order;
        auto read=[&](const char* n,std::vector<std::uint8_t>& b){order.emplace_back(n);b=load(dir+"/"+n);return !b.empty();};
        BossGrowthResources resources;
        assert(!resources.sourceReady() && !resources.beginReplacement() && !resources.replacementReady());
        assert(resources.prepare(plan,read));
        assert(resources.currentLevel()==level && resources.nextFileLevel()==next);
        assert(order.size()==(level<5?6u:4u) && order[0]==plan.current.mcb && order[1]==plan.current.cgb);
        assert(order[order.size()-2]==plan.replacement.mcb && order.back()==plan.replacement.cgb);
        assert(resources.current().mcb==load(dir+"/"+plan.current.mcb));
        assert(resources.replacement().cgb==load(dir+"/"+plan.replacement.cgb));
        assert(resources.current().mcb.data()!=resources.replacement().mcb.data());
        if(level<5)assert(resources.transition().mcb==load(dir+"/"+plan.transition.mcb));
        else assert(resources.transition().mcb.empty());
        assert(!resources.prepare(plan,read));
        assert(!resources.sourceReady() && !resources.beginReplacement());
        assert(resources.sourceReady() && resources.sourceReady());
        assert(resources.beginReplacement() && !resources.beginReplacement());
        assert(!resources.replacementReady() && resources.replacementReady() && resources.replacementReady());
        resources.reset();assert(resources.stage()==BossGrowthResources::Stage::Empty && resources.current().mcb.empty());
        for(unsigned failure=0;failure<order.size();++failure) {
            unsigned calls=0;
            assert(!resources.prepare(plan,[&](const char* n,std::vector<std::uint8_t>& b){if(calls++==failure)return false;b=load(dir+"/"+n);return true;}));
            assert(resources.stage()==BossGrowthResources::Stage::Empty && resources.current().mcb.empty() && resources.transition().mcb.empty() && resources.replacement().mcb.empty());
        }
    }
}
