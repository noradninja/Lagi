#include "lagi/garil_gigralyph_initial_models.h"
#include "battle/BTL_A5/BTL_A5_2_data.h"
#include "kernel/graphicalObject.h"
#include "kernel/fileBundle.h"
#include "kernel/animation.h"
#include "mainMenuDebugTasks.h"
#include "VDP2.h"

bool lagiAcquireGigralyphResources(s_workAreaCopy* controller,
                                   lagi::GigralyphInitialRig& rig,
                                   npcFileDeleter*& resource) {
    if (!controller || resource || !g_BTL_A5_2) return false;
    auto byte=[](u32 ea){return readSaturnU8(g_BTL_A5_2->getSaturnPtr(ea));};
    auto word=[](u32 ea){return readSaturnU16(g_BTL_A5_2->getSaturnPtr(ea));};
    auto lng=[](u32 ea){return readSaturnU32(g_BTL_A5_2->getSaturnPtr(ea));};
    if (!lagi::readGigralyphInitialRig(rig, byte, word, lng)) return false;
    if (rig.npcSlot >= dramAllocatorEnd.size() ||
        dramAllocatorEnd[rig.npcSlot].m8_refcount ||
        dramAllocatorEnd[rig.npcSlot].mC_fileBundle) return false;
    // 06054094..060540A6: copy the original palette, then allocate NPC 8
    // beneath the controller; the two actor tasks are constructed later.
    asyncDmaCopy(g_BTL_A5_2->getSaturnPtr(rig.paletteEA), getVdp2Cram(0x240), 0x20, 0);
    resource=allocateNPC(controller, rig.npcSlot);
    if (!resource) return false;
    // On failure the caller must retire the resource child, without victory.
    return resource->m0_fileBundle && resource->m4_vd1Allocation;
}

namespace {
bool initGigralyphModel(s_workAreaCopy* actor, npcFileDeleter* resource,
                        const lagi::GigralyphInitialModel& data, s_3dModel& model) {
    if (!actor || !resource || !resource->m0_fileBundle || !resource->m4_vd1Allocation ||
        !g_BTL_A5_2 || !data.bones || model.m0_pOwnerTask || !model.m_hotpointBundles.empty()) return false;
    auto* bundle=resource->m0_fileBundle;
    auto* hierarchy=bundle->getModelHierarchy(data.hierarchy);
    if (!hierarchy || hierarchy->countNumberOfBones()!=data.bones) return false;
    auto* pose=bundle->getStaticPose(data.pose, data.bones);
    if (!pose || pose->m0_bones.size()!=data.bones) return false;
    actor->m0_fileBundle=bundle;
    actor->m4_vd1Allocation=resource->m4_vd1Allocation;
    sHotpointBundle* hotpoints=nullptr;
    if (data.hotpoints) {
        model.m_hotpointBundles.emplace_back(g_BTL_A5_2->getSaturnPtr(data.hotpoints));
        hotpoints=&model.m_hotpointBundles.back();
        auto* bones=hotpoints->getData(data.bones);
        if (!bones || bones->size()!=data.bones) return false;
        unsigned points=0;
        for (const auto& bone:*bones) points+=bone.m4_count;
        if (points!=data.targetCount) return false;
    }
    // The native 0601FF14 calls in both factories specify animation flags 0,
    // null animation and null color animation. No placeholder geometry.
    return init3DModelRawData(actor,&model,0,bundle,data.hierarchy,nullptr,pose,nullptr,hotpoints);
}
}

bool lagiInitGigralyphLargeModels(s_workAreaCopy* actor, npcFileDeleter* resource,
                                 const lagi::GigralyphInitialRig& rig,
                                 std::vector<s_3dModel>& models) {
    if (!models.empty()) return false;
    // 0605A998 initializes the core before 0605A9D0's four model groups.
    // The controller/actor must separately retain the original group poses.
    models.resize(1+rig.groups.size());
    if (!initGigralyphModel(actor,resource,rig.core,models[0])) return false;
    for (unsigned i=0;i<rig.groups.size();++i)
        if (!initGigralyphModel(actor,resource,rig.groups[i],models[1+i])) return false;
    // 060620B8 steps groups 3,2,1,0, then the core, before targets.
    for (unsigned i=unsigned(models.size());i>1;--i)stepAnimation(&models[i-1]);
    stepAnimation(&models[0]);
    // Custom per-group targetable arrays and their RNG-derived hit values
    // belong to the subsequent actor initialization, not this model helper.
    return true;
}

bool lagiInitGigraInitialModel(s_workAreaCopy* actor, npcFileDeleter* resource,
                              const lagi::GigralyphInitialRig& rig, s_3dModel& model) {
    if (!initGigralyphModel(actor,resource,rig.gigra,model)) return false;
    // 06058534 invokes 06021798 once before registering the four targets.
    stepAnimation(&model);
    return true;
}
