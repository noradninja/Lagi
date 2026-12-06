#include "lagi/e021_effect_model.h"
#include <cassert>
#include <fstream>
#include <iterator>
using namespace lagi;
struct Bytes{
    std::vector<std::uint8_t> b;unsigned base=0x06054000;
    bool span(unsigned a,std::size_t n)const{return a>=base&&a-base<=b.size()&&n<=b.size()-(a-base);}
    unsigned byte(unsigned a)const{return b.at(a-base);}
    unsigned word(unsigned a)const{return byte(a)*256+byte(a+1);}
    std::uint32_t longword(unsigned a)const{return std::uint32_t(word(a))*65536+word(a+2);}
};
static std::vector<std::uint8_t> read(const char* p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char** argv){
    assert(argc==4);Bytes prg{read(argv[1])};auto mcb=read(argv[2]),cgb=read(argv[3]);
    unsigned events=0,scenarios=0;
    for(unsigned i=0;i<208;++i){const auto row=0x06060370+12*i;if(prg.longword(row+8)!=0x060583fa)continue;
        E021ModelEffectPlan p;assert(decodeE021ModelEffect(prg,prg.longword(row+4),p));assert(preflightE021EffectModel(mcb,cgb.size(),p));++events;
        for(int stride=1;stride<=16;++stride){
            E021ModelEffectClock s;assert(s.start(200,p.repeat));unsigned steps=0,ticks=0;
            auto step=[&]{return (steps++)%11;};
            auto verify=[&]{assert(steps==std::min(ticks,22u));assert(s.finished==(ticks>=23));assert(s.phase==(ticks==0?0u:ticks<22?1u:2u));};
            verify();assert(s.update(false,200,11,step));++ticks;verify();assert(s.update(false,200,11,step));verify();
            for(int left=200;left;){auto n=std::min(left,stride);left-=n;ticks+=n;assert(s.update(false,left,11,step));verify();}++scenarios;
        }
    }
    assert(events==7&&scenarios==112);E021ModelEffectPlan p;assert(decodeE021ModelEffect(prg,0x06060274,p));
    auto reject=[&](unsigned a,std::uint8_t value){auto old=mcb.at(a);mcb[a]=value;assert(!preflightE021EffectModel(mcb,cgb.size(),p));mcb[a]=old;};
    reject(4,0xff);reject(0x1588,1);reject(0x3c+4,0xff);reject(0x3c+12,0xff);reject(0x3c+25,0);reject(0x15b4,0xff);reject(0x15b8,0xff);reject(0x15c0+1,0);reject(0x15c0+20,0xff);
    assert(!preflightE021EffectModel(mcb,cgb.size()-1,p));mcb.pop_back();assert(!preflightE021EffectModel(mcb,cgb.size(),p));
    auto rejectDescriptor=[&](unsigned a){auto& b=prg.b.at(a-prg.base);auto old=b;b=0xff;assert(!decodeE021ModelEffect(prg,0x06060274,p));b=old;};
    for(unsigned off:{0u,2u,28u,30u,32u,34u})rejectDescriptor(0x06060274+off);
    E021ModelEffectClock s;assert(s.start(5,1));unsigned steps=0;auto step=[&]{return (steps++)%11;};assert(!s.update(false,7,11,step)&&steps==0);for(unsigned i=0;i<23;++i)assert(s.update(true,0,11,step));assert(s.finished&&steps==22);
}
