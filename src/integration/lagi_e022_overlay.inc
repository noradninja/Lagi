#include "lagi/native_e022_overlay.h"
#include "lagi/native_e022_dragon.h"
#include "lagi/native_task_disposal.h"
#include "lagi/e022_mounted_admission.h"
#include <memory>
extern sKernelScriptFunctions gKernelScriptFunctions;
void lagiBindE022CameraScriptFunctions(sKernelScriptFunctions&);
bool lagiAssembleE022ScriptFunctions(sTownOverlay& overlay,const lagi::E022ScriptServices& s){
    if(overlay.m_name!="TWN_E022.PRG"||overlay.m_base!=0x06054000||!lagi::validateE022Script(overlay.m_data,overlay.m_dataSize)||
       !s.openStream||!s.configureStream||!s.startStream||!s.suspendMainLogic||!s.streamDone||!s.streamRemaining||!s.closeStream||!s.restoreMainLogic)return false;
    sKernelScriptFunctions candidate;
    lagiBindE022CameraScriptFunctions(candidate);lagiBindE022DragonScriptFunctions(candidate);
    candidate.m_oneArg[0x06057444]={s.openStream,"E022 open stream"};
    candidate.m_oneArg[0x06058420]={s.configureStream,"E022 configure stream"};
    candidate.m_zeroArg[0x0605746c]={s.startStream,"E022 start stream"};
    candidate.m_zeroArg[0x060569ac]={s.suspendMainLogic,"E022 suspend main logic"};
    candidate.m_zeroArg[0x0605748e]={s.streamDone,"E022 stream done query"};
    candidate.m_zeroArg[0x060574cc]={s.streamRemaining,"E022 stream remaining query"};
    candidate.m_zeroArg[0x06057504]={s.closeStream,"E022 close stream"};
    candidate.m_zeroArg[0x060569ba]={s.restoreMainLogic,"E022 restore main logic"};
    if(!lagi::validateE022Bindings(gKernelScriptFunctions,candidate))return false;
    overlay.overlayScriptFunctions=std::move(candidate);return true;
}
namespace {
struct E022TownOverlay final:sTownOverlay {
    E022TownOverlay():sTownOverlay("TWN_E022.PRG"){}
    ~E022TownOverlay(){delete[] m_data;}
    // The authored entry uses initNPC(0), not a dynamic object list. Unknown
    // object creation is outside this admission contract; never substitute.
    sTownObject* createObjectTaskFromEA_siblingTaskWithEAArgWithCopy(npcFileDeleter*,sSaturnPtr,s32,sSaturnPtr) override{
        lagi::platform::logging::writef("[E022] unexpected object definition\n");return nullptr;
    }
    sTownObject* createObjectTaskFromEA_subTaskWithEAArg(npcFileDeleter*,sSaturnPtr,s32,sSaturnPtr) override{
        lagi::platform::logging::writef("[E022] unexpected object definition\n");return nullptr;
    }
};
// Decoded town setup and sSaturnPtr borrow overlay bytes. Preserve lifetime.
E022TownOverlay* e022TownOverlay{};
}
sTownOverlay* lagiPrepareE022TownOverlay(const lagi::E022ScriptServices& services){
    if(e022TownOverlay&&gCurrentTownOverlay==e022TownOverlay)return nullptr;
    lagi::E022MountedAdmission admission;
    std::vector<std::uint8_t> validated;
    if(!lagiPreflightE022MountedScene(admission,&validated))return nullptr;
    auto matches=[&](const E022TownOverlay& overlay){return overlay.m_data&&overlay.m_base==0x06054000&&overlay.m_dataSize==validated.size()&&std::equal(validated.begin(),validated.end(),overlay.m_data);};
    if(e022TownOverlay){
        if(!matches(*e022TownOverlay)||e022TownOverlay->mTownSetups.size()!=1||!lagiAssembleE022ScriptFunctions(*e022TownOverlay,services))return nullptr;
        return e022TownOverlay;
    }
    auto candidate=std::make_unique<E022TownOverlay>();
    if(!matches(*candidate)||!lagiAssembleE022ScriptFunctions(*candidate,services))return nullptr;
    const auto* setup=readTownSetup(candidate->getSaturnPtr(admission.startup.setup),1);
    if(!setup)return nullptr;
    candidate->mTownSetups.push_back(setup);e022TownOverlay=candidate.release();return e022TownOverlay;
}
