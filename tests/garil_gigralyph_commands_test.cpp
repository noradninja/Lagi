#include "lagi/garil_gigralyph_commands.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
int main(int argc,char** argv) {
    assert(argc==2);
    std::ifstream f(argv[1],std::ios::binary);
    std::vector<unsigned char> p((std::istreambuf_iterator<char>(f)),{});
    auto w=[&](unsigned a){auto i=a-0x06054000;return unsigned(p.at(i))*256+p.at(i+1);};
    auto l=[&](unsigned a){return w(a)*65536u+w(a+2);};
    using namespace lagi;
    assert(w(0x06061f0a)==0x0023 && w(0x06061f0e)==0xf1);
    for(unsigned cmd=0;cmd<16;++cmd) {
        const auto target=0x06061f0eu+w(0x06061f10+2*cmd);
        if(cmd==0||cmd==9||cmd==10){assert(!gigralyphCommandEA(cmd,0));continue;}
        if(cmd==7){assert(target==0x06061f58);for(unsigned form=1;form<=3;++form)assert(gigralyphCommandEA(cmd,form)==l(0x06061fc0+4*(form-1)));continue;}
        const auto op=w(target);
        if((op&0xf000)==0xa000) {
            const auto d=int(op&0xfff);assert(gigralyphCommandEA(cmd,0)==target+4+2*(d<2048?d:d-4096));
        } else {
            assert((op&0xf000)==0xd000);assert(gigralyphCommandEA(cmd,0)==l(((target+4)&~3u)+4*(op&255)));
        }
    }
    assert(!gigralyphCommandEA(7,0) && !gigralyphCommandEA(7,4) && !gigralyphCommandEA(16,1));
    assert(w(0x060611d0)==180 && l(0x060611e0)==0x400000 && l(0x060611ec)==0xffe00000 && l(0x060611f0)==0xffff6000);
    assert(w(0x0606134a)==0xaaa && w(0x0606134c)==0x555 && l(0x0606135c)==0xffe80000 && l(0x06061364)==0xfff80000);
    struct Hooks {
        unsigned starts{},updates{},midpoints{},resets{},grounds{};
        std::vector<int> sounds;
        void sound(int s){sounds.push_back(s);}
        void beginCamera(const GigralyphVec& a,const GigralyphVec& b){assert(a[2]==-0x200000 && b[2]==-0xa000);++starts;}
        void updateCamera(const GigralyphVec&,const GigralyphVec&){++updates;}
        void midpoint(){++midpoints;}
        void resetCamera(){++resets;}
        void ground(){++grounds;}
    } hooks;
    GigralyphCommand13 state;std::int32_t displacement=-0x400000;std::uint8_t cmd=13;
    stepGigralyphCommand13(state,displacement,cmd,false,hooks);
    assert(state.phase==0 && state.soundTimer==60 && hooks.sounds==std::vector<int>{0x69});
    stepGigralyphCommand13(state,displacement,cmd,true,hooks);
    assert(state.phase==1 && state.timer==180 && state.delta==23301 && hooks.starts==1);
    for(int i=0;i<89;++i)stepGigralyphCommand13(state,displacement,cmd,true,hooks);
    assert(state.timer==91 && state.camera418[0]==89*0x555 && hooks.midpoints==0);
    stepGigralyphCommand13(state,displacement,cmd,true,hooks);
    assert(state.timer==90 && hooks.midpoints==1 && state.camera418[2]==-0x200000);
    for(int i=0;i<90;++i)stepGigralyphCommand13(state,displacement,cmd,true,hooks);
    assert(state.phase==1 && state.timer==0 && displacement==-124);
    stepGigralyphCommand13(state,displacement,cmd,true,hooks);
    assert(state.phase==2 && state.timer==60 && !displacement && !state.delta);
    for(int i=0;i<60;++i)stepGigralyphCommand13(state,displacement,cmd,true,hooks);
    assert(state.phase==2 && !hooks.resets);
    stepGigralyphCommand13(state,displacement,cmd,true,hooks);
    assert(state.phase==3 && hooks.resets==1 && hooks.grounds==242 && hooks.updates==242);
    stepGigralyphCommand13(state,displacement,cmd,true,hooks);
    assert(!state.phase && !state.timer && !cmd && hooks.midpoints==1);
    // 06061082 CMP/PL: zero after predecrement ALSO reloads the sound.
    assert(w(0x06061082)==0x4315);
    const auto soundsBefore=hooks.sounds.size();state.soundTimer=1;
    stepGigralyphCommand13(state,displacement,cmd,false,hooks);
    assert(state.soundTimer==60 && hooks.sounds.size()==soundsBefore+1);

}
