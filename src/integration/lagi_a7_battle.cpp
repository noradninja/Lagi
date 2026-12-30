#include "lagi/lagi_azel_upstream_prelude.h"
#include "lagi/native_battle_models.h"
#include "lagi/a7_encounters.h"
#include "lagi/lagi_render_bridge.h"
#include "lagi/particle_audit.h"
#include "battle/particleEffect.h"
#include "lagi/native_task_disposal.h"
#include "lagi/platform.h"
#include "lagi_battle_enemy_lifecycle.h"
#include "battle/BTL_A7/BTL_A7_data.h"
#include "battle/battleManager.h"
#include "battle/battleEngine.h"
#include "battle/battleEngineSub0.h"
#include "battle/battleFormationBase.h"
#include "battle/battleEnemyLifeMeter.h"
#include "battle/battleDragon.h"
#include "battle/battleGenericData.h"
#include "battle/homingLaser.h"
#include "lagi/native_battle_projectiles.h"
#include "battle/battleTargetable.h"
#include "battle/battleTextDisplay.h"
#include "battle/battleDamageDisplay.h"
#include "battle/battleDebris.h"
#include "kernel/graphicalObject.h"
#include "kernel/fileBundle.h"
#include "kernel/animation.h"
#include "kernel/vdp1Allocator.h"
#include "commonOverlay.h"
#include "town/town.h"
#include "audio/systemSounds.h"
#include "audio/soundDriver.h"
#include "3dModels.h"
#include "mainMenuDebugTasks.h"

void battleEngine_UpdateSub1Sub0(s32);
#include "lagi_battle_projectile_types.h"
void battleEngine_displayAttackName(int,int,int);
void increaseStatsCount(int);
void battleEngine_PlayAttackCamera(int);
void setupConditionalLightColor(int);
void clearLightColor();

