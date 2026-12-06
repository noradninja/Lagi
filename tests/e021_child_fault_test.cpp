#include "lagi/e021_child_fault.h"
#include <cassert>
using namespace lagi;
using P=E021ScenePhase;
static unsigned calls{};
static int action(int value){++calls;return value;}
static int action2(int a,int b){++calls;return a+b;}
int main(){
    int owner,stream,other;
    auto call=&guardE021Script<&action,int>;
    auto call2=&guardE021Script<&action2,int,int>;
    assert(call(0)==-1&&!calls);
    E021SceneToken old{};
    for(int i=0;i<100;++i){
        auto t=e021NativePlayback.begin(&owner);assert(t.owner);
        const auto child=e021NativePlayback.captureForChild();assert(child.owner==&owner&&child.generation==t.generation);
        assert(!e021NativePlayback.reportChildFault(old)&&!e021NativePlayback.reportChildFault({&other,t.generation}));
        assert(call(0)==0&&call2(2,3)==5&&!e021NativePlayback.hasChildFault(t));
        assert(e021NativePlayback.attach(&owner,&stream,2));
        if(i%3==0){
            assert(call(-1)==-1&&e021NativePlayback.phase()==P::failed&&e021NativePlayback.hasChildFault(t));
            const auto n=calls;assert(call(0)==-1&&calls==n);
            e021NativePlayback.beforeStop(&stream);
        }else if(i%3==1){
            assert(e021NativePlayback.reportUnexpectedChildLoss(child)&&e021NativePlayback.phase()==P::failed);
            e021NativePlayback.beforeStop(&stream);
        }else{
            e021NativePlayback.naturalEnd(&stream,4,5850808,6900,5850808,6898,6900);e021NativePlayback.beforeStop(&stream);
            assert(!e021NativePlayback.reportUnexpectedChildLoss(child)&&!e021NativePlayback.hasChildFault(t));
            assert(e021NativePlayback.acceptScript(&owner)&&e021NativePlayback.phase()==P::accepted);
            assert(e021NativePlayback.reportChildFault(child)&&e021NativePlayback.phase()==P::accepted&&e021NativePlayback.hasChildFault(t));
        }
        assert(e021NativePlayback.retire(t)&&!e021NativePlayback.hasChildFault(t));old=t;
    }
}
