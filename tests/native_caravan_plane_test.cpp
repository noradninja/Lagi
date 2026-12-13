#include <cassert>
#include <cstdio>
#include <cstdint>
using s32 = std::int32_t;
struct s_task {bool finished=false; bool isFinished()const{return finished;}};
struct Regs {unsigned m20_BGON=0;};
Regs regs;
struct {Regs* m4_pendingVdp2Regs=&regs; int m_isDirty=0;} vdp2Controls;
int halfPosition=100, cutsceneDone=0;
s32 townGetCutsceneHalfPosition(){return halfPosition;}
s32 townIsCutsceneDone(){return cutsceneDone;}
struct sCaraVdp2Plane;
static sCaraVdp2Plane* gCaraVdp2PlaneTask=nullptr;
struct sCaraVdp2Plane {
    s_task task;
    s32 m40_timer=0,m44=0,m38=0;
#include "generated_caravan_plane_delete.inc"
#include "generated_caravan_plane_update.inc"
};
namespace lagi::tasks {
static bool linked=true;
s_task* find_linked_work_area_task(const void* area){
    return linked ? &static_cast<sCaraVdp2Plane*>(const_cast<void*>(area))->task : nullptr;
}
}
#include "generated_caravan_timer.inc"
int main(){
    regs.m20_BGON=0x10;
    assert(enableBackgroundWithTimer(50)==0 && regs.m20_BGON==0x10);
    sCaraVdp2Plane a,b;
    gCaraVdp2PlaneTask=&a;
    assert(enableBackgroundWithTimer(50)==0);
    assert(a.m40_timer==50 && a.m44==101 && regs.m20_BGON==0x11 && vdp2Controls.m_isDirty);
    sCaraVdp2Plane::Update(&a);assert(a.m40_timer==49 && a.m44==100);
    sCaraVdp2Plane::Update(&a);assert(a.m40_timer==49); // held cutscene frame
    halfPosition=93;sCaraVdp2Plane::Update(&a);assert(a.m40_timer==42 && a.m44==93);
    cutsceneDone=1;
    for(int i=0;i<41;++i)sCaraVdp2Plane::Update(&a);
    assert(a.m40_timer==1 && regs.m20_BGON==0x11);
    sCaraVdp2Plane::Update(&a);assert(a.m40_timer==0 && regs.m20_BGON==0x10);
    a.task.finished=true;enableBackgroundWithTimer(100);assert(a.m40_timer==0 && regs.m20_BGON==0x10);
    a.task.finished=false;lagi::tasks::linked=false;enableBackgroundWithTimer(100);assert(a.m40_timer==0);
    lagi::tasks::linked=true;
    gCaraVdp2PlaneTask=&b;sCaraVdp2Plane::Delete(&a);assert(gCaraVdp2PlaneTask==&b);
    halfPosition=25;enableBackgroundWithTimer(50);assert(b.m44==26 && b.m40_timer==50);
    sCaraVdp2Plane::Delete(&b);assert(!gCaraVdp2PlaneTask);
    puts("PASS Caravan typed timer, hold/advance, expiry, stale owner and deletion");
}
