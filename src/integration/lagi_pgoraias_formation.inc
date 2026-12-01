#include "lagi/garil_pgoraias_data.h"
#include "lagi/garil_pgoraias_controller.h"
#include "lagi/garil_pgoraias_attack_data.h"
#include "lagi/garil_pgoraias_actor.h"
#include "lagi/native_task_disposal.h"
#include "mainMenuDebugTasks.h"

namespace {
struct LagiPgoraiasFormation : s_workAreaTemplateWithCopy<LagiPgoraiasFormation> {
    std::array<LagiPgoraiasActorLink,6> actors{};
    npcFileDeleter* resources{};
    bool failed{};
    std::uint8_t orientation{2};
    std::array<lagi::PgoraiasAttackRow,2> attackRows{};
    lagi::PgoraiasAttackSelectionState attackSelection{};
    std::uint16_t turnInterval{};

    void abortActors() {
        // All actor and debris tasks belong to our NPC resource child.
        // Mark the owner finished; the scheduler deletes children before
        // the owner releases its bundle. Never free the bundle directly
        // or claim a victory on an initialization/runtime failure.
        if(resources) {
            resources->getTask()->markFinished();
            resources=nullptr;
        }
    }

    bool initialize() {
        if(!g_BTL_A5)return false;
        const auto byte=[](std::uint32_t ea){
            return readSaturnU8(g_BTL_A5->getSaturnPtr(ea));};
        const auto word=[](std::uint32_t ea){
            return readSaturnU16(g_BTL_A5->getSaturnPtr(ea));};
        const auto longword=[](std::uint32_t ea){
            return readSaturnU32(g_BTL_A5->getSaturnPtr(ea));};
        lagi::PgoraiasFormationData data;
        if(!lagi::readPgoraiasFormation(data,byte,word,longword))return false;
        for(unsigned i=0;i<attackRows.size();++i)
            attackRows[i]=lagi::readPgoraiasAttackRow(
                data.attackTable,i,byte,word,longword);
        if(attackRows[0].initCallback!=0x06058b68 ||
            attackRows[1].initCallback!=0x06058b68 ||
            attackRows[0].turnInterval!=120 ||
            attackRows[1].turnInterval!=30)return false;
        turnInterval=attackRows[0].turnInterval;
        // 0607E9C8 allocates actor descriptor +1 (NPC slot 24) before the
        // six 0607E6C8 calls. Actor children keep that resource task alive.
        // The slot is dedicated to this encounter. A pre-existing owner
        // would make actors siblings of another task tree and could outlive
        // these formation-owned mailboxes. Reject that unsupported case
        // before acquiring a refcount; normal allocation is a child of this.
        if(data.npcSlot>=dramAllocatorEnd.size() ||
            dramAllocatorEnd[data.npcSlot].m8_refcount ||
            dramAllocatorEnd[data.npcSlot].mC_fileBundle)return false;
        resources=allocateNPC(this,data.npcSlot);
        if(!resources || !resources->m0_fileBundle)return false;
        for(unsigned i=0;i<data.count;++i)
            if(!lagiCreatePgoraiasActor(this,resources,actors[i],i,
                data.positions[i],0x08000000))return false;
        displayFormationName(data.formationName,data.nameMode,
            data.nameDuration);
        return true;
    }
    static void Update(LagiPgoraiasFormation* self) {
        auto* engine=gBattleManager->m10_battleOverlay->m4_battleEngine;
        // 0607FDB0 publishes a running formation every pass. An allocation
        // failure must remain visible to the manager, never become a win.
        const auto count=(unsigned(std::uint8_t(engine->m3B2_numBattleFormationRunning))+1)&255u;
        engine->m3B2_numBattleFormationRunning=std::int8_t(
            count<128?int(count):int(count)-256);
        for(const auto& actor:self->actors)
            if(actor.state==LagiPgoraiasActorLink::State::Failed ||
               actor.state==LagiPgoraiasActorLink::State::Retired)
                self->failed=true;
        if(self->failed){self->abortActors();return;}
        bool groupAlive=false;
        for(const auto& actor:self->actors)groupAlive|=actor.alive;
        if(!groupAlive)return; // 0607EB50 enters completion before publication.
        // 0607FDB0: while flag 80 is set, battle modes 7..11 leave the
        // existing quadrant masks untouched. Other passes clear and rebuild.
        const auto mode=int(engine->m38C_battleMode);
        if(!engine->m188_flags.m80 || mode<7 || mode>11){
            battleEngine_FlagQuadrantBitForSafety(0);
            battleEngine_FlagQuadrantBitForDanger(0);
            const auto masks=lagi::pgoraiasQuadrantStatus(
                self->orientation,
                self->attackRows[self->attackSelection.row].quadrantStatus,
                true);
            battleEngine_FlagQuadrantBitForSafety(masks.safe);
            battleEngine_FlagQuadrantBitForDanger(masks.danger);
        }
        // 060800C6..060800EE clears the per-group activity mailboxes after
        // mode dispatch. Scheduled actors publish activity again next pass.
        for(auto& actor:self->actors)actor.alive=false;
        // Combat modes consume the actor mailboxes after their authored
        // attack/death callbacks are connected. Until then dispatch is off.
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

