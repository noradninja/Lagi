// Controlled scheduler/matrix/VDP1 doubles; includes the actual production adapter.
#include <array>
#include <cassert>
#include <cstdint>
#include <vector>
#include <unordered_map>
#include <type_traits>
using s16=std::int16_t;
struct FP{int value{};FP()=default;FP(int v):value(v){}int asS32()const{return value;}};
struct sVec3_FP{std::array<FP,3> v{};sVec3_FP()=default;sVec3_FP(int a,int b,int c):v{a,b,c}{}FP& operator[](unsigned i){return v[i];}const FP& operator[](unsigned i)const{return v[i];}};
struct s_workArea;
struct s_task{
    s_workArea* area{};bool finished{};std::vector<s_task*> children;void(*dispose)(void*){};
    bool isFinished()const{return finished;}void markFinished(){finished=true;}
};
struct s_workArea{ s_task* task{};s_task* getTask(){return task;} };
template<class T>struct s_workAreaTemplate:s_workArea{
    struct TypedTaskDefinition{void(*init)(T*);void(*update)(T*);void(*draw)(T*);void(*del)(T*);};
};
static std::unordered_map<const void*,s_task*> linked;
static unsigned allocations{},failed{},failEvery{};
namespace lagi::tasks{
s_task* find_linked_work_area_task(const void* p){const auto i=linked.find(p);return i==linked.end()?nullptr:i->second;}
void register_work_area_disposer(void* p,void(*dispose)(void*)){assert(linked.count(p));linked.at(p)->dispose=dispose;}
}
template<class T>T* createSubTask(s_workArea* p){
    ++allocations;if(failEvery&&allocations%failEvery==0){++failed;return nullptr;}
    auto* a=new T;auto* t=new s_task;t->area=a;a->task=t;linked[a]=t;p->task->children.push_back(t);return a;
}
static void retire(s_task* t){for(auto* c:t->children)retire(c);linked.erase(t->area);assert(t->dispose);t->dispose(t->area);delete t;}
struct s_battleDragon:s_workArea{std::array<sVec3_FP,6> mFC_hotpoints;};
struct Engine{sVec3_FP m1A0_battleAutoScrollDelta;};
struct Overlay{s_battleDragon* m18_dragon{};};
struct LagiBossGrowthParent:s_workArea{
    struct{bool fault{};}timeline;Overlay* overlay{};Engine* engine{};s_workArea* growthEffect{};void* model{};bool overlayLive{true},sourceLive{true};
    bool effectCompleted{};
    bool completeGrowthEffect(s_workArea* area){if(area!=growthEffect || effectCompleted)return false;effectCompleted=true;return true;}
    bool liveOverlay()const{return overlayLive;}bool liveSource()const{return sourceLive;}
    bool linkedLive(const void* a)const{auto* t=lagi::tasks::find_linked_work_area_task(a);return t&&!t->isFinished();}
};
static s_workArea* activeBossGrowthParent{};
struct LagiBossGrowthServices{s_workArea*(*beginGrowthEffect)(s_workArea*){};};
static unsigned rngCalls{};static unsigned randomValue=25;
unsigned randomNumber(){++rngCalls;return randomValue;}
static unsigned lookAtCalls{},matrixDepth{};static sVec3_FP matrixTranslation;
void computeLookAt(const sVec3_FP&,sVec3_FP& out){++lookAtCalls;out={};}
void pushCurrentMatrix(){assert(!matrixDepth);++matrixDepth;}
void translateCurrentMatrix(const sVec3_FP& p){assert(matrixDepth);matrixTranslation=p;}
void rotateCurrentMatrixYXZ(const sVec3_FP&){assert(matrixDepth);}
void transformAndAddVecByCurrentMatrix(const sVec3_FP* in,sVec3_FP* out){assert(matrixDepth);for(unsigned i=0;i<3;++i)(*out)[i]=(*in)[i].asS32()+matrixTranslation[i].asS32();}
void popMatrix(){assert(matrixDepth==1);--matrixDepth;}
struct Cmd{unsigned m0_CMDCTRL{},m4_CMDPMOD{},m6_CMDCOLR{};s16 mC_CMDXA{},mE_CMDYA{},m10_CMDXB{},m12_CMDYB{};};
struct Packet{unsigned m4_bucketTypes{};Cmd* m6_vdp1EA{};};
static std::vector<Cmd> mainContextVdp1[2]={std::vector<Cmd>(1024),{}};
struct Context{std::vector<Cmd>::iterator m0_currentVdp1WriteEA;unsigned mC{},m1C{};Packet m24_vdp1Packets[1024]{};Packet* m20_pCurrentVdp1Packet{m24_vdp1Packets};};
static struct{struct{FP m10_nearClipDistance{65536},m14_farClipDistance{4*65536},m18_widthScale{176},m1C_heightScale{112};s16 mC{-176},mE{176},mA{-112},m8{112};}m405C;Context m14_vdp1Context[2];}graphicEngineStatus;
static void PDS_Log(const char*,...){}
#include "../src/integration/lagi_boss_growth_effect.inc"
static void resetPackets(){auto& c=graphicEngineStatus.m14_vdp1Context[0];c.mC=c.m1C=0;c.m0_currentVdp1WriteEA=mainContextVdp1[0].begin();c.m20_pCurrentVdp1Packet=c.m24_vdp1Packets;}
int main(){
    LagiBossGrowthParent p; s_task pt;pt.area=&p;p.task=&pt;linked[&p]=&pt;activeBossGrowthParent=&p;p.model=&p;
    s_battleDragon d;s_task dt;dt.area=&d;d.task=&dt;linked[&d]=&dt;
    Overlay ov{&d};Engine engine;p.overlay=&ov;p.engine=&engine;
    for(auto& hp:d.mFC_hotpoints)hp={0,0,2*65536};
    LagiBossGrowthServices s;lagiBindBossGrowthEffectServices(s);assert(s.beginGrowthEffect);
    assert(!s.beginGrowthEffect(&d));
    for(unsigned scenario=0;scenario<3;++scenario){
        p.effectCompleted=false;failEvery=0;allocations=failed=rngCalls=lookAtCalls=0;randomValue=scenario==2?0:25;
        auto* e=static_cast<LagiBossGrowthEffectTask*>(s.beginGrowthEffect(&p));assert(e);p.growthEffect=e;
        assert(!s.beginGrowthEffect(&p));assert(pt.children.size()==1);
        if(scenario==1)failEvery=7;
        unsigned peak=0,draws=0;
        for(unsigned tick=0;tick<63;++tick){
            resetPackets();LagiBossGrowthEffectTask::Update(e);
            auto& children=e->task->children;peak=std::max(peak,unsigned(children.size()));
            if(e->task->finished){assert(tick==62);break;}
            for(auto it=children.begin();it!=children.end();){
                auto* t=*it;auto* particle=static_cast<LagiBossGrowthParticleTask*>(t->area);
                assert(particle->scroll==&e->scroll);LagiBossGrowthParticleTask::Update(particle);
                const auto before=graphicEngineStatus.m14_vdp1Context[0].mC;LagiBossGrowthParticleTask::Draw(particle);
                if(t->finished){assert(graphicEngineStatus.m14_vdp1Context[0].mC==before);retire(t);it=children.erase(it);}
                else{++draws;++it;}
            }
            auto& ctx=graphicEngineStatus.m14_vdp1Context[0];assert(ctx.mC==ctx.m1C && !matrixDepth);
            for(unsigned i=0;i<ctx.mC;++i){const auto& cmd=mainContextVdp1[0][i];assert(cmd.m0_CMDCTRL==0x1006 && cmd.m4_CMDPMOD==0x04c0 && cmd.m6_CMDCOLR==0xc3e0);assert(ctx.m24_vdp1Packets[i].m6_vdp1EA==&cmd && ctx.m24_vdp1Packets[i].m4_bucketTypes==0);}
        }
        assert(rngCalls==4840 && allocations==606 && lookAtCalls==605-failed && !p.timeline.fault);
        assert(e->task->finished && p.effectCompleted && peak<=390);
        assert(e->counters.attempts==605 && e->counters.allocationDrops==failed && e->counters.packetDrops==0);
        if(scenario==2)assert(!e->counters.submitted);else assert(e->counters.submitted>0);if(scenario==2)assert(!draws);else assert(draws>0);
        retire(e->task);pt.children.clear();p.growthEffect=nullptr;assert(linked.size()==2);
    }
    p.effectCompleted=false;failEvery=0;auto* e=static_cast<LagiBossGrowthEffectTask*>(s.beginGrowthEffect(&p));assert(e);p.growthEffect=e;ov.m18_dragon=nullptr;
    LagiBossGrowthEffectTask::Update(e);assert(p.timeline.fault && !p.effectCompleted && e->task->finished && e->task->children.empty());
    // Saturated command list: report the dropped line without mutating the list.
    LagiBossGrowthParticleTask particle;s_task particleTask;particle.task=&particleTask;
    GrowthEffectCounters counters;particle.counters=&counters;
    particle.state.position={0,0,2*65536};particle.state.extent=409;particle.state.type=3;
    resetPackets();auto& context=graphicEngineStatus.m14_vdp1Context[0];context.mC=1018;
    LagiBossGrowthParticleTask::Draw(&particle);
    assert(counters.packetDrops==1 && counters.submitted==0 && context.mC==1018 && context.m1C==0);
    resetPackets();LagiBossGrowthParticleTask::Draw(&particle);
    assert(counters.packetDrops==1 && counters.submitted==1 && context.mC==1 && context.m1C==1);
    retire(e->task);pt.children.clear();p.growthEffect=nullptr;assert(!s.beginGrowthEffect(&p));
    linked.clear();activeBossGrowthParent=nullptr;
}
