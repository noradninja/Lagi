#include "lagi/garil_multi_controller.h"
#include "lagi/lagi_point_light.h"
#include "battle/battleIntro.h"
#include "battle/battleFormationIntroEffect.h"

void battleEngine_displayAttackName(int textIndex,int duration,int param3);
extern std::array<std::uint8_t,0x104> battleResults;

namespace {
struct LagiGarilMultiFormation : s_workAreaTemplateWithCopy<LagiGarilMultiFormation> {
    LagiGarilMultiMemberLink lead{};
    std::array<LagiGarilMultiMemberLink,10> members{};
    u16 sharedFlags{};
    s16 completionTimer=0x5A;
    u8* paletteFade{};
    bool variant{};
    u8 mode{},phase{};
    sFormationIntroEffectTask* entryDialogue{};
    u8 attackCount{},turnShots{};
    bool replacementNegativeZ{};
    LagiGarilMultiMemberLink* lastReplacement{};

    bool initialize(s32 argument) {
        if (!allocateNPC(this,0xA) || !allocateNPC(this,2))
            return false;
        // 060585E8 inverts the descriptor argument for both actor factories.
        variant=argument==0;
        if (variant) {
            paletteFade=lagiCreateGarilMultiPalette();
            if (!paletteFade)
                return false;
        }
        if (!lagiCreateGarilMultiLead(this,lead,variant))
            return false;
        for (unsigned index=0;index<members.size();++index)
            if (!lagiCreateGarilMultiMember(this,members[index],sharedFlags,index,variant))
                return false;
        displayFormationName(0x18,1,9);
        auto* intro=gBattleManager->m10_battleOverlay->m4_battleEngine->m3CC;
        intro->m2=0x78;
        intro->m0=static_cast<s16>(intro->m2*10/100);
        // 060586F4 reads story bit 88 and the count byte of battle record 20.
        if (!mainGameState.getBit(88) && battleResults[2*20]==0)
            mode=5;
        PDS_Log("[GarilMulti] argument=%d members=%u palette=%u entryMode=%u\n",
            int(argument),unsigned(members.size()),unsigned(paletteFade!=nullptr),unsigned(mode));
        return true;
    }

    void fadePalette() {
        if (paletteFade) {
            *paletteFade=1;
            paletteFade=nullptr;
        }
    }

    // 06057664. A finished actor advertises bit 40 before the task retires.
    void stepCompletion() {
        u16 completed=0;
        for (unsigned index=0;index<members.size();++index)
            if (members[index].flags&0x40u)
                completed|=static_cast<u16>(1u<<index);
        const auto result=lagi::garilMultiCompletionStep(
            completionTimer,(lead.flags&0x40u)!=0,completed,paletteFade!=nullptr);
        completionTimer=result.remaining;
        if (result.signalPalette)
            fadePalette();
        if (result.finished)
            getTask()->markFinished();
    }

    // 06057E28 and 060580CA share camera release. The projectile
    // has a separate final controller phase before returning to idle.
    void stepLeadAttack(s_battleEngine& engine,u32 command,int name,bool extraPhase) {
        if (phase==0) {
            engine.m3CC->m8=0;
            engine.m3CC->m0=0;
            lead.flags|=command;
            battleEngine_displayAttackName(name,30,0);
            ++phase;
        } else if (phase==1) {
            if (lead.flags&command)
                return;
            engine.m188_flags.m100_attackAnimationFinished=1;
            battleEngine_restoreCameraAfterEnemyAttack();
            if (extraPhase) {
                ++phase;
                return;
            }
            mode=phase=0;
        } else if (phase==2 && extraPhase) {
            mode=phase=0;
        }
    }

    void beginFormationCamera(s_battleEngine& engine,const sVec3_FP& focus) {
        engine.m3E8=gBattleManager->m10_battleOverlay->m18_dragon->m8_position;
        engine.m3F4_cameraPositionWhileShooting=focus;
        battleEngine_setDesiredCameraPositionPointer(&engine.m3F4_cameraPositionWhileShooting);
        battleEngine_setCurrentCameraPositionPointer(&engine.m3E8);
        battleEngine_enableAttackCamera();
    }

