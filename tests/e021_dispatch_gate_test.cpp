#include "lagi/e021_dispatch_gate.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
#include <string>
using namespace lagi;
using P=E021DispatchPhase;
static std::vector<unsigned char> read(const char* path){std::ifstream f(path,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char** argv){
    assert(argc==3);const auto main=read(argv[1]),common=read(argv[2]);
    auto w=[](const auto& b,unsigned base,unsigned a){return unsigned(b.at(a-base))*256+b.at(a-base+1);};
    auto l=[&](const auto& b,unsigned base,unsigned a){return (w(b,base,a)<<16)|w(b,base,a+2);};
    assert(0x06027aa8+w(main,0x06006000,0x06027ac0)==0x06027caa);
    assert(0x06027aa8+w(main,0x06006000,0x06027ac2)==0x06027cba);
    assert(w(main,0x06006000,0x06027cba)==0xa2f2&&w(main,0x06006000,0x06027cbc)==0xe40d);
    assert(w(common,0x200000,0x212eac+12*2)==0x0116&&w(common,0x200000,0x212eac+13*2)==0x0117);
    assert(w(common,0x200000,0x2166e4+0x16*2)==0x0900&&w(common,0x200000,0x2166e4+0x17*2)==0x0a00);
    auto name=l(common,0x200000,0x2165d8+9*16);assert(name>=0x200000&&name-0x200000+13<=common.size());
    assert(std::string(reinterpret_cast<const char*>(common.data()+name-0x200000),12)=="TWN_E021.PRG");
    int manager,foreign;
    for(unsigned i=0;i<100;++i){
        E021DispatchGate g;
        assert(!g.enter(&manager,9,0,"TWN_E021.PRG")&&!g.retire(&manager)&&!g.following(&manager));
        assert(!g.queue(nullptr)&&g.queue(&manager)&&!g.queue(&manager)&&!g.queue(&foreign));
        for(unsigned mask=0;mask<15;++mask)assert(!g.release(&manager,mask&1,mask&2,mask&4,mask&8));
        assert(!g.release(&foreign,true,true,true,true)&&g.release(&manager,true,true,true,true));
        assert(!g.release(&manager,true,true,true,true)&&!g.enter(&foreign,9,0,"TWN_E021.PRG"));
        assert(g.enter(&manager,9,0,"TWN_E021.PRG")&&g.phase()==P::Entered&&!g.enter(&manager,9,0,"TWN_E021.PRG"));
        assert(!g.following(&manager)&&!g.retire(&foreign)&&g.retire(&manager)&&!g.retire(&manager));
        assert(g.following(&manager)&&!g.following(&manager)&&g.phase()==P::Following&&!g.queue(&manager));
    }
    for(unsigned i=0;i<4;++i){E021DispatchGate g;assert(g.queue(&manager)&&g.release(&manager,true,true,true,true));
        if(i==3){assert(g.enter(&manager,9,0,"TWN_E021.PRG")&&g.fail(&manager));}
        else assert(!g.enter(&manager,i==0?8:9,i==1?1:0,i==2?"TWN_E022.PRG":"TWN_E021.PRG"));
        assert(g.phase()==P::Failed&&!g.retire(&manager)&&!g.following(&manager));}
}
