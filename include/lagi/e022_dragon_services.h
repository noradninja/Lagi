#pragma once
#include "lagi/e022_dragon_cue.h"
namespace lagi {
// Engine-thread helpers for Azel's s_3dModel, sStreamingFile_C8 and NPCProxy.
// Callers must prove the pointers are live and belong to the admitted scene.
template<class Model>bool e022DragonPoseReady(const Model& model){
    const auto n=model.m12_numBones;
    return n>0&&n<=32&&model.m2C_poseData.size()>=n;
}
template<class Slot,class Child,class Model>bool e022DragonSlotOwned(const Slot& slot,Child* child,Model* model){
    return child&&model&&slot.m0_compressionType==3&&slot.m4_pOwner==child&&slot.m8_p3dModel==model;
}
template<class Slot,class Npc,class Child,class Model>bool e022PublishDragon(Slot& slot,Npc& npc,Child* child,Model* model,Model* persistent){
    if(!child||!model||model!=persistent||!e022DragonPoseReady(*model)||
       slot.m0_compressionType||slot.m4_pOwner||slot.m8_p3dModel||npc.workArea)return false;
    slot.m0_compressionType=3;slot.m4_pOwner=child;slot.m8_p3dModel=model;npc.workArea=child;
    return true;
}
template<class Slot,class Child,class Model>bool e022ClearDragonSlot(Slot& slot,Child* child,Model* model,bool decoderStopped){
    if(!decoderStopped||!e022DragonSlotOwned(slot,child,model))return false;
    slot={};return true;
}
template<class Model,class Sound>bool e022UpdateDragonCue(const Model& model,const E022DragonCue& cue,E022DragonCueState& state,Sound sound){
    if(!e022DragonPoseReady(model)||cue.bone>=model.m12_numBones)return false;
    const auto result=state.update(cue,static_cast<std::int32_t>(model.m2C_poseData[cue.bone].mC_rotation[2]));
    if(result>=0)sound(result);
    return true;
}
// Original Draw: rebuild each bone matrix, then submit the shared model and shadow.
template<class Model,class Init,class Translate,class Rotate,class Submit>
bool e022DrawDragon(Model& model,Init init,Translate translate,Rotate rotate,Submit submit){
    if(!e022DragonPoseReady(model)||model.m3C_boneMatrices.size()<model.m12_numBones)return false;
    for(unsigned i=0;i<model.m12_numBones;++i){
        auto* matrix=&model.m3C_boneMatrices[i];const auto& pose=model.m2C_poseData[i];
        init(matrix);translate(pose.m0_translation,matrix);rotate(&pose.mC_rotation,matrix);
    }
    submit(&model);return true;
}
// E022 Delete restores only root translation from the default pose, unlike
// E006's playAnimation(nullptr). Never clear an NPC owned by another task.
template<class Npc,class Child,class Model>bool e022DeleteDragonNpc(Npc& npc,Child* child,Model* model,Model* persistent,bool detached){
    if(!detached||!child||!model||model!=persistent||npc.workArea!=child||
       !e022DragonPoseReady(*model)||!model->m34_pDefaultPose||model->m34_pDefaultPose->m0_bones.empty())return false;
    model->m2C_poseData[0].m0_translation=model->m34_pDefaultPose->m0_bones[0].m0_translation;
    npc.workArea=nullptr;return true;
}
}
