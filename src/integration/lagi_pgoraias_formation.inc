#include "lagi/garil_pgoraias_data.h"
#include "lagi/garil_pgoraias_controller.h"
#include "lagi/garil_pgoraias_attack_data.h"
#include "lagi/garil_pgoraias_actor.h"
#include "lagi/garil_pgoraias_turn.h"
#include "lagi/native_task_disposal.h"
#include "mainMenuDebugTasks.h"
#include "battle/battleDebug.h"

s32 createBattleIntroTaskSub1();
void battleEngine_PlayAttackCamera(int);
void battleEngine_displayAttackName(int,int,int);

namespace {
struct LagiPgoraiasFormation : s_workAreaTemplateWithCopy<LagiPgoraiasFormation> {
    using Link=LagiPgoraiasActorLink;
    using Member=lagi::PgoraiasTurnMember;
    std::array<Link,6> actors{};
    npcFileDeleter* resources{};
    bool failed{},failureLogged{};
    lagi::PgoraiasCompletion completion{};
    std::uint8_t orientation{2};
    std::uint8_t mode=0,loadPhase=0;
    std::int16_t loadDelay{};
    lagi::PgoraiasFormationData data{};
    std::array<lagi::PgoraiasAttackRow,2> attackRows{};
    lagi::PgoraiasAttackSelectionState attackSelection{};
    std::uint16_t turnInterval{};
    std::uint32_t selectedAttack{};
    unsigned maxSelected{},maxActive{};
    lagi::PgoraiasTurn turn{};
    std::array<Member,6> members{};

    void abortActors() {
        if(resources) {
            resources->getTask()->markFinished();
            resources=nullptr;
        }
    }
    void holdFailed(s_battleEngine& engine) {
        // Host-only error containment, not an authored victory or flee.
        // Keep the running count published; engine's zero-count path
        // creates a result screen. Do not fabricate HP loss or story bits.
        if(!failureLogged) {
            PDS_Log("[GarilPgoraias] initialization/runtime failure mode=%u loadPhase=%u; holding encounter without victory\n",
                unsigned(mode),unsigned(loadPhase));
            failureLogged=true;
        }
        if(engine.m188_flags.m80 && int(engine.m38C_battleMode)>6)
            engine.m188_flags.m100_attackAnimationFinished=1;
        if(engine.m3CC) {
            engine.m3CC->m8=0;
            engine.m3CC->m0=0;
        }
        abortActors();
    }
    void updateCompletion(s_battleEngine& engine) {
        // 0607FC38 returns directly from controller Update. No ordinary
        // quadrant/turn dispatch once mode 3 has been entered.
        const auto events=lagi::pgoraiasCompletionStep(completion,
            bool(engine.m188_flags.m80),unsigned(engine.m38C_battleMode),
            unsigned(gBattleManager->m4_previousBattleOverlayId),
            unsigned(engine.m3B0_subBattleId));
        if(events.releaseAttack)engine.m188_flags.m100_attackAnimationFinished=1;
        if(events.clearRunningCount)engine.m3B2_numBattleFormationRunning=0;
        // Leave the NPC resource as our scheduled child. Parent retirement
        // cascades to actors/debris before the owner releases its bundle.
        if(events.finish) {
            PDS_Log("[GarilPgoraias] formation completion count=%d\n",int(completion.remaining));
            getTask()->markFinished();
        }
    }
    static std::uint8_t byte(std::uint32_t ea) {
        return readSaturnU8(g_BTL_A5->getSaturnPtr(ea));
    }
    static std::uint16_t word(std::uint32_t ea) {
        return readSaturnU16(g_BTL_A5->getSaturnPtr(ea));
    }
    static std::uint32_t lng(std::uint32_t ea) {
        return readSaturnU32(g_BTL_A5->getSaturnPtr(ea));
    }

