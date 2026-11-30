#include "lagi/garil_multi_runtime.h"
#include "lagi/garil_multi_actor_seed.h"
#include "lagi/garil_multi_member_attack.h"
#include "lagi/garil_multi_member_death.h"
#include "lagi/garil_multi_native_models.h"
#include "lagi/native_task_disposal.h"
#include "lagi_battle_enemy_lifecycle.h"
#include "battle/battleDragon.h"
#include "audio/systemSounds.h"

namespace {
using MemberState=LagiGarilMultiMemberLink::State;
using Vec=lagi::GarilMultiVector;
static Vec multiReadVec(const sVec3_FP& p) {return {p[0].asS32(),p[1].asS32(),p[2].asS32()};}
static sVec3_FP multiWriteVec(const Vec& p) {return {p[0],p[1],p[2]};}
static u32 multiRandom(){return randomNumber();}
static s32 multiCos(unsigned a){return getCos(a).asS32();}
static s32 multiSin(unsigned a){return getSin(a).asS32();}
struct LagiGarilMultiMember : s_workAreaTemplateWithCopy<LagiGarilMultiMember> {
    LagiGarilMultiMemberLink* link{};
    const u16* sharedFlags{};
    lagi::GarilMultiMemberMotion motion;
    lagi::GarilMultiMemberAttack attack;
    lagi::GarilMultiMemberDeath death;
    lagi::GarilMultiDamageState damage;
    LagiBattleModelTargetState targets;
    std::array<LagiGarilMultiModelImpact,3> impacts{};
    std::vector<s_3dModel> models;
    sEnemyLifeMeterTask* meter{};
    sVec3_FP world;
    u8 radius{},mode{},modelCount{};
    bool variant{},targetsRegistered{},retired{},hidden{};
    static bool Init(LagiGarilMultiMember* self) {
        const auto desc=g_BTL_A5->getSaturnPtr(0x060AD0E0);
        if(!lagiCreateBattleEnemyModels(self,self->m0_fileBundle,self->modelCount,self->models,
            readSaturnEA(desc+8),readSaturnU8(desc+2)))return false;
        // 0607134A registers group targets with zero group id for this family.
        if(!lagiInitBattleEnemyModelTargets(self,0,self->models,self->targets,{}))return false;
        self->targetsRegistered=true;
        for(auto& model:self->models)
            for(unsigned i=0;i<model.m52_targetableCount;++i)model.m54_targetables[i].m50_flags&=~0x80000u;
        self->meter=createEnemyLifeMeterTask(&self->world,0,&self->damage.health,readSaturnU8(desc+1));
        if(!self->meter)return false;
        auto& model=self->models[0];
        initAnimation(&model,self->m0_fileBundle->getAnimation(readSaturnU16(readSaturnEA(desc+12))));
        const u32 word=multiRandom();
        const auto frames=model.m30_pCurrentAnimation?model.m30_pCurrentAnimation->m4_numFrames:0;
        if(!frames)return false;
        // 0605D5E6..0605D662: advance the native animation N times, not a
        // seek that might bypass its authored pose-track state.
        const auto n=performModulo2(frames,word);
        for(unsigned i=0;i<n;++i)stepAnimation(&model);
        return true;
    }
    static void RetireTargets(LagiGarilMultiMember* self) {
        if(self->targetsRegistered)lagiGarilMultiRetireTargets(self->models,self->retired);
    }
    static void Fail(LagiGarilMultiMember* self) {
        self->link->state=MemberState::Failed;
        self->getTask()->markFinished();
    }
    static void Update(LagiGarilMultiMember* self) {
        if(self->link->task!=self||self->link->state!=MemberState::Ready)return;
        auto* overlay=gBattleManager->m10_battleOverlay;
        auto* engine=overlay->m4_battleEngine;
        auto* dragon=overlay->m18_dragon;
        auto& m=self->motion;
        m.flags=self->link->flags;
        if(!self->retired&&!lagiGarilMultiRefreshTargets(self->models)){Fail(self);return;}
        Vec world{};
        for(unsigned i=0;i<3;++i)world[i]=lagi::formationAdd(engine->mC_battleCenter[i].asS32(),m.local[i]);
        self->world=multiWriteVec(world);
        if(!self->retired&&self->meter){
            lagiGarilMultiSetDamageWeight(self->models,1,10);
            if(lagiGarilMultiApplyDamage(self,self->models,self->damage,m.flags,*self->meter,self->world,self->impacts)){
                m.flags|=1;playSystemSoundEffect(0x65);
            }
        }
        auto animate=[&](){return stepAnimation(&self->models[0]);};
        switch(self->mode){
        case 0:{
            const auto event=lagi::garilMultiStepMemberIdle(m,*self->sharedFlags,self->radius,multiRandom,multiCos,multiSin,animate);
            if(event.retireTargets)RetireTargets(self);
            if(event.nextMode){self->mode=event.nextMode;self->attack={};self->death={};}
            break;
        }
        case 1:{
            animate();
            const auto event=lagi::garilMultiStepMemberAttack(m,self->attack,world,multiReadVec(dragon->m8_position),multiReadVec(dragon->mF0),
                engine->m188_flags.m2000,multiRandom,multiCos,multiSin,
                [](const Vec& d){sVec2_FP a;computeLookAt(multiWriteVec(d),a);return std::array<s32,2>{a[0].asS32(),a[1].asS32()};},
                [](const Vec& a,s32 ar,const Vec& b,s32 br){sVec3_FP hit;return lagiBattleContactPoint(multiWriteVec(a),ar,multiWriteVec(b),br,hit);},
                animate,[&](const Vec& p){engine->m3F4_cameraPositionWhileShooting=multiWriteVec(p);});
            if(event.startSound)playSystemSoundEffect(0x68);
            if(event.hit){applyDamageToDragon(dragon->m8C,0x16,self->world,3,multiWriteVec(m.velocity),0);playSystemSoundEffect(0x67);}
            if(event.returnIdle)self->mode=0;
            break;
        }
        case 11:{
            animate();
            const auto event=lagi::garilMultiStepMemberDeath(m,self->death,world,self->variant,multiRandom);
            self->world=multiWriteVec(world);
            if(event.meterDefeated&&self->meter){
                // Meter is dragon-owned. Detach its borrowed actor storage
                // before relinquishing the pointer; retain actual final HP.
                auto* hp=static_cast<s16*>(allocateHeapForTask(self->meter,sizeof(s16)));
                if(!hp){Fail(self);return;}
                *hp=self->damage.health;self->meter->m24=hp;
                self->meter->m10=self->world;self->meter->m0=nullptr;
                lagiBattleEnemyDefeated(self->meter);self->meter=nullptr;
            }
            if(event.deathSound)playSystemSoundEffect(0x66);
            if(event.impact){
                auto* resource=dramAllocatorEnd[6].mC_fileBundle;
                if(resource)createParticleEffect(resource,lagiNativeBattleParticleQuad(g_BTL_A5->getSaturnPtr(0x060B056C)),
                    &self->world,nullptr,nullptr,0x10000,nullptr,0);
            }
            if(event.hideModel)self->hidden=true;
            break;
        }
        default:Fail(self);return;
        }
        self->link->flags=m.flags;
        self->link->world=multiReadVec(self->world);
    }
    static void Draw(LagiGarilMultiMember* self) {
        if(self->link->task!=self||self->link->state!=MemberState::Ready||self->hidden)return;
        // 0605E14C: one native model callback inside the world transform.
        pushCurrentMatrix();translateCurrentMatrix(self->world);
        rotateCurrentMatrixYXZ(multiWriteVec(self->motion.rotation));
        auto& model=self->models[0];model.m18_drawFunction(&model);popMatrix();
        // The native positional hit-light service 0608330C is a separate
        // effect binding; retain its timer without substituting a tint.
        if(self->impacts[0].marker)--self->impacts[0].marker;
    }
    static void Delete(LagiGarilMultiMember* self) {
        RetireTargets(self);lagiRetireBattleEnemyMeter(self->meter);
        if(self->link->task==self){
            self->link->task=nullptr;
            if(self->link->state!=MemberState::Failed)self->link->state=MemberState::Retired;
        }
    }
    static TypedTaskDefinition* getTypedTaskDefinition(){
        static TypedTaskDefinition definition={nullptr,&Update,&Draw,&Delete};return &definition;
    }
};
}