namespace {
// Disc 1 BTL_A7 formation factories. Each group owns a separate NPC pair,
// COMMON enemy record, model descriptor table and local spacing table.
struct Group {
    u32 positions, models;
    int slot, type, count, animation;
};
constexpr Group tower{0x060a9f90,0x060aa0e8,14,84,3,0x1c};
constexpr Group swarm{0x060aa1b8,0x060aa304,16,29,5,0x9c};
constexpr Group wing{0x060aa38c,0x060aa8e8,18,31,6,0x7c};
constexpr Group trio{0x060a85c8,0x060a8754,12,37,3,0x44};

struct Actor;
struct Formation : s_workAreaTemplateWithArgAndBase<Formation,sFormationTaskBase> {
    Actor* actors[8]{};
    int alive=0;
    unsigned next=0, turn=0;
    int pattern=0, lastQuadrant=-1, intro=0;
    bool primed=false;
    lagi::a7::Action action{};
    u32 factory=0;
    int age=0;
    int diveIndex=-1;
    bool diving=false;
    int loop=0, lastTurn=0;
    bool flankArmed=false;
    lagi::a7::SkimmerTurns skimmers{};
    int slots[2]{};
    int safe=0, danger=0;
    int interval=0;
    bool failed=false;
};
struct Actor : s_workAreaTemplateWithCopy<Actor> {
    Formation* formation=nullptr;
    sVec3_FP local{}, goal{}, position{}, rotation{};
    sEnemyLifeMeterTask* meter=nullptr;
    s16 health=0, pending=0, light=0;
    u32 flags=0;
    int slot=0, power=0, frame=0, index=0;
    int depth=0, number=0;
    int surfaceModel=0;
    // Diagnostics describe existing adapter decisions; never drive them.
    int auditVisual=-1, auditVisualAge=0;
    bool auditSurfaceSplash=false;
    sProcessed3dModel* wake=nullptr;
    sLaserData laser{};
    sHomingLaserTrailData trail{};
    sVec3_FP head{}, aim{};
    u8 count=0;
    std::vector<s_3dModel> models;
    LagiBattleModelTargetState targets{};
};

auto* engine() { return gBattleManager->m10_battleOverlay->m4_battleEngine; }

// Read-only correlation of the currently linked adapter's pose with the
// shared target/radar services. Positions and angles are native values in
// their existing coordinate spaces; no front/rear assumption is made.
void auditFormationPose(Formation* f, const char* event)
{
    static unsigned remaining = 512;
    if (!remaining) return;
    const auto* e = engine();
    for (auto* a : f->actors) {
        if (!a || !a->meter) continue;
        if (!remaining) break;
        --remaining;
        lagi::platform::logging::writef(
            "[A7ActorPose] event=%s engine=%p formation=%p actor=%p owner=%p number=%d age=%d q=%d status=%04x yaw=%d x=%d y=%d z=%d dragonX=%d dragonY=%d dragonZ=%d depth=%d flags=%08x\n",
            event, static_cast<const void*>(e), static_cast<void*>(f),
            static_cast<void*>(a), static_cast<void*>(static_cast<s_workAreaCopy*>(a)),
            a->number, f->age, int(e->m22C_dragonCurrentQuadrant),
            unsigned(e->m1E0_quadrantBitStatus), a->rotation.m4_Y.asS32(),
            a->position.m0_X.asS32(), a->position.m4_Y.asS32(), a->position.m8_Z.asS32(),
            e->m104_dragonPosition.m0_X.asS32(), e->m104_dragonPosition.m4_Y.asS32(),
            e->m104_dragonPosition.m8_Z.asS32(), a->depth, unsigned(a->flags));
    }
}

void draw(Actor* a) {
    if (!a->meter) return;
    if (a->frame && a->slot!=12) sHomingLaserTask_DrawSub1(&a->trail);
    const bool auditUnderwater=a->depth<0 && a->slot==wing.slot;
    const bool auditWake=a->wake && (a->formation->loop==0x6c || a->formation->action.shift);
    const int auditVisual=int(auditUnderwater)+2*int(auditWake);
    static std::uint32_t nextAuditId=0;
    std::uint32_t auditId=0;
    if((a->wake || a->slot==wing.slot) && auditVisual!=a->auditVisual && nextAuditId<256) {
        auditId=++nextAuditId;
        lagi::platform::logging::writef("[A7VisualAudit] id=%u actor=%p formation=%p number=%d age=%d previous=%d current=%d previousTicks=%d depth=%d loop=%d\n",
            unsigned(auditId),static_cast<void*>(a),static_cast<void*>(a->formation),a->number,a->formation->age,
            a->auditVisual,auditVisual,a->formation->age-a->auditVisualAge,a->depth,a->formation->loop);
        a->auditVisual=auditVisual;
        a->auditVisualAge=a->formation->age;
    }
    const auto previousAudit=lagi::azel_bridge::set_submission_audit_id(auditId);
    if (a->flags & 0x800000) setupConditionalLightColor(a->light);
    pushCurrentMatrix();
    translateCurrentMatrix(&a->position);
    rotateCurrentMatrixYXZ(&a->rotation);
    for (auto& model:a->models) {
        // STK02 has an authored third hierarchy with mesh PMOD. All
        // three hierarchies share the eight-bone pose and hotpoint layout.
        if(a->depth<0 && a->slot==wing.slot)model.mC_modelIndexOffset=0x0c;
        model.m18_drawFunction(&model);
        model.mC_modelIndexOffset=a->surfaceModel;
        int i=0;
        for (auto& bone:model.m44_hotpointData)
            for (auto& point:bone)
                if (i<model.m52_targetableCount) model.m58_targetablePositions[i++]=point;
    }
    if(a->wake && (a->formation->loop==0x6c || a->formation->action.shift)) {
        // STK01 hierarchy 0C is the single mesh shell. Publish successive
        // local offsets without modifying the attacker or its target pose.
        for(int k=0;k<2;++k) {
            const int phase=(a->formation->age+6*k)%12;
            sVec3_FP offset{};
            offset.m8_Z=-(phase+1)*0x1600;
            pushCurrentMatrix();
            translateCurrentMatrix(&offset);
            addObjectToDrawList(a->wake);
            popMatrix();
        }
    }
    popMatrix();
    lagi::azel_bridge::set_submission_audit_id(previousAudit);
    if (a->flags & 0x800000) {
        a->flags &= ~0x800000u;
        clearLightColor();
    }
}
void retire(Actor* a) {
    if (!a->meter) return;
    lagiRetireBattleEnemyModelTargets(a,a->flags,a->models,nullptr);
    lagiRetireBattleEnemyMeter(a->meter);
}
// A7 060A6388 reads the trail texture base from NPC 0. Keep all trail
// vectors in the actor so the last segment cannot outlive its model.
void fire(Actor* a) {
    auto* dragon=gBattleManager->m10_battleOverlay->m18_dragon;
    a->head=a->position;
    a->aim=dragon->m8_position;
    if (a->slot!=12) {
        auto* resource=dramAllocatorEnd[0].mC_fileBundle;
        if (!resource || !resource->m4_vd1Allocation) return;
        sHomingLaserTask_InitSub0(&a->trail,a,&a->head,
            resource->m4_vd1Allocation->m4_vdp1Memory,&a->laser);
    }
    playSystemSoundEffect(a->slot==trio.slot?0x68:0x67);
    a->frame=1;
}
void attackStep(Actor* a) {
    auto* dragon=gBattleManager->m10_battleOverlay->m18_dragon;
    const bool charge=a->slot==12;
    const int t=a->frame;
    auto& scroll=engine()->m1A0_battleAutoScrollDelta;
    a->head+=scroll;
    a->aim+=scroll;
    const auto target=t>16 && charge ? a->position : a->aim;
    const int left=t<=16 ? 17-t : 33-t;
    if (charge || t<=16)
        for (int axis=0;axis<3;++axis)
            a->head[axis]+=fixedPoint::fromS32((target[axis].asS32()-a->head[axis].asS32())/left);
    if (charge) a->position=a->head;
    else {
        a->trail.mC=t>16;
        sHomingLaserTask_shiftTrailSegments(&a->trail,&a->head,&scroll);
    }
    if (t==16) {
        sVec3_FP contact{};
        if (dragon->m8C.m8 && lagiBattleContactPoint(a->head,charge?0x3000:0x1000,
            *dragon->m8C.m8,0x3000,contact)) {
            const sVec3_FP zero{};
            applyDamageToDragon(dragon->m8C,a->power,contact,2,zero,0xccc);
            lagi::platform::logging::writef("[A7Combat] impact npc=%d power=%d\n",a->slot,a->power);
        }
    }
    if (++a->frame>(charge?32:16+a->trail.m4_numLaserNodes)) {
        a->frame=0;
        if(a->slot==swarm.slot)initAnimation(&a->models.front(),a->m0_fileBundle->getAnimation(swarm.animation));
    }
}
// STK02 0605B270..B350. The particle task retains the quad list,
// so its storage must survive the actor and subsequent battles.
void splash(Actor* a, bool crossing) {
    auto* owner=dramAllocatorEnd[wing.slot].mC_fileBundle;
    if (!owner || !owner->m4_vd1Allocation) return;
    static const auto spray=initVdp1Quad(g_BTL_A7->getSaturnPtr(0x060aa728));
    if (spray.empty()) return;
    auto pos=a->position;
    pos.m4_Y=0x5666;
    static std::uint32_t nextParticleId=0;
    std::uint32_t id=0;
    if((crossing || !a->auditSurfaceSplash) && nextParticleId<128) {
        id=++nextParticleId;
        if(!crossing) a->auditSurfaceSplash=true;
        lagi::platform::logging::writef("[A7SplashAudit] id=%u actor=%p age=%d crossing=%u depth=%d\n",
            unsigned(id),static_cast<void*>(a),a->formation->age,unsigned(crossing),a->depth);
    }
    const auto oldId=lagi::audit::set_particle_id(id);
    createParticleEffect(owner,&spray,&pos,nullptr,nullptr,crossing?0x60000:0x18000,nullptr,0);
    lagi::audit::set_particle_id(oldId);
}
void update(Actor* a) {
    if (!a->meter) return;
    const LagiBattleModelDamageHooks hooks{nullptr,
        [](void*)->u8 {return engine()->m22C_dragonCurrentQuadrant;},
        [](void*) {return bool(engine()->m188_flags.m1000);},
        [](void*,u32,s_workAreaCopy*,sBattleTargetable&){},
        [](void*,s_workAreaCopy* owner,sBattleTargetable& t,int mode){createHitSparkEffect(owner,t,mode);},
        [](void*,s_workAreaCopy* owner,s16 n,sVec3_FP* p,int mode){createDamageDisplayTask(owner,n,p,mode);}
    };
    const bool hit=lagiUpdateBattleEnemyModelDamage({a,a->flags,a->health,a->targets.healthFloor,
        a->pending,a->light,a->meter->m31,a->position,a->models,a->targets},hooks);
    if (hit && a->health<=0) {
        if(a->auditVisual>=0)
            lagi::platform::logging::writef("[A7VisualAudit] stage=defeat actor=%p formation=%p number=%d age=%d previous=%d previousTicks=%d\n",
                static_cast<void*>(a),static_cast<void*>(a->formation),a->number,a->formation->age,
                a->auditVisual,a->formation->age-a->auditVisualAge);
        lagiRetireBattleEnemyModelTargets(a,a->flags,a->models,nullptr);
        // 06059430 / 0605AD50 use 0605EED8. Parent debris to the
        // resource so its children and model live through the last kill.
        auto* resource=dramAllocatorEnd[a->slot].mC_fileBundle;
        if(resource && a->models.front().m12_numBones) {
            createBoneDebris(resource,resource,&a->models.front(),&a->position,&a->rotation,
                nullptr,nullptr,-44,0x1fffff,0,0,0,0x10000,0);
            lagi::platform::logging::writef("[A7Death] actor=%d slot=%d bones=%d\n",
                a->number,a->slot,int(a->models.front().m12_numBones));
        }
        if(a->slot==wing.slot && a->formation->factory==0x06059d14)splash(a,true);
        a->frame=0;
        increaseStatsCount(8);
        playSystemSoundEffect(0x66);
        lagiBattleEnemyDefeated(a->meter);
        a->meter=nullptr;
        --a->formation->alive;
        lagi::platform::logging::writef("[A7Combat] defeated remaining=%d\n",a->formation->alive);
        // The dragon-owned meter reads position and HP while it fades.
        // Keep the inert actor's storage until formation retirement.
        return;
    }
    for(int k=0;k<3;++k) {
        const int delta=a->goal[k].asS32()-a->local[k].asS32();
        const int step=delta/16;
        a->local[k]+=fixedPoint::fromS32(step?step:delta);
    }
    a->position=a->formation->m2C_posBlock.m0_position+a->local;
    if (a->slot==wing.slot && a->formation->factory==0x06059d14) {
        auto& f=*a->formation;
        const int old=a->depth;
        a->depth=lagi::a7::depth(old,f.diving && a->number==f.diveIndex);
        a->position.m4_Y+=fixedPoint::fromS32(a->depth);
        if(a->depth==lagi::a7::diveBottom && old!=a->depth)
            lagi::platform::logging::writef("[A7Mesh] actor=%d depth=%d model=0C\n",a->number,a->depth);
        const bool crossing=(old==0)!=(a->depth==0);
        if (crossing || (a->depth==0 && ((f.age+a->index)%4)==0))
            splash(a,crossing);
        if (crossing)
            lagi::platform::logging::writef("[A7Motion] actor=%d depth=%d y=%d\n",
                a->number,a->depth,a->position.m4_Y.asS32());
    }
    if (a->frame) attackStep(a);
    stepAnimation(&a->models.front());
}

bool spawn(Formation* f, Group group, int i, int variant, int index) {
    static const Actor::TypedTaskDefinition def{nullptr,update,draw,retire};
    const auto* file=dramAllocatorEnd[group.slot].mC_fileBundle;
    if (!file || !file->m0_fileBundle) return false;
    auto* a=createSubTaskWithCopy<Actor>(f,&def);
    if (!a) return false;
    lagi::tasks::register_work_area_disposer(a,[](void* p){delete static_cast<Actor*>(p);});
    a->formation=f;
    a->m0_fileBundle=file->m0_fileBundle;
    a->local=readSaturnVec3(g_BTL_A7->getSaturnPtr(group.positions+12*i));
    a->goal=a->local;
    a->position=f->m2C_posBlock.m0_position+a->local;
    a->rotation.m4_Y=0x8000000;
    int type=group.type+(variant==1);
    auto desc=g_BTL_A7->getSaturnPtr(group.models+8*variant);
    if (!lagiCreateBattleEnemyModels(a,a->m0_fileBundle,a->count,a->models,desc,1)) return false;
    initAnimation(&a->models.front(),a->m0_fileBundle->getAnimation(group.slot==18 && variant==2 ? 0x84 : group.animation));
    stepAnimation(&a->models.front());
    if (!lagiInitBattleEnemyModelTargets(a,index,a->models,a->targets,{})) return false;
    a->meter=createEnemyLifeMeterTask(&a->position,0,&a->health,type);
    if (!a->meter) { lagiRetireBattleEnemyModelTargets(a,a->flags,a->models,nullptr); a->getTask()->markFinished(); return false; }
    a->surfaceModel=a->models.front().mC_modelIndexOffset;
    if(group.slot==swarm.slot)
        a->wake=a->m0_fileBundle->get3DModel(0x60);
    a->number=index;
    a->targets.hitboxValues=lagi::a7::weights(group.slot,variant);
    a->slot=group.slot;
    a->index=i;
    switch (group.slot) {
    case 12: a->power=30; break;
    case 14: a->power=71; break;
    case 16: a->power=variant==1?18:9; break;
    case 18: a->power=variant==1?70:35; break;
    }
    if (group.slot!=12) {
        const u32 address=group.slot==14 ? 0x060aa160 : group.slot==16 ? 0x060af684 : 0x060aa978;
        BTL_GenericData::parseLaserData(a->laser,g_BTL_A7->getSaturnPtr(address));
    }
    f->actors[index]=a;
    ++f->alive;
    lagi::platform::logging::writef("[A7Combat] actor=%d npc=%d type=%d hp=%d targets=%d\n",
        index,group.slot,type,int(a->health),int(a->models.front().m52_targetableCount));
    return true;
}
void silence(Formation* f) {
    if(f->loop)playBattleSoundEffect(f->loop);
    f->loop=0;
}
void finish(Formation* f) {
    silence(f);
    for (int& slot:f->slots) if (slot) {decreaseNPCRefCount(slot);slot=0;}
}
void launch(Actor* a,lagi::a7::Move move) {
    if(a->slot==swarm.slot)
        initAnimation(&a->models.front(),a->m0_fileBundle->getAnimation(0xa0));
    if(move!=lagi::a7::Sphere) {
        fire(a);
        return;
    }
    sLagiBattleProjectileDescriptor d{};
    d.slot=wing.slot;
    d.quad=g_BTL_A7->getSaturnPtr(0x060aa4c0);
    d.travel=30;
    d.lifetime=40;
    d.horizontalAcceleration=-44;
    playSystemSoundEffect(0x6a);
    d.damage=10+(randomNumber()&3);
    const auto target=gBattleManager->m10_battleOverlay->m18_dragon->m8_position;
    if(!lagiLaunchBallisticQuad(a->position,target,d)) {
        lagi::platform::logging::writef("[A7Action] sphere allocation failed\n");
        return;
    }
    static const auto flash=initVdp1Quad(g_BTL_A7->getSaturnPtr(0x060aa5a0));
    if(!flash.empty())createParticleEffect(dramAllocatorEnd[d.slot].mC_fileBundle,
        &flash,&a->position,nullptr,nullptr,0x10000,nullptr,0);
}

void prepare(Formation* f,int q) {
    using namespace lagi::a7;
    unsigned live=0;
    for(auto* a:f->actors)if(a && a->meter)live|=1u<<a->number;
    const int slot=f->slots[0];
    const bool mixed=f->slots[1]!=0;
    const int pattern=readSaturnS8(g_BTL_A7->getSaturnPtr(0x060a9fb4+f->pattern));
    f->action=slot==wing.slot ? f->skimmers.step(live,f->next,q)
        : plan(slot,mixed,live,f->turn,q,f->next,f->primed,pattern);
    ++f->turn;
    if(f->action.name==Wait)return;
    auto& action=f->action;
    // 06058B84..C14 arms evasion on a flank before ordering
    // movement. A queued turn must not force another immediate shift.
    if(slot==swarm.slot && !mixed && action.name==Evade) {
        if(!f->flankArmed)action.shift=0;
        f->flankArmed=!f->flankArmed;
    } else f->flankArmed=false;
    if(action.name==Evade && !action.shift) {
        f->loop=0x6c;
        playPCM(f,f->loop);
    }
    const int first=liveIndex(action.shooters,f->next);
    if(first>=0)f->next=first+1;
    if(slot==tower.slot) {
        f->primed=q==1 || q==3;
        if(action.shift) {
            f->pattern=(f->pattern+1)%10;
            f->m2C_posBlock.m30_target.m4_Y=pattern==2?0x4000:pattern==3?-0x6000:0;
            f->m2C_posBlock.m78_interpRate=0xa3d;
        }
    }
    if(slot==trio.slot) {
        f->safe=15^(1<<q);
        battleEngine_FlagQuadrantBitForSafety(0);
        battleEngine_FlagQuadrantBitForSafety(f->safe);
    }
    for(auto* a:f->actors) {
        if(!a || !a->meter)continue;
        if(slot==trio.slot)
            a->goal=readSaturnVec3(g_BTL_A7->getSaturnPtr(trio.positions+36*q+12*a->index));
        else if(slot==swarm.slot && !mixed)
            a->goal=readSaturnVec3(g_BTL_A7->getSaturnPtr(swarm.positions+60*(f->turn&1)+12*a->index));
        else if(mixed || slot==wing.slot)
            a->goal.m0_X=-a->goal.m0_X;
    }
    f->diveIndex=action.name==Dive ? liveIndex(live,f->next) : -1;
    lagi::platform::logging::writef("[A7Clock] age=%d since=%d interval=%d\n",
        f->age,f->age-f->lastTurn,f->interval);
    f->lastTurn=f->age;
    lagi::platform::logging::writef("[A7Action] factory=%08X attack=%d quadrant=%d live=%02x shots=%02x dive=%d shift=%d\n",
        f->factory,int(action.name),q,live,action.shooters,f->diveIndex,action.shift);
    auditFormationPose(f, "decision");
}

void sequence(Formation* f) {
    using namespace lagi::a7;
    auto* e=engine();
    const int t=++f->m20;
    if(t==1 && f->diveIndex>=0)playSystemSoundEffect(0x6b);
    f->diving=f->diveIndex>=0 && t<=22 && f->alive>1;
    const int delay=f->action.name==Ray?16:8;
    if(t>=delay && (t-delay)%5==0) {
        const int i=liveIndex(f->action.shooters,0);
        if(i>=0) {
            f->action.shooters&=~(1u<<i);
            if(f->actors[i]->meter)launch(f->actors[i],f->action.name);
        }
    }
    const int duration=f->action.name==Dive?46:
        f->action.name==Sphere?90:f->action.name==Ray?75:
        f->action.name==Evade?120:50;
    if(t<duration || f->action.shooters)return;
    for(auto* a:f->actors)if(a && a->meter && a->frame)return;
    battleEngine_restoreCameraAfterEnemyAttack();
    if(f->slots[0]==trio.slot) {
        f->safe=15;
        battleEngine_FlagQuadrantBitForSafety(15);
    }
    battleEngine_FlagQuadrantBitForAttack(0);
    e->m188_flags.m100_attackAnimationFinished=1;
    silence(f);
    f->m20=0;
    f->m28_state=3;
}
void tick(Formation* f) {
    auto* e=engine();
    ++e->m3B2_numBattleFormationRunning;
    ++f->age;
    formationUpdatePosition(&f->m2C_posBlock,&e->mC_battleCenter);
    if (f->failed) {
        // Leave through the engine's non-award exit on allocation failure.
        e->m188_flags.m4=1;
        return;
    }
    if (!f->alive) {
        silence(f);
        e->m3CC->m8=0;
        e->m3CC->m0=e->m3CC->m2=e->m3CC->m4=0;
        if (++f->m26_counter2>75) f->getTask()->markFinished();
        return;
    }
    const int q=e->m22C_dragonCurrentQuadrant&3;
    if(q!=f->lastQuadrant) {
        f->lastQuadrant=q;
        for(auto* a:f->actors)if(a && a->meter)
            lagi::platform::logging::writef("[A7Targets] actor=%d q=%d factor=%d y=%d\n",
                a->number,q,int(a->targets.hitboxValues[q]),a->position.m4_Y.asS32());
        auditFormationPose(f, "quadrant");
    }
    auto* clock=e->m3CC;
    // Native intro writes the interval and zeroes the clock after the
    // message. Do not charge the next attack inside our own camera/shift.
    if(f->m28_state!=3) {
        clock->m0=clock->m8=0;
        clock->m2=0;
    } else {
        clock->m2=f->interval;
    }
    switch (f->m28_state) {
    case 0:
        if (battleEngine_isBattleIntroFinished()) {
            battleEngine_SetBattleMode(eBattleModes::m7);
            battleEngine_setupAttackCamera(&f->m2C_posBlock.m0_position,0x50000,0);
            f->m28_state=1;
        }
        break;
    case 1:
        if (e->m188_flags.m2000) {
            f->loop=f->slots[0]==swarm.slot?0x6c:f->slots[0]==wing.slot?0x69:0;
            if(f->loop)playPCM(f,f->loop);
            lagi::platform::logging::writef("[A7Intro] label=%d sound=%d\n",f->intro,f->loop);
            battleEngine_displayAttackName(f->intro,f->loop?90:60,0);
            battleEngine_restoreCameraAfterEnemyAttack();
            f->m28_state=2;
        }
        break;
    case 2:
        if (++f->m20>(f->loop?90:60)) {
            silence(f);
            f->m20=0;
            e->m188_flags.m100_attackAnimationFinished=1;
            f->m28_state=3;
        }
        break;
    case 3:
        if (!battleEngine_isPlayerTurnActive() && e->m3CC->m8==1) {
            e->m3CC->m8=0;
            e->m3CC->m0=0;
            prepare(f,q);
            if(f->action.name==lagi::a7::Wait) {
                lagi::platform::logging::writef("[A7Clock] front hold=%u\n",f->skimmers.front);
                break;
            }
            if(f->action.shift) {
                battleEngine_initiateEnemyMoveDragon(f->action.shift,f->slots[0]==tower.slot?24:30);
                f->m28_state=6;
                break;
            }
            battleEngine_PlayAttackCamera(1);
            if(f->action.shooters)battleEngine_FlagQuadrantBitForAttack(1<<q);
            f->m28_state=4;
        }
        break;
    case 4:
        if(e->m188_flags.m2000) {
            if(f->action.name>=0)battleEngine_displayAttackName(f->action.name,30,0);
            lagi::platform::logging::writef("[A7Combat] turn npc=%d quadrant=%d\n",f->slots[0],q);
            auditFormationPose(f, "turn");
            f->m28_state=5;
        }
        break;
    case 5:
        sequence(f);
        break;
    case 6:
        if(!e->m188_flags.m400000) {
            f->action.shift=0;
            f->m28_state=3;
        }
        break;
    }
}
}

