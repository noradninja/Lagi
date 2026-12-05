#include "lagi/garil_boss_growth_effect.h"
#include <cassert>
#include <vector>
#include <fstream>
#include <iterator>
using namespace lagi;
int main(int argc,char** argv) {
    assert(argc==2);
    std::ifstream f(argv[1],std::ios::binary);
    const std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(f)),{});
    auto word=[&](unsigned a){const auto i=a-0x06054000u;assert(i+1<bytes.size());return unsigned(bytes[i])*256+bytes[i+1];};
    assert(word(0x06060a14)==0xfe67 && word(0x06060a16)==0x333 && word(0x06060a18)==0xff34 && word(0x06060a1a)==0x199);
    assert(word(0x0606094a)==0xc919 && word(0x06060958)==0xe07a);
    assert(word(0x06060a5c)==0xfc && word(0x06060c00)==0x120 && word(0x06060bfe)==0x12c && word(0x06060c0a)==0x138 && word(0x06060c10)==0x108);
    assert(word(0x06060c18)==2 && word(0x06060c1a)==0 && word(0x06060c20)==0x1e && word(0x06060c22)==0);
    assert(word(0x06060d30)==0xe628);
    BossGrowthEffectState state;
    BossGrowthEffectHotpoints points{};
    points[3]={1000,2000,-3000}; points[4]={2000,1900,-2900};points[5]={-1000,3000,-2000};points[1]={1001,1999,-3001};
    unsigned draws=0;auto random=[&](){++draws;return 0u;};
    std::vector<BossGrowthEffectParticle> out; auto emit=[&](const auto& p){out.push_back(p);};
    for(unsigned i=0;i<31;++i){stepBossGrowthEffect(state,points,random,emit);assert(out.size()==(i+1)*5);}
    assert(state.phase==1 && state.timer==30 && !state.finished);
    assert(out[0].position==BossGrowthEffectVec({796,1796,-3204}));assert(out[0].velocity==BossGrowthEffectVec({-409,-409,819}));
    assert(out[0].duration==0 && out[0].axisExtent==409 && out[0].type==3);
    for(unsigned t=1;t<=30;++t){
        const auto before=out.size();stepBossGrowthEffect(state,points,random,emit);assert(out.size()==before+15);
        for(unsigned k=0;k<3;++k){const unsigned index=std::array<unsigned,3>{4,5,1}[k];for(unsigned a=0;a<3;++a){const auto product=std::int64_t(t*65536/30)*2*(points[index][a]-points[3][a]);const auto q=product>=0?product/65536:(product-65535)/65536;assert(out[before+k*5].position[a]==points[3][a]+q-204);}}
    }
    assert(out.size()==605 && draws==4840 && state.timer==0);
    stepBossGrowthEffect(state,points,random,emit);assert(state.phase==2 && !state.finished);
    stepBossGrowthEffect(state,points,random,emit);assert(state.finished);
    stepBossGrowthEffect(state,points,random,emit);assert(out.size()==605 && draws==4840);
    assert(growthEffectAdd(INT32_MAX,1)==INT32_MIN && growthEffectSub(INT32_MIN,1)==INT32_MAX);
    assert(growthEffectMul(0x8000,-1)==-1);
}