static bool createMultiMember(s_workAreaCopy* formation,LagiGarilMultiMemberLink& link,
    const u16& sharedFlags,unsigned index,bool variant,bool respawn,bool negativeZ) {
    if(!formation||index>=10||!g_BTL_A5||dramAllocatorEnd.size()<=6||
        !dramAllocatorEnd[2].mC_fileBundle||!dramAllocatorEnd[2].mC_fileBundle->m0_fileBundle)return false;
    if(respawn ? (link.state!=MemberState::Ready||!link.task||!(link.flags&0x40u)) :
        (link.state!=MemberState::Empty||link.task))return false;
    auto* self=createSubTaskWithCopy<LagiGarilMultiMember>(formation);
    if(!self)return false;
    lagi::tasks::register_work_area_disposer(self,[](void* p){delete static_cast<LagiGarilMultiMember*>(p);});
    auto* resource=dramAllocatorEnd[2].mC_fileBundle;
    self->m0_fileBundle=resource->m0_fileBundle;self->m4_vd1Allocation=resource->m4_vd1Allocation;
    self->link=&link;self->sharedFlags=&sharedFlags;self->variant=variant;
    // Resident 0602FC06 calls descriptor Init synchronously at 0602FC62,
    // before 0605D37C consumes the four factory positioning RNG words.
    if(!LagiGarilMultiMember::Init(self)){
        if(!respawn)link.state=MemberState::Failed;
        self->getTask()->markFinished();
        return false;
    }
    const auto height=readSaturnU8(g_BTL_A5->getSaturnPtr(0x060B1080+index));
    self->radius=readSaturnU8(g_BTL_A5->getSaturnPtr(0x060B108A+index));
    const auto seed=lagi::garilMultiSeedMember(height,self->radius,multiRandom,multiCos,multiSin);
    auto& m=self->motion;m.local=m.target={seed.x,seed.y,seed.z};m.orbit=seed.orbitAngle;
    m.driftTimer=seed.driftTimer;m.bobStep=seed.bobAngle;
    if(respawn){
        // 0605D474..0605D572: R6=1 enters from a distant Z coordinate.
        // R7 selects the side and the extra signed random orbit offset.
        m.local[2]=negativeZ?-0x12C000:0x12C000;
        const bool sign=(multiRandom()&0x08000000u)!=0;
        const u32 word=multiRandom();
        const s32 signedWord=lagi::formationSignedBits(sign?word|0xF0000000u:word&0x0FFFFFFFu);
        m.orbit=u32(MTH_Mul(signedWord,0x2000).asS32())+(negativeZ?0x04000000u:0xFC000000u);
        const unsigned angle=(m.orbit>>16)&0xFFFu;
        const s32 r=s32(self->radius)<<12;
        m.target[0]=MTH_Mul(multiCos(angle),r).asS32();
        m.target[2]=MTH_Mul(multiSin(angle),r).asS32();
        if(negativeZ)m.flags|=0x4000u;
    }
    m.desired[1]=lagi::formationSignedBits(0x04000000u-m.orbit);
    if(respawn)link.task->getTask()->markFinished();
    link.task=self;link.flags=m.flags;link.state=MemberState::Ready;link.world={};
    return true;
}

bool lagiCreateGarilMultiMember(s_workAreaCopy* formation,LagiGarilMultiMemberLink& link,
    const u16& sharedFlags,unsigned index,bool variant) {
    return createMultiMember(formation,link,sharedFlags,index,variant,false,false);
}
bool lagiRespawnGarilMultiMember(s_workAreaCopy* formation,LagiGarilMultiMemberLink& link,
    const u16& sharedFlags,unsigned index,bool variant,bool negativeZ) {
    return createMultiMember(formation,link,sharedFlags,index,variant,true,negativeZ);
}
