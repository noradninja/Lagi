#include "lagi/lagi_azel_upstream_prelude.h"
#include "lagi/native_battle_models.h"
#include "lagi/a7_encounters.h"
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
#include "mainMenuDebugTasks.h"

void battleEngine_UpdateSub1Sub0(s32);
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
    unsigned next=0;
    u32 factory=0;
    int age=0;
    int diveIndex=-1;
    bool diving=false;
    int slots[2]{};
    int safe=0, danger=0;
    int interval=0;
    bool failed=false;
};
struct Actor : s_workAreaTemplateWithCopy<Actor> {
    Formation* formation=nullptr;
    sVec3_FP local{}, position{}, rotation{};
    sEnemyLifeMeterTask* meter=nullptr;
    s16 health=0, pending=0, light=0;
    u32 flags=0;
    int slot=0, power=0, frame=0, index=0;
    int depth=0, number=0;
    sLaserData laser{};
    sHomingLaserTrailData trail{};
    sVec3_FP head{}, aim{};
    u8 count=0;
    std::vector<s_3dModel> models;
    LagiBattleModelTargetState targets{};
};

auto* engine() { return gBattleManager->m10_battleOverlay->m4_battleEngine; }

void draw(Actor* a) {
    if (!a->meter) return;
    if (a->frame && a->slot!=12) sHomingLaserTask_DrawSub1(&a->trail);
    if (a->flags & 0x800000) setupConditionalLightColor(a->light);
    pushCurrentMatrix();
    translateCurrentMatrix(&a->position);
    rotateCurrentMatrixYXZ(&a->rotation);
    for (auto& model:a->models) {
        model.m18_drawFunction(&model);
        int i=0;
        for (auto& bone:model.m44_hotpointData)
            for (auto& point:bone)
                if (i<model.m52_targetableCount) model.m58_targetablePositions[i++]=point;
    }
    popMatrix();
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
// This first device pass uses a single volley with provisional timing.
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
    playSystemSoundEffect(0x67);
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
    if (++a->frame>(charge?32:16+a->trail.m4_numLaserNodes)) a->frame=0;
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
    createParticleEffect(owner,&spray,&pos,nullptr,nullptr,crossing?0x60000:0x18000,nullptr,0);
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
        lagiRetireBattleEnemyModelTargets(a,a->flags,a->models,nullptr);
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
    a->position=a->formation->m2C_posBlock.m0_position+a->local;
    if (a->slot==wing.slot && a->formation->factory==0x06059d14) {
        auto& f=*a->formation;
        const int old=a->depth;
        a->depth=lagi::a7::depth(old,f.diving && a->number==f.diveIndex);
        a->position.m4_Y+=fixedPoint::fromS32(a->depth);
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
void finish(Formation* f) {
    for (int& slot:f->slots) if (slot) {decreaseNPCRefCount(slot);slot=0;}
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
        e->m3CC->m8=0;
        e->m3CC->m0=e->m3CC->m2=e->m3CC->m4=0;
        if (++f->m26_counter2>75) f->getTask()->markFinished();
        return;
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
            battleEngine_restoreCameraAfterEnemyAttack();
            f->m28_state=2;
        }
        break;
    case 2:
        if (++f->m20>60) {
            f->m20=0;
            e->m188_flags.m100_attackAnimationFinished=1;
            f->m28_state=3;
        }
        break;
    case 3:
        if (!battleEngine_isPlayerTurnActive() && e->m3CC->m8==1) {
            const int quadrant=e->m22C_dragonCurrentQuadrant & 3;
            const int bit=1<<quadrant;
            e->m3CC->m8=0;
            e->m3CC->m0=0;
            // OZL starts with all quadrants clear and repositions before a dive.
            if (f->slots[0]==trio.slot) {
                f->safe=15 ^ bit;
                battleEngine_FlagQuadrantBitForSafety(0);
                battleEngine_FlagQuadrantBitForSafety(f->safe);
                f->m2C_posBlock.m78_interpRate=0xa3d;
                for (auto* actor:f->actors)
                    if (actor) actor->local=readSaturnVec3(g_BTL_A7->getSaturnPtr(
                        trio.positions+36*quadrant+12*actor->index));
            } else if (f->safe & bit) break;
            battleEngine_PlayAttackCamera(1);
            battleEngine_FlagQuadrantBitForAttack(bit);
            f->m28_state=4;
        }
        break;
    case 4:
        if (e->m188_flags.m2000) {
            for (int i=0;i<8;++i) {
                auto* actor=f->actors[f->next++ & 7];
                if (!actor || !actor->meter) continue;
                fire(actor);
                lagi::platform::logging::writef("[A7Combat] turn npc=%d quadrant=%d\n",
                    actor->slot,int(e->m22C_dragonCurrentQuadrant));
                break;
            }
            f->m28_state=5;
        }
        break;
    case 5:
        if (++f->m20==36) battleEngine_restoreCameraAfterEnemyAttack();
        if (f->m20>50) {
            if (f->slots[0]==trio.slot) {
                f->safe=15;
                battleEngine_FlagQuadrantBitForSafety(15);
            }
            battleEngine_FlagQuadrantBitForAttack(0);
            e->m188_flags.m100_attackAnimationFinished=1;
            f->m20=0;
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
    displayFormationName(g.slot,readSaturnS8(name+3),readSaturnS8(name+2));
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
    engine()->m3CC->m2=f->interval;
    lagi::platform::logging::writef("[A7Combat] factory=%08X alive=%d failed=%d\n",factory,f->alive,int(f->failed));
}