void lagiA7Formation(s_workAreaCopy* parent,unsigned factory) {
    static const Formation::TypedTaskDefinition def{nullptr,tick,nullptr,finish};
    auto* f=createSubTaskWithCopy<Formation>(parent,&def);
    if (!f) return;
    Group g=swarm;
    const bool mixed=factory==0x0605b566;
    switch(factory) {
    case 0x06057a2a: g=tower; f->safe=4; f->danger=11; f->interval=33; break;
    case 0x060587ac: f->safe=4; f->danger=1; f->interval=45; break;
    case 0x06059d14: g=wing; f->safe=4; f->danger=1; f->interval=102; break;
    case 0x0605b566: g.positions=0x060aaa24; g.count=4; f->safe=5; f->interval=120; break;
    case 0x06054250: g=trio; g.positions+=36*2; f->safe=15; f->interval=45; break;
    }
    f->factory=factory;
    auto& pose=f->m2C_posBlock;
    pose.m30_target.m4_Y=pose.m60_currentInterp.m4_Y=lagi::a7::centerLift(factory);
    formationUpdatePosition(&pose,&engine()->mC_battleCenter);
    f->slots[0]=g.slot;
    allocateNPC(f,g.slot);
    if (mixed) {f->slots[1]=wing.slot;allocateNPC(f,wing.slot);}
    battleEngine_UpdateSub1Sub0(0);
    auto name=gCommonFile->getSaturnPtr(0x0020179c+8*g.type);
    const int label=mixed?24:g.slot==16?0:g.slot==18?7:g.slot==12?11:14;
    f->intro=mixed?18:label+1;
    displayFormationName(label,readSaturnS8(name+3),readSaturnS8(name+2));
    int leader=g.slot==18 && (randomNumber()&1)==0 ? 3 : 0;
    for (int i=0;i<g.count;++i) {
        const int variant=!mixed && (g.slot==16 || g.slot==18) && i==leader;
        if (!spawn(f,g,i,variant,i)) f->failed=true;
        if (mixed) {
            Group extra=wing;
            extra.positions=0x060aaa84;
            if (!spawn(f,extra,i,2,i+4)) f->failed=true;
        }
    }
    battleEngine_FlagQuadrantBitForSafety(f->safe);
    battleEngine_FlagQuadrantBitForDanger(f->danger);
    engine()->m3CC->m2=0;
    lagi::platform::logging::writef("[A7Combat] factory=%08X alive=%d failed=%d\n",factory,f->alive,int(f->failed));
}
