// Original BTL_A3 growth child060609E8 and particle06085B84.
// Included after the native growth parent in the battle-model TU.
#include "lagi/garil_boss_growth_line.h"

namespace {
sVec3_FP growthParticleNativeVec(const lagi::BossGrowthEffectVec& v){return {v[0],v[1],v[2]};}
lagi::BossGrowthEffectVec growthParticleRawVec(const sVec3_FP& v){return {v[0].asS32(),v[1].asS32(),v[2].asS32()};}
struct GrowthParticleMatrix {
    void push(){pushCurrentMatrix();}
    void translate(const lagi::BossGrowthEffectVec& v){translateCurrentMatrix(growthParticleNativeVec(v));}
    void rotateYXZ(const lagi::BossGrowthEffectVec& v){rotateCurrentMatrixYXZ(growthParticleNativeVec(v));}
    lagi::BossGrowthEffectVec transform(const lagi::BossGrowthEffectVec& v){
        const auto local=growthParticleNativeVec(v);sVec3_FP out;
        transformAndAddVecByCurrentMatrix(&local,&out);return growthParticleRawVec(out);
    }
    void pop(){popMatrix();}
};
struct GrowthEffectCounters { unsigned attempts{},allocationDrops{},packetDrops{},submitted{}; };
struct LagiBossGrowthParticleTask : s_workAreaTemplate<LagiBossGrowthParticleTask> {
    lagi::BossGrowthParticleState state;
    // Borrowed from direct effect parent. The scheduler retires children
    // before disposing the parent; only the parent publishes scroll each tick.
    const lagi::BossGrowthEffectVec* scroll{};
    GrowthEffectCounters* counters{};
    static void Update(LagiBossGrowthParticleTask* self){
        if(!self->scroll){self->getTask()->markFinished();return;}
        lagi::stepBossGrowthParticle(self->state,*self->scroll);
        if(self->state.finished)self->getTask()->markFinished();
    }
    static void Draw(LagiBossGrowthParticleTask* self){
        // Original update clears its Draw callback on nonpositive scale.
        if(self->state.finished || self->getTask()->isFinished() || self->state.type>=lagi::bossGrowthParticleColors.size())return;
        GrowthParticleMatrix matrix;
        const auto line=lagi::bossGrowthParticleViewLine(self->state,matrix);
        const auto& c=graphicEngineStatus.m405C;
        const lagi::BossGrowthLineProjection projection{c.m10_nearClipDistance.asS32(),c.m14_farClipDistance.asS32(),
            c.m18_widthScale.asS32(),c.m1C_heightScale.asS32(),c.mC,c.mE,c.mA,c.m8};
        lagi::BossGrowthScreenLine screen{};
        if(!lagi::projectBossGrowthLine(line,projection,screen))return;
        auto& ctx=graphicEngineStatus.m14_vdp1Context[0];
        if(ctx.mC>=1018 || ctx.m0_currentVdp1WriteEA==mainContextVdp1[0].end() ||
           ctx.m20_pCurrentVdp1Packet>=ctx.m24_vdp1Packets+1024){
            if(self->counters)++self->counters->packetDrops;
            return;
        }
        auto& cmd=*ctx.m0_currentVdp1WriteEA;cmd={};
        cmd.m0_CMDCTRL=lagi::bossGrowthParticleControl;cmd.m4_CMDPMOD=lagi::bossGrowthParticleMode;
        cmd.m6_CMDCOLR=lagi::bossGrowthParticleColors[self->state.type];
        cmd.mC_CMDXA=static_cast<s16>(screen[0][0]);cmd.mE_CMDYA=static_cast<s16>(-screen[0][1]);
        cmd.m10_CMDXB=static_cast<s16>(screen[1][0]);cmd.m12_CMDYB=static_cast<s16>(-screen[1][1]);
        // Original0602CBC8 receives depth=0. Do not invent a world-depth key.
        ctx.m20_pCurrentVdp1Packet->m4_bucketTypes=lagi::bossGrowthParticleBucket;
        ctx.m20_pCurrentVdp1Packet->m6_vdp1EA=&cmd;
        ++ctx.m20_pCurrentVdp1Packet;++ctx.m0_currentVdp1WriteEA;++ctx.m1C;++ctx.mC;
        if(self->counters)++self->counters->submitted;
    }
    static TypedTaskDefinition* getTypedTaskDefinition(){
        static TypedTaskDefinition def={nullptr,&Update,&Draw,nullptr};return &def;
    }
};
struct LagiBossGrowthEffectTask : s_workAreaTemplate<LagiBossGrowthEffectTask> {
    lagi::BossGrowthEffectState state;
    GrowthEffectCounters counters;
    lagi::BossGrowthEffectVec scroll{};
    LagiBossGrowthParent* parent{};
    s_battleDragon* dragon{};
    bool parentLive()const{
        auto* task=lagi::tasks::find_linked_work_area_task(parent);
        return parent && activeBossGrowthParent==parent && task && !task->isFinished();
    }
    void spawn(const lagi::BossGrowthEffectParticle& record){
        ++counters.attempts;
        auto* child=createSubTask<LagiBossGrowthParticleTask>(this);
        if(!child){++counters.allocationDrops;return;} // preserve RNG calls on failure
        lagi::tasks::register_work_area_disposer(child,[](void* p){delete static_cast<LagiBossGrowthParticleTask*>(p);});
        child->scroll=&scroll;child->counters=&counters;
        child->state=lagi::makeBossGrowthParticle(record,[](const auto& v){
            sVec3_FP angles{};computeLookAt(growthParticleNativeVec(v),angles);return growthParticleRawVec(angles);
        });
    }
    static void Update(LagiBossGrowthEffectTask* self){
        if(!self->parentLive()){self->getTask()->markFinished();return;}
        auto* p=self->parent;
        if(p->timeline.fault || !p->liveOverlay() || !p->liveSource() ||
           p->overlay->m18_dragon!=self->dragon || !p->linkedLive(self->dragon)){
            p->timeline.fault=true;self->getTask()->markFinished();return;
        }
        self->scroll=growthParticleRawVec(p->engine->m1A0_battleAutoScrollDelta);
        lagi::BossGrowthEffectHotpoints points{};
        for(unsigned i=0;i<points.size();++i)points[i]=growthParticleRawVec(self->dragon->mFC_hotpoints[i]);
        auto random=[](){return randomNumber();};auto emit=[&](const auto& record){self->spawn(record);};
        lagi::stepBossGrowthEffect(self->state,points,random,emit);
        if(self->state.finished){
            if(!p->completeGrowthEffect(self))p->timeline.fault=true;
            self->getTask()->markFinished();
        }
    }
    static void Delete(LagiBossGrowthEffectTask* self){
        const auto& c=self->counters;
        PDS_Log("[GarilGrowthEffect] natural=%u attempts=%u allocationDrops=%u packetDrops=%u submitted=%u\n",
            unsigned(self->state.finished),c.attempts,c.allocationDrops,c.packetDrops,c.submitted);
    }
    static TypedTaskDefinition* getTypedTaskDefinition(){
        static TypedTaskDefinition def={nullptr,&Update,nullptr,&Delete};return &def;
    }
};
s_workArea* lagiBeginBossGrowthEffect(s_workArea* area){
    auto* linked=lagi::tasks::find_linked_work_area_task(area);
    if(!area || activeBossGrowthParent!=area || !linked || linked->isFinished())return nullptr;
    auto* p=static_cast<LagiBossGrowthParent*>(area);
    if(p->timeline.fault || !p->liveOverlay() || !p->liveSource() || p->growthEffect || !p->model)return nullptr;
    auto* dragon=p->overlay->m18_dragon;
    if(!dragon || !p->linkedLive(dragon))return nullptr;
    auto* effect=createSubTask<LagiBossGrowthEffectTask>(p);
    if(!effect)return nullptr;
    lagi::tasks::register_work_area_disposer(effect,[](void* q){delete static_cast<LagiBossGrowthEffectTask*>(q);});
    effect->parent=p;effect->dragon=dragon;return effect;
}
}
void lagiBindBossGrowthEffectServices(LagiBossGrowthServices& services){services.beginGrowthEffect=&lagiBeginBossGrowthEffect;}
