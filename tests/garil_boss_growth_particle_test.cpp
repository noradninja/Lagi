#include "lagi/garil_boss_growth_particle.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
#include <string>
using namespace lagi;
struct Original {
    std::vector<unsigned char> bytes;unsigned base;
    Original(const char* name,unsigned b):base(b){std::ifstream f(name,std::ios::binary);bytes.assign(std::istreambuf_iterator<char>(f),{});}
    unsigned word(unsigned a)const{const auto i=a-base;assert(i+1<bytes.size());return unsigned(bytes[i])*256+bytes[i+1];}
    unsigned longword(unsigned a)const{return (word(a)<<16)|word(a+2);}
};
struct Matrix {
    std::string calls;BossGrowthEffectVec pos{},rot{};
    void push(){calls+='P';}
    void translate(const BossGrowthEffectVec& v){calls+='T';pos=v;}
    void rotateYXZ(const BossGrowthEffectVec& v){calls+='R';rot=v;}
    BossGrowthEffectVec transform(BossGrowthEffectVec v){calls+='X';return {v[0]+pos[0],v[1]+pos[1],v[2]+pos[2]};}
    void pop(){calls+='p';}
};
int main(int argc,char** argv){
    assert(argc==3);const Original b(argv[1],0x06054000),m(argv[2],0x06006000);
    assert(b.longword(0x060acea8)==0x06085a10 && b.longword(0x060aceac)==0x06085ae4);
    assert(b.word(0x06085b9a)==0xe648 && b.longword(0x06085c28)==0x060acea4);
    assert(b.longword(0x06085c30)==0x06036388 && b.longword(0x06085c34)==0x10000 && b.longword(0x06085c38)==0x06035664);
    assert(b.word(0x06085a18)==0x84e1 && b.word(0x06085a52)==0xe040 && b.word(0x06085a74)==0x3238 && b.word(0x06085a7a)==0x4315 && b.word(0x06085a94)==0x80e1);
    assert(b.word(0x06085aa0)==0x01a0 && b.word(0x06085aa2)==0x01a4 && b.word(0x06085aa4)==0x01a8);
    assert(b.longword(0x06085c08)==0x06035644 && b.longword(0x06085c0c)==0x06035bc0 && b.longword(0x06085c10)==0x06035c48 && b.longword(0x06085c14)==0x06035d70 && b.longword(0x06085c18)==0x06036034 && b.longword(0x06085c1c)==0x06035c38);
    assert(b.longword(0x06085c20)==0x060ace9c && b.longword(0x06085c24)==0x0602ccfc);
    for(unsigned i=0;i<4;++i)assert(bossGrowthParticleColors[i]==b.word(0x060ace9c+2*i));
    assert(bossGrowthParticleControl==m.word(0x0602cc24));
    assert(bossGrowthParticleMode==(m.word(0x0602cc20)|m.word(0x0602ce2c)));
    assert(m.word(0x060363a8)==0xd150 && m.longword(0x060364ec)==0x04000000 && m.longword(0x060364f0)==0xfc000000);
    assert(m.word(0x06035664)==0x2448 && m.word(0x06035670)==0x1150 && m.word(0x0603567a)==0x5017);
    unsigned angleCalls=0;auto angles=[&](const auto& v){++angleCalls;assert(v==BossGrowthEffectVec({-409,17,819}));return BossGrowthEffectVec{11,-22,33};};
    unsigned cases=0;
    for(unsigned rng=0;rng<256;++rng){
        BossGrowthEffectParticle input;input.position={100,-200,300};input.velocity={-409,17,819};input.axisExtent=409;input.duration=rng&0x19;
        auto s=makeBossGrowthParticle(input,angles);assert(s.rotation==BossGrowthEffectVec({11,-22,0}));assert(s.scale==65536 && !s.moved);
        const auto step=input.duration?65536/input.duration:INT32_MAX;assert(s.decay==step);
        unsigned ticks=0;const BossGrowthEffectVec scroll{13,-19,23};
        while(!s.finished){
            const auto line=bossGrowthParticleLocalLine(s);
            const auto product=std::int64_t(s.scale)*input.axisExtent;
            assert(line[0][2]==product/65536 && line[1][2]==(-product-65535)/65536);
            Matrix mat;const auto transformed=bossGrowthParticleViewLine(s,mat);
            assert(mat.calls=="PTRXXp" && mat.rot==s.rotation);
            assert(transformed[0][2]==s.position[2]+line[0][2]);
            stepBossGrowthParticle(s,scroll);++ticks;assert(ticks<=26);
            for(unsigned a=0;a<3;++a)assert(s.position[a]==input.position[a]+int(ticks)*input.velocity[a]+int(ticks-1)*scroll[a]);
            assert(s.scale==65536-std::int64_t(ticks)*step);++cases;
        }
        assert(ticks==(65536+std::int64_t(step)-1)/step);
        const auto old=s;stepBossGrowthParticle(s,scroll);assert(s.position==old.position && s.scale==old.scale);
    }
    assert(angleCalls==256 && cases==3360);
    BossGrowthEffectParticle v;v.velocity={0,-1,0};auto s=makeBossGrowthParticle(v,angles);assert(s.rotation==BossGrowthEffectVec({-0x04000000,0,0}));
    v.velocity[1]=0;s=makeBossGrowthParticle(v,angles);assert(s.rotation==BossGrowthEffectVec({0x04000000,0,0}));assert(angleCalls==256);
    s.position={INT32_MAX,INT32_MIN,0};s.velocity={1,-1,0};s.decay=1;stepBossGrowthParticle(s,{});assert(s.position==BossGrowthEffectVec({INT32_MIN,INT32_MAX,0}));
}
