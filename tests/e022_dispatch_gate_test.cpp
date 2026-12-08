#include "lagi/e021_dispatch_gate.h"
#include <cassert>
using lagi::E021DispatchGate;
using P=lagi::E021DispatchPhase;
int main(){
    int manager{}, foreign{}, owner{}, other{};
    auto queued=[&]{
        E021DispatchGate g;
        assert(g.queue(&manager));
        assert(!g.release(&manager,true,false,true,true));
        assert(g.release(&manager,true,true,true,true));
        assert(g.enter(&manager,9,0,"TWN_E021.PRG"));
        assert(!g.following(&manager));
        assert(g.retire(&manager));
        assert(g.following(&manager));
        return g;
    };
    E021DispatchGate direct;
    assert(!direct.releaseE022(&manager,0x0c,0x0d,true,true));
    assert(!direct.enterE022(&manager,0x0d,10,0,"TWN_E022.PRG"));
    auto g=queued();
    assert(!g.releaseE022(&foreign,0x0c,0x0d,true,true));
    assert(!g.releaseE022(&manager,0x0b,0x0d,true,true));
    assert(!g.releaseE022(&manager,0x0c,0x58,true,true));
    assert(!g.releaseE022(&manager,0x0c,0x0d,false,true));
    assert(!g.releaseE022(&manager,0x0c,0x0d,true,false));
    assert(g.phase()==P::Following);
    assert(g.releaseE022(&manager,0x0c,0x0d,true,true));
    assert(!g.releaseE022(&manager,0x0c,0x0d,true,true));
    assert(!g.fail(&manager));
    assert(!g.enterE022(&foreign,0x0d,10,0,"TWN_E022.PRG"));
    assert(g.enterE022(&manager,0x0d,10,0,"TWN_E022.PRG"));
    assert(!g.enterE022(&manager,0x0d,10,0,"TWN_E022.PRG"));
    assert(!g.bindE022Owner(&foreign,&owner,true,true));
    assert(!g.ownsE022(&manager,&owner));
    assert(g.bindE022Owner(&manager,&owner,true,true));
    assert(g.ownsE022(&manager,&owner));
    assert(!g.ownsE022(&foreign,&owner));
    assert(!g.ownsE022(&manager,&other));
    assert(!g.bindE022Owner(&manager,&other,true,true));
    assert(!g.failE022(&foreign));
    assert(g.failE022(&manager));
    assert(!g.ownsE022(&manager,&owner));
    assert(!g.releaseE022(&manager,0x0c,0x0d,true,true));
    assert(g.phase()==P::E022Failed);
    for(int i=0;i<4;++i){
        auto bad=queued();
        assert(bad.releaseE022(&manager,0x0c,0x0d,true,true));
        assert(!bad.enterE022(&manager,i==0?0x0c:0x0d,i==1?9:10,i==2?1:0,
                              i==3?"TWN_E021.PRG":"TWN_E022.PRG"));
        assert(bad.phase()==P::E022Failed);
        assert(!bad.enterE022(&manager,0x0d,10,0,"TWN_E022.PRG"));
    }
    for(int i=0;i<4;++i){
        auto bad=queued();
        assert(bad.releaseE022(&manager,0x0c,0x0d,true,true));
        assert(bad.enterE022(&manager,0x0d,10,0,"TWN_E022.PRG"));
        assert(!bad.bindE022Owner(&manager,i==0?nullptr:i==1?&manager:&owner,i!=2,i!=3));
        assert(bad.phase()==P::E022Failed);
        assert(!bad.bindE022Owner(&manager,&owner,true,true));
    }
}
