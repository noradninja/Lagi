// Compile with -Iinclude -Iextern/Azel/AzelLib; the native task source
// below is exercised with controlled scheduler and native-service doubles.
#include <cassert>
#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <unordered_map>
#include <vector>
using s32=std::int32_t;
struct s_task;
struct s_workArea {s_task* task{};s_task* getTask(){return task;}virtual ~s_workArea()=default;};
using p_workArea=s_workArea*;
struct s_task {s_task* m0_pNextTask{},*m4_pSubTask{};s_workArea* area{};bool finished{};bool isFinished()const{return finished;}void markFinished(){finished=true;}};
static std::unordered_map<const void*,s_task*> linked;
static std::unordered_map<void*,void(*)(void*)> disposers;
namespace lagi::tasks {
s_task* find_linked_work_area_task(const void* p){auto i=linked.find(p);return i==linked.end()?nullptr:i->second;}
void register_work_area_disposer(void* p,void(*f)(void*)){assert(disposers.emplace(p,f).second);}
}
template<class T>struct s_workAreaTemplate:s_workArea {struct TypedTaskDefinition {void(*init)(T*);void(*update)(T*);void(*draw)(T*);void(*del)(T*);};};
static s_task* attach(s_workArea* area,s_task** slot){while(*slot)slot=&(*slot)->m0_pNextTask;auto* t=new s_task;t->area=area;area->task=t;*slot=t;assert(linked.emplace(area,t).second);return t;}
template<class T>T* createSiblingTask(s_workArea* owner){auto* p=new T;attach(p,&owner->task->m0_pNextTask);return p;}
static void retire(s_task*& slot){auto* t=slot;assert(t&&!t->m4_pSubTask);slot=t->m0_pNextTask;linked.erase(t->area);auto i=disposers.find(t->area);if(i!=disposers.end()){auto f=i->second;disposers.erase(i);f(t->area);}else delete t->area;delete t;}
static void drain(s_task*& head){for(auto** p=&head;*p;){auto* t=*p;if(t->finished){for(auto* c=t->m4_pSubTask;c;c=c->m0_pNextTask)c->markFinished();drain(t->m4_pSubTask);retire(*p);}else{drain(t->m4_pSubTask);p=&t->m0_pNextTask;}}}
struct FP {s32 v{};s32 asS32()const{return v;}FP& operator=(s32 n){v=n;return *this;}};
using Vec=std::array<FP,3>;
struct s_battleEngine:s_workArea {s_workArea* m3D0{};Vec m3E8{},m3F4_cameraPositionWhileShooting{},*m3D4_pCurrentCameraPosition{},*m3D8_pDesiredCameraPosition{};};
struct s_battleGrid:s_workArea {Vec m1BC_cameraRotationStep{};};
struct sBattleOverlayTask:s_workArea {s_battleEngine* m4_battleEngine{};s_battleGrid* m8_gridTask{};};
struct s_dragonState:s_workArea {s32 mC_dragonType=1;};
struct Manager {int m2_currentBattleOverlayId=0x11,m6_subBattleId{};} manager;
static Manager* gBattleManager=&manager;
static sBattleOverlayTask* activeOverlay{};
static s_dragonState* gDragonState{};
static bool canonicalOwned=true,menuBorrowed=false;
bool lagiCanonicalDragonOwns(const s_dragonState* s){return canonicalOwned&&linked.count(s)&&!linked.at(s)->isFinished();}
bool lagiCanonicalDragonHasBorrower(const s_dragonState*){return menuBorrowed;}
static sBattleOverlayTask* liveGrowthCameraOverlay(){return activeOverlay;}
static void PDS_Log(const char*,...){}
namespace lagi {s32 formationAdd(s32 a,s32 b){return static_cast<s32>(std::uint32_t(a)+std::uint32_t(b));}}
#include "lagi/native_boss_growth_parent.h"
static std::vector<std::uint8_t> cameraData;
namespace lagi::disc {
bool file_size(const char* n,std::uint32_t& size){assert(std::strcmp(n,"MDLCHG.MCB")==0);size=static_cast<std::uint32_t>(cameraData.size());return true;}
bool read_file(const char*,std::vector<std::uint8_t>& b){b=cameraData;return true;}
}
namespace lagi {bool prepareNativeBossGrowthResources(BossGrowthResources& r,unsigned level){BossGrowthFilePlan p{level,level+1,{"base","tex"},{"change","ctex"},{"new","ntex"}};return r.prepare(p,[](const char*,auto& b){b.resize(12,1);return true;});}}
static unsigned starts{},steps{},releases{},palette{},pulses{},flashes{},commits{},followups{},restores{},faults{},ends{};
static bool failMorph{},ownedFault{},failReceipt{},returnForeignEffect{},failFollowup{};
static std::uint64_t pendingRetention{},retentionSequence{};
static std::vector<int> sounds;
struct LagiBossGrowthModelContext{};
LagiBossGrowthModelContext* lagiBeginBossGrowthModel(s_dragonState* d,const lagi::BossGrowthResources& r){assert(d==gDragonState&&r.stage()==lagi::BossGrowthResources::Stage::SourceReady);++starts;return new LagiBossGrowthModelContext;}
bool lagiStepBossGrowthModel(LagiBossGrowthModelContext* m,s32 w){assert(m&&w>=0&&w<=0x10000);++steps;return !failMorph;}
void lagiEndBossGrowthModel(LagiBossGrowthModelContext*& m){if(m){++releases;delete m;m=nullptr;}}
s_workArea* lagiStartBossGrowthCamera(s_workArea* parent,const std::vector<std::uint8_t>& bytes){assert(bytes==cameraData);auto* c=new s_workArea;attach(c,&parent->task->m4_pSubTask);auto* e=activeOverlay->m4_battleEngine;e->m3D0=c;e->m3D4_pCurrentCameraPosition=&e->m3E8;e->m3D8_pDesiredCameraPosition=&e->m3F4_cameraPositionWhileShooting;return c;}
bool lagiStopBossGrowthCamera(s_workArea*& c){assert(c&&activeOverlay->m4_battleEngine->m3D0==c);c->task->markFinished();activeOverlay->m4_battleEngine->m3D0=nullptr;c=nullptr;return true;}
s32 playSystemSoundEffect(s32 n){sounds.push_back(n);return 0;}
void createBattleEndTask(s_workArea* owner,int arg){assert(arg==0);++ends;createSiblingTask<s_workArea>(owner);}
#include "../src/integration/lagi_boss_growth_parent.inc"
static s_dragonState* destination{};
static LagiBossGrowthServices makeServices(){
    LagiBossGrowthServices s;
    s.prepareCamera=[](sBattleOverlayTask& o){return !o.m4_battleEngine->m3D0;};
    s.beginEngineGrowth=[](sBattleOverlayTask& o){return o.m4_battleEngine->m3D0!=nullptr;};
    s.requestFrameRetention=[](s_dragonState&){assert(!pendingRetention);++palette;return pendingRetention=++retentionSequence;};
    s.takeFrameRetention=[](std::uint64_t serial){assert(serial==pendingRetention);pendingRetention=0;return !failReceipt;};
    s.cancelFrameRetention=[](std::uint64_t serial){if(serial==pendingRetention)pendingRetention=0;};
    s.triggerDragonEffect=[](sBattleOverlayTask&){++pulses;return true;};
    s.beginGrowthEffect=[](s_workArea* owner)->s_workArea* {
        if(returnForeignEffect)return destination;
        ++flashes;
        auto* effect=new s_workArea;
        attach(effect,&owner->task->m4_pSubTask);
        return effect;
    };
    s.clearDragonChangeFlag=[](sBattleOverlayTask&){return true;};
    s.commitDragon=[](sBattleOverlayTask&,unsigned level,const lagi::BossGrowthResources& r,LagiBossGrowthModelContext*& m){assert(r.stage()==lagi::BossGrowthResources::Stage::ReplacementReady&&level==2);lagiEndBossGrowthModel(m);destination->mC_dragonType=level;gDragonState=destination;++commits;return true;};
    s.specialResultFollowup=[](s_workArea* owner,sBattleOverlayTask&){
        auto* parent=static_cast<LagiBossGrowthParent*>(owner);
        assert(parent->timeline.phase==3&&parent->timeline.subphase==10&&parent->timeline.frame==340);
        assert(parent->liveReplacement()&&!parent->timeline.followupDone);
        ++followups;return !failFollowup;
    };
    s.restoreCamera=[](sBattleOverlayTask& o){
        auto* parent=static_cast<LagiBossGrowthParent*>(activeBossGrowthParent);
        assert(!o.m4_battleEngine->m3D0&&parent->timeline.phase==3&&parent->timeline.frame==346&&parent->timeline.followupDone);
        ++restores;return true;
    };
    s.containFault=[](sBattleOverlayTask&,bool owned){++faults;ownedFault=owned;};return s;
}
static void scenario(bool fail,bool rejectReceipt=false,bool foreignEffect=false,bool stalledEffect=false,bool cancelledEffect=false,bool unlinkedEffect=false,unsigned lostReplacement=0,bool rejectFollowup=false,bool loseDuringExit=false){
    s_task* root=nullptr;auto* result=new s_workArea;attach(result,&root);
    activeOverlay=new sBattleOverlayTask;attach(activeOverlay,&root);
    activeOverlay->m4_battleEngine=new s_battleEngine;attach(activeOverlay->m4_battleEngine,&root);
    activeOverlay->m8_gridTask=new s_battleGrid;attach(activeOverlay->m8_gridTask,&root);
    gDragonState=new s_dragonState;attach(gDragonState,&root);destination=new s_dragonState;attach(destination,&root);
    auto services=makeServices();auto partial=services;partial.commitDragon=nullptr;
    assert(!lagiCreateBossGrowthParent(result,partial));
    manager.m2_currentBattleOverlayId=0x12;assert(!lagiCreateBossGrowthParent(result,services));manager.m2_currentBattleOverlayId=0x11;
    canonicalOwned=false;assert(!lagiCreateBossGrowthParent(result,services));canonicalOwned=true;
    menuBorrowed=true;assert(!lagiCreateBossGrowthParent(result,services));menuBorrowed=false;
    auto* task=static_cast<LagiBossGrowthParent*>(lagiCreateBossGrowthParent(result,services));assert(task&&result->task->m4_pSubTask==nullptr);
    assert(!lagiCreateBossGrowthParent(result,services)); // result input and timeout on same tick
    result->task->markFinished();drain(root);assert(linked.count(task));
    auto tick=[&]{LagiBossGrowthParent::Update(task);};
    auto oldStarts=starts,oldSteps=steps,oldReleases=releases,oldEnds=ends,oldFaults=faults;
    const auto oldCommits=commits,oldFollowups=followups,oldRestores=restores,oldFlashes=flashes,oldPulses=pulses,oldPalette=palette;
    for(unsigned i=0;i<4;++i){tick();}assert(task->timeline.phase==3&&task->timeline.frame==0&&!task->model&&task->camera);
    tick();tick();assert(!task->model&&task->timeline.frame==2);
    failMorph=fail;tick();assert(starts==oldStarts+1&&steps==oldSteps+1);
    if(rejectReceipt){
        assert(task->retentionSerial&&pendingRetention==task->retentionSerial);
        failReceipt=true;tick();failReceipt=false;
        assert(task->timeline.frame==3&&steps==oldSteps+1&&!pendingRetention&&!task->retentionSerial);
    }
    if(foreignEffect){
        returnForeignEffect=true;
        while(!task->timeline.fault && task->timeline.frame<180)tick();
        returnForeignEffect=false;
        assert(task->timeline.fault&&task->timeline.frame==180);
        assert(!destination->task->isFinished());
        assert(!pendingRetention&&!task->retentionSerial);
    }
    if(stalledEffect){
        auto oldCommits=commits;
        while(!task->timeline.fault && task->timeline.frame<340)tick();
        assert(task->timeline.fault&&task->timeline.frame==339&&commits==oldCommits);
        assert(task->task->m4_pSubTask->m0_pNextTask->isFinished());
    }
    if(cancelledEffect || unlinkedEffect){
        const auto oldCommits=commits;
        while(!task->timeline.fault && task->timeline.frame<190)tick();
        auto* effect=task->task->m4_pSubTask->m0_pNextTask;
        assert(effect && !effect->isFinished());
        effect->markFinished();
        if(unlinkedEffect)drain(task->task->m4_pSubTask);
        tick();
        assert(task->timeline.fault && task->timeline.frame==190 && commits==oldCommits);
    }
    if(fail||rejectReceipt||foreignEffect||stalledEffect||cancelledEffect||unlinkedEffect){
        assert(task->timeline.fault&&faults==oldFaults+1&&ownedFault&&ends==oldEnds);
        assert(releases==oldReleases&&task->model); // child deletion not yet drained
        drain(task->task->m4_pSubTask);tick();assert(!task->model&&releases==oldReleases+1);
        tick();assert(faults==oldFaults+1&&ends==oldEnds&&!task->task->finished);
    }else{
        while(task->timeline.subphase<8){
            tick();
            assert(!task->timeline.fault);
        }
        auto* effect=task->task->m4_pSubTask->m0_pNextTask;
        assert(effect&&!effect->isFinished());
        for(unsigned i=0;i<3;++i)tick();
        assert(task->timeline.subphase==8&&task->model&&commits==oldCommits);
        assert(task->completeGrowthEffect(effect->area));
        assert(!task->completeGrowthEffect(effect->area));
        effect->markFinished();
        tick();
        assert(task->timeline.subphase==8&&task->model&&commits==oldCommits);
        drain(task->task->m4_pSubTask);
        if(lostReplacement){
            while(!task->replacementCommitted){tick();assert(!task->timeline.fault);}
            if(lostReplacement==1)destination->getTask()->markFinished();
            else if(lostReplacement==2)gDragonState=nullptr;
            else if(lostReplacement==3)destination->mC_dragonType=3;
            else canonicalOwned=false;
            tick();assert(task->timeline.fault&&faults==oldFaults+1&&followups==oldFollowups&&ends==oldEnds);
            canonicalOwned=true;
            drain(task->task->m4_pSubTask);
        }else if(rejectFollowup){
            failFollowup=true;
            while(!task->timeline.fault){tick();assert(task->timeline.frame<=340);}
            failFollowup=false;
            assert(task->timeline.frame==340&&task->replacementCommitted&&!task->timeline.followupDone);
            assert(followups==oldFollowups+1&&restores==oldRestores&&ends==oldEnds&&faults==oldFaults+1);
            drain(task->task->m4_pSubTask);tick();assert(followups==oldFollowups+1&&ends==oldEnds);
        }else{
        while(task->timeline.phase==3){
            tick();
            drain(task->task->m4_pSubTask);
            assert(!task->timeline.fault);
        }
        assert(task->timeline.phase==4&&commits==oldCommits+1&&restores==oldRestores+1&&followups==oldFollowups+1&&flashes==oldFlashes+1&&pulses==oldPulses+4&&palette==oldPalette+201);
        assert(!task->model&&!task->camera&&releases==oldReleases+1);
        if(loseDuringExit){
            for(unsigned i=0;i<91;++i){tick();assert(!task->timeline.fault&&ends==oldEnds);}
            destination->getTask()->markFinished();tick();
            assert(task->timeline.fault&&!task->timeline.finished&&ends==oldEnds&&faults==oldFaults+1);
        }else{
            for(unsigned i=0;i<91;++i){tick();assert(!task->timeline.finished&&ends==oldEnds);}
            tick();assert(task->timeline.frame==92&&task->timeline.finished&&task->task->finished&&ends==oldEnds+1);
            assert(task->task->m0_pNextTask);drain(root);assert(!linked.count(task)); // exit sibling survives
        }
        }
    }
    for(auto* p=root;p;p=p->m0_pNextTask){p->markFinished();}drain(root);assert(!root&&linked.empty()&&disposers.empty());
    activeOverlay=nullptr;gDragonState=nullptr;destination=nullptr;
}
int main(int argc,char** argv){assert(argc==2);std::ifstream f(argv[1],std::ios::binary);cameraData.assign(std::istreambuf_iterator<char>(f),{});assert(cameraData.size()==4924);scenario(false);scenario(true);scenario(false,true);scenario(false,false,true);scenario(false,false,false,true);scenario(false,false,false,false,true);scenario(false,false,false,false,false,true);for(unsigned loss=1;loss<=4;++loss)scenario(false,false,false,false,false,false,loss);scenario(false,false,false,false,false,false,0,true);scenario(false,false,false,false,false,false,0,false,true);}
