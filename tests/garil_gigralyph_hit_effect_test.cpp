#include "lagi/garil_gigralyph_hit_effect.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <set>
#include <vector>
struct Hooks {
    unsigned animations{},bursts{},finishes{};
    lagi::GigralyphHitEffectState burst{};
    std::array<std::int32_t,3> velocity{};
    void animate(){++animations;}
    void debris(const lagi::GigralyphHitEffectState& s,const std::array<std::int32_t,3>& v){++bursts;burst=s;velocity=v;}
    void finish(){++finishes;}
};
int main(int argc,char** argv) {
    assert(argc==3);
    auto load=[](const char* path){std::ifstream f(path,std::ios::binary);return std::vector<unsigned char>((std::istreambuf_iterator<char>(f)),{});};
    const auto p=load(argv[1]),m=load(argv[2]);assert(p.size()==419380 && m.size()==347868);
    auto w=[&](unsigned a){const auto i=a-0x06054000;return unsigned(p.at(i))*256+p.at(i+1);};
    auto l=[&](unsigned a){return w(a)*65536u+w(a+2);};
    assert(l(0x060B1A10)==0 && l(0x060B1A14)==0x0606538e && l(0x060B1A18)==0x06065544 && l(0x060B1A1C)==0);
    assert(l(0x060656A8)==0x060310b0 && l(0x06065540)==0x06065dbc);
    assert(w(0x06065400)==0x3017 && w(0x06065402)==0x8b69); // strict scale > limit
    assert(w(0x06065520)==0xf800 && l(0x06065538)==0x1fffff && w(0x0606549e)==0xe2d4);
    assert(l(0x0605C92C)==0x40000 && l(0x0605C924)==0x8000 && w(0x0605C8A2)==0xe123);
    const auto hierarchy=w(0x060AFEA0),pose=w(0x060AFEA2),animation=w(0x060AFEA4);
    assert(hierarchy==0x158 && pose==0x6d8 && animation==0x8a4);
    auto ml=[&](unsigned a){return (unsigned(m.at(a))<<24)|(unsigned(m.at(a+1))<<16)|(unsigned(m.at(a+2))<<8)|m.at(a+3);};
    std::set<unsigned> seen;
    auto count=[&](auto&& self,unsigned a)->unsigned {
        if(!a)return 0;assert(a+12<=m.size() && seen.insert(a).second);
        assert(ml(a)<m.size());return 1+self(self,ml(a+4))+self(self,ml(a+8));
    };
    assert(count(count,ml(hierarchy))==6);
    assert(ml(pose)+6*36<=m.size());
    const auto animationEA=ml(animation);
    auto mw=[&](unsigned a){return unsigned(m.at(a))*256+m.at(a+1);};
    assert(mw(animationEA)==0x10 && mw(animationEA+2)==6 && mw(animationEA+4)==30);
    lagi::GigralyphHitEffectState s;s.position={100,200,300};s.rotation={1,2,3};
    const std::array<std::int32_t,3> scroll{7,-8,9};Hooks hooks;
    for(unsigned i=0;i<6;++i){lagi::stepGigralyphHitEffect(s,scroll,hooks);assert(!hooks.bursts && !hooks.finishes);}
    assert(s.scale==0x40000);
    lagi::stepGigralyphHitEffect(s,scroll,hooks);
    assert(hooks.animations==7 && hooks.bursts==1 && hooks.finishes==1);
    assert(hooks.burst.scale==0x48000 && hooks.burst.debrisLifetime==0x35);
    assert((hooks.burst.position==std::array<std::int32_t,3>{142,152,354}));
    assert((s.position==std::array<std::int32_t,3>{149,144,363}));
    assert(hooks.velocity==scroll && hooks.burst.rotation==s.rotation);
    for(unsigned mode=1;mode<=3;++mode){s.mode=static_cast<std::uint8_t>(mode);lagi::stepGigralyphHitEffect(s,scroll,hooks);}
    assert(hooks.animations==7 && hooks.bursts==1);
    s={};s.limit=0;s.debrisImpulse={0x10000,-0x10000,0x8000};hooks={};
    lagi::stepGigralyphHitEffect(s,scroll,hooks);
    assert((hooks.velocity==std::array<std::int32_t,3>{-0x800+7,0x800-8,-0x400+9}));
    s={};s.scale=0x7fffffff;s.increment=1;hooks={};lagi::stepGigralyphHitEffect(s,{},hooks);
    assert(s.scale==(-2147483647-1) && !hooks.bursts);
}