    bool loadResources() {
        // Reject an existing resource owner before borrowing actor/mailbox
        // storage. This dedicated-slot assumption is still to be validated.
        if(data.npcSlot>=dramAllocatorEnd.size() ||
           dramAllocatorEnd[data.npcSlot].m8_refcount ||
           dramAllocatorEnd[data.npcSlot].mC_fileBundle)return false;
        resources=allocateNPC(this,data.npcSlot);
        return resources!=nullptr;
    }
    bool spawnActors(s_battleEngine& engine) {
        if(!resources || !resources->m0_fileBundle ||
           !resources->m4_vd1Allocation || !engine.m3CC)return false;
        // Verify capacity before any actor registers hotpoints. The authored
        // 060AD864 ten-bone table contains six points (4,0,0,1,0,1,...).
        // Azel's initTargetable silently declines registration if its 128
        // slots are full; partial registration must not become a live fight.
        auto* bundle=resources->m0_fileBundle;
        auto* hierarchy=bundle->getModelHierarchy(data.hierarchy);
        if(!hierarchy || hierarchy->countNumberOfBones()!=10 ||
           !bundle->getStaticPose(data.pose,10) ||
           !bundle->getAnimation(0x40))return false;
        unsigned points=0;
        for(unsigned bone=0;bone<10;++bone) {
            const auto count=lng(data.hotpoints+8*bone+4);
            const unsigned expected=bone==0?4u:(bone==3||bone==5?1u:0u);
            if(count!=expected)return false;
            points+=count;
        }
        unsigned freeTargets=0;
        for(const auto& entry:engine.m49C_enemies)
            if(entry.m0_isActive==-1)++freeTargets;
        if(freeTargets<points*data.count ||
           unsigned(engine.m498_numEnemies)+points*data.count>engine.m49C_enemies.size())
            return false;
        for(unsigned i=0;i<data.count;++i)
            if(!lagiCreatePgoraiasActor(this,resources,actors[i],i,
                data.positions[i],s32(u32(orientation)<<26)))return false;
        displayFormationName(data.formationName,data.nameMode,data.nameDuration);
        engine.m3CC->m2=static_cast<s16>(turnInterval);
        mode=1;
        PDS_Log("[GarilPgoraias] spawn count=%u slot=%u targetables=%u interval=%u\n",
            unsigned(data.count),unsigned(data.npcSlot),points*data.count,unsigned(turnInterval));
        return true;
    }
    bool initialize() {
        if(!g_BTL_A5 || !lagi::readPgoraiasFormation(data,byte,word,lng))return false;
        // Only this one group, no beam counterattack or alternative position
        // table. No speculative rotation of the group: all four attack
        // descriptors have zero formation-position and facing-change bits.
        if(byte(0x060ADF14)!=2 || byte(data.actorDescriptor+2)!=0 ||
           lng(data.actorDescriptor+0x20) || lng(data.actorDescriptor+0x24) ||
           lng(data.motionDescriptor+4) || byte(0x060ADF1C)!=0xff ||
           lng(0x060ADF18))return false; // completion callback must be null
        orientation=byte(0x060ADF14);
        for(unsigned i=0;i<attackRows.size();++i)
            attackRows[i]=lagi::readPgoraiasAttackRow(data.attackTable,i,byte,word,lng);
        if(attackRows[0].initCallback!=0x06058b68 ||
           attackRows[1].initCallback!=0x06058b68 ||
           attackRows[0].turnInterval!=120 ||
           attackRows[1].turnInterval!=30)return false;
        turnInterval=attackRows[0].turnInterval;
        auto* engine=gBattleManager->m10_battleOverlay->m4_battleEngine;
        // 0607E972: ordinary intro or kind 8 creates actors immediately.
        // Other intro types defer resource allocation to mode 0.
        if(createBattleIntroTaskSub1()!=0 && engine->m230!=8)return true;
        return loadResources() && spawnActors(*engine);
    }
    bool updateLoading(s_battleEngine& engine) {
        // 060805CC/060806BE: allocate first, then signed byte 90-frame
        // delay and file-loader gate. No liveness test during mode zero.
        if(!loadPhase) {
            if(!loadResources())return false;
            loadDelay=90;loadPhase=1;
            return true;
        }
        if(loadDelay>=0 && --loadDelay>=0)return true;
        if(fileInfoStruct.m2C_allocatedHead)return true;
        return spawnActors(engine);
    }
    bool updateIdle(s_battleEngine& engine) {
        // 0607EDD8: no special/beam attack for Pgoraias. Azel's existing
        // engine timer owns cadence; the formation consumes a ready turn
        // only when flag 80 is clear, even for the non-firing descriptor.
        if(!engine.m3CC)return false;
        if(!engine.m3CC->m8 || engine.m188_flags.m80)return true;
        engine.m3CC->m8=0;
        engine.m3CC->m0=0;
        auto selection=lagi::selectPgoraiasAttack(attackSelection,attackRows,
            orientation,engine.m22C_dragonCurrentQuadrant,byte);
        if(selection.rowChanged) {
            turnInterval=selection.nextInterval;
            engine.m3CC->m2=static_cast<s16>(turnInterval);
        }
        for(auto& actor:actors) {
            actor.row=attackSelection.row;
            actor.orientation=orientation;
        }
        selectedAttack=selection.descriptor;
        if(!selectedAttack)return true;
        const auto type=byte(selectedAttack+8),flags=byte(selectedAttack+9);
        if(type==0) {
            // 0607EEB0..0607EEE6: this is NOT a no-op. Flag 18
            // selects forced dragon move 3, agility 3C (0607F3D4).
            if(flags!=0x18)return false;
            battleEngine_initiateEnemyMoveDragon(3,0x3c);
            return true;
        }
        if(type!=3 || flags!=0)return false;
        lagi::PgoraiasAttackCommand command;
        if(!lagi::readPgoraiasAttackCommand(selectedAttack,byte,word,lng,command))return false;
        if(word(command.body)!=0)return false;
        maxSelected=byte(command.body+2);maxActive=byte(command.body+3);
        if(maxSelected!=8 || maxActive!=2)return false;
        // 0607ECDA: authored camera list terminated by 0E. Consume
        // exactly one RNG word, then respect the existing debug override.
        const auto list=lng(selectedAttack+4);
        if(list!=0x060ADDDF && list!=0x060ADDE2)return false;
        if(byte(list+2)!=0x0e)return false;
        unsigned index=performModulo2(2,randomNumber());
        auto* debug=gBattleManager->m10_battleOverlay->m10_inBattleDebug;
        if(debug && debug->mFlags[0x1b]) {
            index=static_cast<unsigned>(debug->mFlags[0x1c]);
            if(index>=2)return false;
        }
        battleEngine_PlayAttackCamera(byte(list+index));
        const auto name=byte(selectedAttack+0xa);
        if(name!=0xff)battleEngine_displayAttackName(name,0x1e,0);
        // Prepare actor slots without issuing commands before flag 2000.
        turn={};members.fill(Member::Unavailable);
        for(auto& actor:actors)
            if(actor.state==Link::State::Ready && !actor.defeatPending)
                actor.attackState=Link::AttackState::Idle;
        mode=2;
        return true;
    }
    bool updateCombat(s_battleEngine& engine) {
        for(unsigned i=0;i<actors.size();++i) {
            const auto& a=actors[i];
            if(a.state==Link::State::Failed || a.state==Link::State::Retired ||
               a.attackState==Link::AttackState::Failed)
                members[i]=Member::Failed;
            else if(a.state!=Link::State::Ready)
                members[i]=Member::Unavailable;
            else if(members[i]==Member::Active) {
                // Native slot bit 10 remains set through the lethal hit
                // frame; death mode 6 clears it on its following update.
                // Do not refill this active slot from the earlier bit-8
                // defeat notification alone.
                if(a.attackState==Link::AttackState::Complete)
                    members[i]=Member::Done;
            }
            else if(a.defeatPending)
                members[i]=Member::Unavailable;
            else if(turn.phase==1)members[i]=Member::Eligible;
        }
        const auto event=lagi::stepPgoraiasTurn(turn,members,
            bool(engine.m188_flags.m2000),maxSelected,maxActive);
        if(event.failed)return false;
        for(unsigned i=0;i<actors.size();++i)
            if(event.requestMask&(1u<<i)) {
                actors[i].attackDescriptor=selectedAttack;
                actors[i].attackState=Link::AttackState::Requested;
            }
        if(event.releaseAttack)engine.m188_flags.m100_attackAnimationFinished=1;
        if(event.idle){mode=1;selectedAttack=0;}
        return true;
    }
    static void Update(LagiPgoraiasFormation* self) {
        auto* engine=gBattleManager->m10_battleOverlay->m4_battleEngine;
        const auto count=(unsigned(std::uint8_t(engine->m3B2_numBattleFormationRunning))+1)&255u;
        engine->m3B2_numBattleFormationRunning=std::int8_t(
            count<128?int(count):int(count)-256);
        for(const auto& actor:self->actors)
            if(actor.state==Link::State::Failed || actor.state==Link::State::Retired)
                self->failed=true;
        if(self->failed){self->holdFailed(*engine);return;}
        if(self->mode==0) {
            self->failed=!self->updateLoading(*engine);
            if(self->failed)self->holdFailed(*engine);
            return;
        }
        if(self->mode==3) {
            self->updateCompletion(*engine);
            return;
        }
        using G=lagi::PgoraiasGroupState;
        const auto group=lagi::pgoraiasGroupState(self->actors);
        if(group==G::Failed) {
            self->failed=true;
            self->holdFailed(*engine);
            return;
        }
        if(group==G::Waiting)return;
        if(group==G::Defeated) {
            lagi::pgoraiasGroupActive(self->completion,false);
            self->mode=3;
            self->updateCompletion(*engine);
            return;
        }
        const auto battleMode=int(engine->m38C_battleMode);
        if(!engine->m188_flags.m80 || battleMode<7 || battleMode>11) {
            battleEngine_FlagQuadrantBitForSafety(0);
            battleEngine_FlagQuadrantBitForDanger(0);
            const auto masks=lagi::pgoraiasQuadrantStatus(self->orientation,
                self->attackRows[self->attackSelection.row].quadrantStatus,true);
            battleEngine_FlagQuadrantBitForSafety(masks.safe);
            battleEngine_FlagQuadrantBitForDanger(masks.danger);
        }
        self->failed=!(self->mode==1?self->updateIdle(*engine):
            self->updateCombat(*engine));
        if(self->failed){self->holdFailed(*engine);return;}
        // 060800C6..060800EE consumes the previous actor heartbeat once.
        for(auto& actor:self->actors)actor.alive=false;
    }
    static TypedTaskDefinition* getTypedTaskDefinition() {
        static TypedTaskDefinition definition={nullptr,&Update,nullptr,nullptr};
        return &definition;
    }
};
}

s_workAreaCopy* lagiCreatePgoraiasFormation(s_workAreaCopy* owner,
    std::int32_t argument) {
    if(!owner || argument!=15)return nullptr;
    auto* formation=createSubTaskWithCopy<LagiPgoraiasFormation>(owner);
    if(!formation)return nullptr;
    lagi::tasks::register_work_area_disposer(formation,
        [](void* p){delete static_cast<LagiPgoraiasFormation*>(p);});
    formation->failed=!formation->initialize();
    if(formation->failed)formation->abortActors();
    return formation;
}
