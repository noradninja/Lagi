// Prepare a concrete town overlay, but do not publish it to the native town
// dispatcher. The scene entry owns publication and all task mutations.
#include "lagi/e021_mounted_admission.h"
#include <memory>
namespace {
struct E021TownOverlay final:sTownOverlay {
    E021TownOverlay():sTownOverlay("TWN_E021.PRG"){}
    ~E021TownOverlay(){delete[] m_data;}
    // E021's validated grid has no authored environment object records.
    // These paths are not supported by the scene admission contract.
    sTownObject* createObjectTaskFromEA_siblingTaskWithEAArgWithCopy(npcFileDeleter*,sSaturnPtr,s32,sSaturnPtr) override{
        lagi::platform::logging::writef("[E021] unexpected grid object definition\n");return nullptr;
    }
    sTownObject* createObjectTaskFromEA_subTaskWithEAArg(npcFileDeleter*,sSaturnPtr,s32,sSaturnPtr) override{
        lagi::platform::logging::writef("[E021] unexpected grid object definition\n");return nullptr;
    }
};
// As with existing town overlays, native sSaturnPtr and decoded setup objects
// borrow process-lifetime storage. Never replace a published object's bytes.
E021TownOverlay* e021TownOverlay{};
}
sTownOverlay* lagiPrepareE021TownOverlay(){
    if(e021TownOverlay&&gCurrentTownOverlay==e021TownOverlay&&e021Linked(townDebugTask2))return nullptr;
    lagi::E021MountedAdmission admission;
    std::vector<std::uint8_t> validated;
    if(!lagiPreflightE021MountedScene(admission,&validated))return nullptr;
    auto matches=[&](const E021TownOverlay& overlay){
        return overlay.m_data&&overlay.m_base==0x06054000&&overlay.m_dataSize==validated.size()&&
            std::equal(validated.begin(),validated.end(),overlay.m_data);
    };
    if(e021TownOverlay){
        // Reject changed mounted data rather than invalidating borrowed setup
        // pointers or publishing a new process-lifetime cache on each entry.
        if(!matches(*e021TownOverlay)||e021TownOverlay->mTownSetups.size()!=1||!lagiAssembleE021ScriptFunctions(*e021TownOverlay))return nullptr;
        return e021TownOverlay;
    }
    auto candidate=std::make_unique<E021TownOverlay>();
    if(!matches(*candidate)||!lagiAssembleE021ScriptFunctions(*candidate))return nullptr;
    const auto* setup=readTownSetup(candidate->getSaturnPtr(admission.grid.setup),1);
    if(!setup)return nullptr;
    candidate->mTownSetups.push_back(setup);
    e021TownOverlay=candidate.release();return e021TownOverlay;
}
