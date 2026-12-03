#include <array>
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
#include "lagi/native_boss_growth_parent.h"
using Vec=std::array<int,3>;
struct Vector:Vec {void zeroize(){fill(0);}};
struct s_task {bool finished{},deleting{};bool isFinished()const{return finished;}bool isDeleting()const{return deleting;}void markFinished(){finished=true;}};
struct s_workArea {s_task task;bool linked=true,deleteCleared{};void clearDeleteMethod(){deleteCleared=true;}};
using s8=signed char;template<class T>struct s_workAreaTemplate:s_workArea{};using p_workArea=s_workArea*;
struct s_battleDebug;
struct s_battleEngine:s_workArea {s_workArea* m3D0{};int m440_battleDirectionAngle=123;};
struct s_battleGrid:s_workArea {Vector m1BC_cameraRotationStep{},mE4_currentCameraReferenceCenter{},mF0_currentCameraReferenceForward{},m108_deltaCameraPosition{},m114_deltaCameraTarget{},m134_desiredCameraPosition{},m140_desiredCameraTarget{};};
struct sBattleOverlayTask:s_workArea {s_battleEngine* m4_battleEngine{};s_battleGrid* m8_gridTask{};s_battleDebug* m10_inBattleDebug{};};
namespace lagi::tasks {s_task* find_linked_work_area_task(const void* p){auto* a=static_cast<const s_workArea*>(p);return a&&a->linked?&const_cast<s_workArea*>(a)->task:nullptr;}}
static sBattleOverlayTask* active{};static sBattleOverlayTask* liveGrowthCameraOverlay(){return active;}
static std::vector<int> calls;
void battleEngine_InitSub2(s_battleEngine* e){assert(e==active->m4_battleEngine&&e->m440_battleDirectionAngle==0);calls.push_back(1);}
void battleEngine_resetBattleCameraPreset(){calls.push_back(2);auto& g=*active->m8_gridTask;g.m134_desiredCameraPosition.fill(12);g.m140_desiredCameraTarget.fill(34);}
void battleEngine_restoreCameraDefault(){calls.push_back(3);auto& g=*active->m8_gridTask;assert(g.mE4_currentCameraReferenceCenter==g.m134_desiredCameraPosition&&g.mF0_currentCameraReferenceForward==g.m140_desiredCameraTarget);assert(g.m108_deltaCameraPosition==Vec{}&&g.m114_deltaCameraTarget==Vec{});}
void battleGrid_setCameraFov(int f){assert(f==0x238e38e);calls.push_back(4);}
#include "../src/integration/lagi_boss_growth_engine.inc"
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<unsigned char> b((std::istreambuf_iterator<char>(f)),{});
    auto w=[&](unsigned a){auto i=a-0x06054000;return unsigned(b.at(i))*256+b.at(i+1);};auto l=[&](unsigned a){return w(a)*65536u+w(a+2);};
    assert(w(0x06060eee)==0x440&&w(0x06060ef0)==0x1c0&&l(0x06060efc)==0x0606ba44);
    assert(l(0x060612f0)==0x0607a962&&l(0x060612f4)==0x0607aae0&&l(0x060612f8)==0x0238e38e&&l(0x060612fc)==0x0607b5cc);
    assert(w(0x0607b5de)==0x4321&&w(0x0607b6e0)==0x218&&w(0x0607b5e6)==0xe320);
    sBattleOverlayTask o;s_battleEngine e;s_battleGrid g;s_battleDebug d;s_workArea old,newCamera;
    o.m4_battleEngine=&e;o.m8_gridTask=&g;o.m10_inBattleDebug=&d;active=&o;
    LagiBossGrowthServices s;lagiBindBossGrowthEngineServices(s);assert(!s.complete());
    assert(s.prepareCamera(o));e.m3D0=&old;old.linked=false;assert(!s.prepareCamera(o)&&e.m3D0==&old&&!old.deleteCleared);old.linked=true;
    old.task.deleting=true;assert(!s.prepareCamera(o));old.task.deleting=false;
    assert(s.prepareCamera(o)&&!e.m3D0&&old.task.finished&&old.deleteCleared);
    assert(!s.beginEngineGrowth(o));e.m3D0=&newCamera;g.m1BC_cameraRotationStep[1]=99;
    assert(s.beginEngineGrowth(o)&&g.m1BC_cameraRotationStep[1]==0&&e.m440_battleDirectionAngle==0&&(calls==std::vector<int>{1}));
    assert(!s.restoreCamera(o));s.containFault(o,true);assert(calls.size()==1);e.m3D0=nullptr;
    g.m108_deltaCameraPosition.fill(100);g.m114_deltaCameraTarget.fill(200);assert(s.restoreCamera(o)&&(calls==std::vector<int>{1,2,3,4}));
    s.containFault(o,false);assert(calls.size()==4);s.containFault(o,true);assert((calls==std::vector<int>{1,2,3,4,2,3}));
    d.linked=false;assert(!s.restoreCamera(o)&&!s.beginEngineGrowth(o)&&!s.prepareCamera(o));s.containFault(o,true);assert(calls.size()==6);
}
