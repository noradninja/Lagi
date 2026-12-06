#include "lagi/e021_effect_sprite.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <map>
using namespace lagi;
struct Bytes {
    std::vector<std::uint8_t> b;unsigned base=0x06054000;
    bool span(unsigned a,std::size_t n)const{return a>=base&&a-base<=b.size()&&n<=b.size()-(a-base);}
    unsigned byte(unsigned a)const{return b.at(a-base);}
    unsigned word(unsigned a)const{return byte(a)*256+byte(a+1);}
    std::uint32_t longword(unsigned a)const{return std::uint32_t(word(a))*65536+word(a+2);}
};
int main(int argc,char** argv){
    assert(argc==3);std::ifstream f(argv[1],std::ios::binary),tex(argv[2],std::ios::binary|std::ios::ate);Bytes prg{{std::istreambuf_iterator<char>(f),{}}};
    auto size=std::size_t(tex.tellg());assert(size==51616);
    std::map<unsigned,unsigned> counts;unsigned scenarios=0;
    for(unsigned i=0;i<208;++i){auto row=0x06060370+12*i;
        if(prg.longword(row+8)!=0x060582b2)continue;
        auto a=prg.longword(row+4);E021SpritePlan p;assert(decodeE021Sprite(prg,a,size,p));assert(p.slot==2&&p.repeat==1);
        ++counts[prg.longword(a+16)];unsigned cycle=0;for(auto& frame:p.frames)cycle+=frame.delay;
        for(unsigned stride=1;stride<=16;++stride){
            E021SpriteClock s;assert(s.start(200,p.repeat));unsigned ticks=0;
            auto verify=[&]{
                assert(s.finished==(ticks>=2*cycle+2));
                if(ticks==0){assert(s.phase==0);return;}
                if(ticks>=2*cycle+1){assert(s.phase==2&&s.index==0&&s.delay==0);return;}
                unsigned elapsed=(ticks-1)%cycle,index=0;while(elapsed>=p.frames[index].delay){elapsed-=p.frames[index].delay;++index;}
                assert(s.phase==1&&s.index==index&&s.delay==elapsed);
            };
            verify();assert(s.update(p,false,200));++ticks;verify();assert(s.update(p,false,200));verify();
            for(unsigned left=200;left;){unsigned n=std::min(left,stride);left-=n;ticks+=n;assert(s.update(p,false,left));verify();}
            assert(s.finished);++scenarios;
        }
    }
    assert((counts==std::map<unsigned,unsigned>{{0x0605e810,49},{0x0605e9b4,53},{0x0605eab0,50},{0x0605ec38,36},{0x0605ed6c,13}}));assert(scenarios==3216);
    E021SpritePlan p;assert(decodeE021Sprite(prg,0x0605efb4,size,p));assert(p.frames.size()==15);
    auto reject=[&](unsigned a,std::uint8_t b){auto& byte=prg.b.at(a-prg.base);auto before=byte;byte=b;assert(!decodeE021Sprite(prg,0x0605efb4,size,p));assert(p.frames.size()==15);byte=before;};
    reject(0x0605efb4,0xff);reject(0x0605efb4+16,0xff);reject(0x0605efb4+21,2);reject(0x0605e810,1);reject(0x0605e810+1,0);reject(0x0605e810+2,0);reject(0x0605e810+6,0xff);reject(0x0605e810+10,0xff);reject(0x0605e810+28*14,0);
    assert(!decodeE021Sprite(prg,0x0605efb4,0,p));
    E021SpriteClock s;assert(!s.start(-1,1)&&s.start(5,1));assert(!s.update(p,false,7)&&!s.update(p,false,-1));assert(s.update(p,true,0)&&s.phase==1);assert(s.update(p,true,0)&&s.index==1);
    E021SpriteClip clip{-176,176,-112,112,-512,511,-512,511};
    std::array<std::int32_t,4> r{-900,900,900,-900};assert(e021ClipSprite(r,clip)&&(r==std::array<std::int32_t,4>{-512,511,511,-512}));
    for(auto xy:std::array<std::array<std::int32_t,4>,4>{{{{-180,0,-177,1}},{{177,0,180,1}},{{0,-120,1,-113}},{{0,120,1,113}}}})assert(!e021ClipSprite(xy,clip));
    for(unsigned z:{0u,1u,0x400000u,0x7fffffffu,0xffffffffu})for(unsigned reciprocal:{0u,0x200u,0xffffffffu})assert(e021SpriteBucket(z,reciprocal)==std::uint16_t((std::uint64_t(z)*reciprocal)>>16));
}