    // 06058156 waits on command bit 4 only for members whose defeat bit is clear.
    void stepMemberAttack(s_battleEngine& engine) {
        switch (phase) {
        case 0:
            battleEngine_displayAttackName(0x15,30,0);
            beginFormationCamera(engine,engine.mC_battleCenter);
            engine.m1E0_quadrantBitStatus|=
                static_cast<u16>(0x100u<<(engine.m22C_dragonCurrentQuadrant&3));
            ++phase;
            break;
        case 1:
            for (const auto& member:members)
                if ((member.flags&6u)==4u)
                    return;
            engine.m188_flags.m100_attackAnimationFinished=1;
            battleEngine_restoreCameraAfterEnemyAttack();
            ++phase;
            break;
        case 2:
            mode=phase=0;
            break;
        }
    }
    void stepReplacement(s_battleEngine& engine) {
        switch (phase) {
        case 0:
            lead.flags|=0x10u;
            battleEngine_displayAttackName(0x14,30,0);
            beginFormationCamera(engine,multiWriteVec(lead.world));
            ++phase;
            break;
        case 1:
            if (lead.flags&0x800u) {
                lead.flags&=~0x800u;
                ++phase;
            }
            break;
        case 2: {
            lastReplacement=nullptr;
            unsigned replaced=0;
            for (unsigned index=0;index<members.size() && replaced<3;++index) {
                auto& member=members[index];
                if ((member.flags&0x40u) && lagiRespawnGarilMultiMember(
                        this,member,sharedFlags,index,variant,replacementNegativeZ)) {
                    lastReplacement=&member;
                    ++replaced;
                }
            }
            ++phase;
            break;
        }
        case 3:
            if (lastReplacement)
                engine.m3F4_cameraPositionWhileShooting=multiWriteVec(lastReplacement->world);
            if (!(lead.flags&0x10u)) {
                engine.m188_flags.m100_attackAnimationFinished=1;
                battleEngine_restoreCameraAfterEnemyAttack();
                ++phase;
            }
            break;
        case 4:
            mode=phase=0;
            break;
        }
    }
    void requestAttack(u8 nextMode) {
        battleEngine_SetBattleMode(eBattleModes::m9);
        mode=nextMode;
        phase=0;
    }

    // 06057748 takes priority over the reinforcement check at 06057C48.
    bool selectTurnShot(s_battleEngine& engine) {
        if ((lead.flags&2u) || attackCount<5)
            return false;
        engine.m3CC->m2=60;
        const unsigned relative=(engine.m22C_dragonCurrentQuadrant+4u-
            ((lead.flags>>16)&3u))&3u;
        switch (relative) {
        case 1: lead.flags|=0x2000u; break;
        case 2: lead.flags|=(randomNumber()&1)?0x2000u:0x4000u; break;
        case 3: lead.flags|=0x4000u; break;
        }
        requestAttack(3);
        if (++turnShots>=4) {
            engine.m3CC->m2=120;
            attackCount=turnShots=0;
        }
        return true;
    }

    bool selectReinforcements() {
        if (lead.flags&2u)
            return false;
        unsigned defeated=0;
        for (const auto& member:members)
            if (member.flags&0x40u)
                ++defeated;
        if (defeated!=members.size() && (attackCount!=2 || !defeated))
            return false;
        requestAttack(1);
        return true;
    }
    bool selectMemberAttack(s_battleEngine& engine) {
        const unsigned quadrant=engine.m22C_dragonCurrentQuadrant;
        if ((replacementNegativeZ && quadrant==2u) ||
            (!replacementNegativeZ && quadrant==0u)) {
            replacementNegativeZ=quadrant==0u;
            bool anyLiving=false;
            for (auto& member:members) {
                if (member.flags&2u)
                    continue;
                anyLiving=true;
                if (replacementNegativeZ)
                    member.flags|=0x4000u;
                else
                    member.flags&=~0x4000u;
            }
            return anyLiving;
        }

        // 06057BAC rejects all distances greater than or equal to the current
        // first choice. The other two slots retain earlier record minima.
        const auto dragon=multiReadVec(gBattleManager->m10_battleOverlay->m18_dragon->m8_position);
        std::array<LagiGarilMultiMemberLink*,3> selected{};
        u32 nearest=0;
        for (auto& member:members) {
            if (member.flags&2u)
                continue;
            sVec3_FP delta;
            for (unsigned axis=0;axis<3;++axis)
                delta[axis]=lagi::formationSubtract(dragon[axis],member.world[axis]);
            const auto distance=lagi::native_point_integer_sqrt(
                static_cast<u32>(MTH_Product3d_FP(delta,delta).asS32()));
            if (!distance || (selected[0] && distance>=nearest))
                continue;
            nearest=distance;
            selected={&member,selected[0],selected[1]};
        }
        if (!selected[0])
            return false;
        for (auto* member:selected)
            if (member)
                member->flags|=4u;
        requestAttack(4);
        return true;
    }

