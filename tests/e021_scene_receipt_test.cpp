#include "lagi/e021_scene_receipt.h"
#include <cassert>
using namespace lagi;
int main(){
    int owner=0,stream=0,other=0;
    E021SceneReceipt r;
    assert(!r.begin(nullptr).owner);
    E021SceneToken previous{};
    for(unsigned i=0;i<100;++i){
        auto t=r.begin(&owner);
        assert(t.owner==&owner&&t.generation==i+1);
        assert(!r.begin(&other).owner&&!r.attach(previous,&stream));
        assert(!r.accept(t)&&!r.attach(t,nullptr)&&r.attach(t,&stream));
        assert(!r.attach(t,&other)&&!r.naturalEnd(t,&other,5850808,6898,6900));
        assert(!r.fail(previous)&&!r.close(previous,&stream)&&!r.cancel(previous));
        assert(!r.accept(t)&&!r.retire(t));
        assert(r.naturalEnd(t,&stream,5850808,6898,6900));
        assert(!r.naturalEnd(t,&stream,5850808,6898,6900)&&!r.accept(t));
        assert(r.close(t,&stream)&&!r.close(t,&stream));
        assert(r.accept(t)&&!r.accept(t)&&!r.fail(t));
        assert(r.retire(t)&&!r.retire(t));previous=t;
    }
    for(unsigned i=0;i<3;++i){
        auto t=r.begin(&owner);assert(r.attach(t,&stream));
        assert(!r.naturalEnd(t,&stream,5850808-(i==0),6898-(i==1)*2,6900-(i==2)*2));
        assert(r.phase()==E021ScenePhase::failed&&!r.accept(t)&&!r.retire(t));
        assert(!r.close(t,&stream)&&r.retire(t));
    }
    auto t=r.begin(&owner);assert(r.attach(t,&stream));
    assert(!r.close(t,&stream)); // early stop, even if cleanup fabricates final values
    assert(!r.naturalEnd(t,&stream,5850808,6898,6900)&&!r.accept(t)&&r.retire(t));
    t=r.begin(&owner);assert(!r.accept(t)&&r.fail(t)&&r.retire(t)); // missing stream
    t=r.begin(&owner);assert(r.attach(t,&stream)&&r.cancel(t));
    assert(!r.naturalEnd(t,&stream,5850808,6898,6900)&&!r.close(t,&stream)&&r.retire(t));
    t=r.begin(&owner);assert(r.attach(t,&stream)&&r.naturalEnd(t,&stream,5850808,6898,6900));
    assert(r.close(t,&stream)&&r.fail(t)&&!r.accept(t)&&r.retire(t)); // late scene fault
    t=r.begin(&owner);assert(r.attach(t,&stream)&&r.naturalEnd(t,&stream,5850808,6898,6900));
    assert(r.close(t,&stream)&&r.cancel(t)&&!r.accept(t)&&r.retire(t)); // skipped termination
}
