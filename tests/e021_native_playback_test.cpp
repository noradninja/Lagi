#include "lagi/e021_native_playback.h"
#include <cassert>
using namespace lagi;
int main(){
    int owner=0,stream=0,other=0;
    E021NativePlayback p;
    assert(!p.canAttach(&owner)&&!p.acceptScript(&owner));
    E021SceneToken old{};
    for(int i=0;i<100;++i){
        auto token=p.begin(&owner);
        assert(token.owner==&owner&&!p.canAttach(&other)&&!p.attach(&other,&stream,2));
        assert(p.attach(&owner,&stream,2)&&!p.canAttach(&owner));
        assert(!p.fail(old)&&!p.cancel(old));
        p.error(&other);p.skip(&other);p.beforeStop(&other);
        p.naturalEnd(&other,4,5850808,6900,5850808,6898,6900);
        assert(p.phase()==E021ScenePhase::playing&&!p.acceptScript(&owner));
        p.naturalEnd(&stream,4,5850808,6900,5850808,6898,6900);
        assert(p.phase()==E021ScenePhase::complete&&!p.acceptScript(&owner));
        p.beforeStop(&stream);p.beforeStop(&stream);
        assert(!p.acceptScript(&other)&&p.acceptScript(&owner)&&!p.acceptScript(&owner));
        assert(p.retire(token));old=token;
    }
    for(int i=0;i<6;++i){
        auto t=p.begin(&owner);assert(p.attach(&owner,&stream,2));
        p.naturalEnd(&stream,4-(i==0),5850808-(i==1),6900-(i==2),5850808-(i==3),6898-(i==4),6900-(i==5));
        assert(p.phase()==E021ScenePhase::failed);p.beforeStop(&stream);
        assert(!p.acceptScript(&owner)&&p.retire(t));
    }
    auto t=p.begin(&owner);assert(p.requestAttach(&owner)&&p.attach(&owner,&stream,2));
    assert(!p.requestAttach(&owner)&&p.phase()==E021ScenePhase::failed);p.beforeStop(&stream);
    assert(!p.acceptScript(&owner)&&p.retire(t));
    t=p.begin(&owner);assert(!p.attach(&owner,nullptr,-1)&&!p.acceptScript(&owner)&&p.retire(t));
    for(int i=0;i<3;++i){
        t=p.begin(&owner);assert(p.attach(&owner,&stream,2));
        if(i==0)p.error(&stream);
        if(i==1)p.skip(&stream);
        p.beforeStop(&stream);
        p.naturalEnd(&stream,4,5850808,6900,5850808,6898,6900);
        assert(!p.acceptScript(&owner)&&p.retire(t));
    }
    t=p.begin(&owner);assert(p.attach(&owner,&stream,2));
    p.naturalEnd(&stream,4,5850808,6900,5850808,6898,6900);p.beforeStop(&stream);
    assert(p.fail(t)&&!p.acceptScript(&owner)&&p.retire(t));
}