    void publishQuadrants(s_battleEngine& engine) const {
        bool memberLacksDefeatFlag=false;
        for (const auto& member:members)
            memberLacksDefeatFlag|=(member.flags&2u)==0;
        engine.m1E0_quadrantBitStatus=lagi::garilMultiQuadrantStatus(
            engine.m1E0_quadrantBitStatus,lead.flags,memberLacksDefeatFlag,replacementNegativeZ);
    }
    void stepIdleDefeatAndReaction(s_battleEngine& engine) {
        // 06057D22: the lead's destruction signal commands every member
        // to enter its authored defeat sequence.
        if (lead.flags&0x400u)
            for (auto& member:members)
                member.flags|=2u;
        stepCompletion();
        if (engine.m188_flags.m20_battleIntroRunning)
            return;
        const auto reaction=lagi::garilMultiReaction(lead.flags,engine.m22C_dragonCurrentQuadrant);
        lead.flags=reaction.leadFlags;
        if (reaction.nextMode) {
            requestAttack(reaction.nextMode);
            return;
        }
        if (engine.m188_flags.m80 || !engine.m3CC->m8)
            return;
        engine.m3CC->m8=0;
        engine.m3CC->m0=0;
        if (selectTurnShot(engine))
            return;
        if (selectReinforcements() || selectMemberAttack(engine))
            ++attackCount;
    }
    // 060582D0 replaces the engine's entry task with the two authored
    // battle speech rows. Azel owns subtitle, PCM, and skip handling.
    void stepScriptedEntry(s_battleEngine& engine) {
        switch (phase) {
        case 0:
            if (!engine.m3D0)
                return;
            engine.m3D0->getTask()->markFinished();
            battleEngine_restoreCameraAfterEnemyAttack();
            engine.m3D0=nullptr;
            battleEngine_SetBattleMode(eBattleModes::m7);
            engine.m188_flags.m100000=1;
            phase=1;
            break;
        case 1:
            if (engine.m188_flags.m2000)
                phase=2;
            break;
        case 2:
            entryDialogue=createSubTaskWithArg<sFormationIntroEffectTask>(
                this,g_BTL_A5->getSaturnPtr(0x060AD71C));
            phase=3;
            break;
        case 3:
            // Match against live scheduler nodes. A task can already have
            // been removed by the time the formation next updates.
            for (auto* child=getTask()->m4_pSubTask;child;child=child->m0_pNextTask)
                if (child->getWorkArea()==entryDialogue && !child->isFinished())
                    return;
            entryDialogue=nullptr;
            phase=4;
            break;
        case 4:
            engine.m188_flags.m100_attackAnimationFinished=1;
            mode=phase=0;
            break;
        }
    }
    static void update(LagiGarilMultiFormation* self) {
        auto* engine=gBattleManager->m10_battleOverlay->m4_battleEngine;
        ++engine->m3B2_numBattleFormationRunning;
        self->publishQuadrants(*engine);
        switch (self->mode) {
        case 0: self->stepIdleDefeatAndReaction(*engine); break;
        case 1: self->stepReplacement(*engine); break;
        case 2: self->stepLeadAttack(*engine,8u,0x13,false); break;
        case 3: self->stepLeadAttack(*engine,4u,0x12,true); break;
        case 4: self->stepMemberAttack(*engine); break;
        case 5: self->stepScriptedEntry(*engine); break;
        }
    }
    static void retire(LagiGarilMultiFormation* self) { self->fadePalette(); }

    static TypedTaskDefinition* getTypedTaskDefinition() {
        static TypedTaskDefinition definition{nullptr,&update,nullptr,&retire};
        return &definition;
    }
};
}

// Native BTL_A5 dispatch at 060585E8.
s_workAreaCopy* lagiCreateGarilMultiFormation(s_workAreaCopy* owner,s32 argument) {
    if (!owner || !g_BTL_A5)
        return nullptr;
    auto* formation=createSubTaskWithCopy<LagiGarilMultiFormation>(owner);
    if (!formation)
        return nullptr;
    lagi::tasks::register_work_area_disposer(formation,
        [](void* p){delete static_cast<LagiGarilMultiFormation*>(p);});
    if (!formation->initialize(argument)) {
        formation->fadePalette();
        formation->getTask()->markFinished();
        return nullptr;
    }
    return formation;
}
