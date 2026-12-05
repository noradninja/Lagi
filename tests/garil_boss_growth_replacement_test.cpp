#include "lagi/garil_boss_growth_replacement.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <string>
using namespace lagi;
using Bytes=std::vector<std::uint8_t>;
static Bytes read(const std::string& name){std::ifstream f(name,std::ios::binary);return Bytes(std::istreambuf_iterator<char>(f),{});}
static void set32(Bytes& d,std::size_t o,std::uint32_t v){assert(o+4<=d.size());for(unsigned i=0;i<4;++i)d[o+i]=std::uint8_t(v>>(24-8*i));}
static unsigned u16(const Bytes& d,std::size_t o){return unsigned(d.at(o))*256+d.at(o+1);}
static unsigned u32(const Bytes& d,std::size_t o){return (u16(d,o)<<16)|u16(d,o+2);}
int main(int argc,char** argv){
    assert(argc==2);const std::string dir=std::string(argv[1])+"/";
    const auto common=read(dir+"COMMON.DAT");
    constexpr unsigned expectedBones[]={32,32,31,33,30},expectedQuads[]={300,299,295,296,298};
    constexpr unsigned expectedCgb[]={13952,14944,15648,15168,15776};
    for(unsigned level=1;level<=5;++level){
        const auto mcb=read(dir+"DRAGON"+std::to_string(level)+".MCB");
        const auto cgb=read(dir+"DRAGON"+std::to_string(level)+".CGB");
        const auto row=0x65e8+92*level+8;
        BossGrowthReplacementKeys k{u16(common,row),u16(common,row+2),u16(common,row+4),u16(common,row+4)+8,18};
        BossGrowthReplacementInfo info{};
        assert(preflightBossGrowthReplacement(mcb,cgb,k,info));
        assert(info.bones==expectedBones[level-1]&&info.quads==expectedQuads[level-1]&&info.animations==18);
        assert(info.textureBytes==expectedCgb[level-1]&&info.highestTextureEnd==cgb.size());
        // No output publication on any rejected source.
        BossGrowthReplacementInfo unchanged=info;
        auto reject=[&](const Bytes& model,const Bytes& tex,const BossGrowthReplacementKeys& keys){
            assert(!preflightBossGrowthReplacement(model,tex,keys,unchanged));assert(unchanged.textureBytes==info.textureBytes&&unchanged.quads==info.quads);
        };
        auto bad=mcb;set32(bad,k.body,0);reject(bad,cgb,k);
        bad=mcb;set32(bad,k.body,0xffffffffu);reject(bad,cgb,k);
        bad=mcb;auto root=u32(bad,k.body);set32(bad,root+4,root);reject(bad,cgb,k);
        bad=mcb;set32(bad,k.pose,static_cast<unsigned>(bad.size()-4));reject(bad,cgb,k);
        bad=mcb;set32(bad,k.firstAnimation,0);reject(bad,cgb,k);
        bad=mcb;set32(bad,u32(bad,k.firstAnimation)+8,0xffffffffu);reject(bad,cgb,k);
        bad=mcb;auto a=u32(bad,k.firstAnimation);auto h=a+u32(bad,a+8);bad[h]=0x80;reject(bad,cgb,k);
        bad=mcb;assert(u16(bad,h+12)==0);set32(bad,h+20+6*4,0xffffffffu);reject(bad,cgb,k);
        bad=mcb;bad.resize(bad.size()-4);reject(bad,cgb,k);
        bad=cgb;bad.pop_back();reject(mcb,bad,k);bad.resize(bossGrowthCanonicalTextureCapacity+1);reject(mcb,bad,k);
        auto keys=k;keys.animationCount=19;reject(mcb,cgb,keys);
        keys=k;keys.firstAnimation=0xfffffffc;reject(mcb,cgb,keys);
    }
}
