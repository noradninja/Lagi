#include "lagi/e021_dispatch_gate.h"
#include <cassert>
#include <iostream>
int main(){
    lagi::E021DispatchGate g;int manager{},foreign{},owner{};
    assert(!g.queueE022Camp(&manager,0xd,0,true));
    assert(g.queue(&manager)&&g.release(&manager,true,true,true,true)&&g.enter(&manager,9,0,"TWN_E021.PRG")&&g.retire(&manager)&&g.following(&manager));
    assert(!g.releaseE022(&manager,0xc,0xd,false,true)&&!g.releaseE022(&foreign,0xc,0xd,true,true));
    assert(g.releaseE022(&manager,0xc,0xd,true,true)&&g.releasedE022(&manager));
    assert(g.enterE022(&manager,0xd,10,0,"TWN_E022.PRG")&&g.bindE022Owner(&manager,&owner,true,true));
    auto bad=g;assert(bad.failE022(&manager)&&!bad.retireE022(&manager,&owner,true,true)&&!bad.queueE022Camp(&manager,0xd,0,true));
    assert(!g.retireE022(&manager,&owner,false,true)&&!g.retireE022(&manager,&owner,true,false)&&!g.retireE022(&manager,&foreign,true,true));
    assert(!g.queueE022Camp(&manager,0xd,0,true));assert(g.retireE022(&manager,&owner,true,true)&&g.retiredE022(&manager));
    assert(!g.queueE022Camp(&foreign,0xd,0,true)&&!g.queueE022Camp(&manager,0xc,0,true)&&!g.queueE022Camp(&manager,0xd,0xe,true)&&!g.queueE022Camp(&manager,0xd,0,false));
    assert(g.queueE022Camp(&manager,0xd,0,true)&&g.e022CampQueued(&manager)&&!g.queueE022Camp(&manager,0xd,0,true));
    assert(!g.fail(&manager)&&!g.failE022(&manager));std::cout<<"E022 one-shot authenticated Camp successor: PASS\n";
}
