#include "lagi/e022_dragon_services.h"
#include <array>
#include <cassert>
#include <iostream>
#include <vector>
struct Pose {std::array<int,3> m0_translation{},mC_rotation{};};
struct DefaultPose {std::vector<Pose> m0_bones;};
struct Model {unsigned m12_numBones=2;std::vector<Pose> m2C_poseData=std::vector<Pose>(2);std::vector<int> m3C_boneMatrices=std::vector<int>(2);DefaultPose* m34_pDefaultPose{};};
struct Slot {unsigned m0_compressionType{};int* m4_pOwner{};Model* m8_p3dModel{};};
struct Npc {int* workArea{};};
int main(){
    Model model,foreign;DefaultPose defaults{{Pose{{1,2,3},{4,5,6}}}};model.m34_pDefaultPose=&defaults;
    int child{},other{};Slot slot;Npc npc;
    assert(!lagi::e022PublishDragon(slot,npc,&child,&foreign,&model));
    npc.workArea=&other;assert(!lagi::e022PublishDragon(slot,npc,&child,&model,&model));npc={};
    assert(lagi::e022PublishDragon(slot,npc,&child,&model,&model));
    assert(lagi::e022DragonSlotOwned(slot,&child,&model)&&npc.workArea==&child);
    assert(!lagi::e022PublishDragon(slot,npc,&other,&model,&model));
    lagi::E022DragonCue cue{1,0,0x400000,11};lagi::E022DragonCueState state;unsigned sounds=0;
    auto sound=[&](int s){assert(s==11);++sounds;};
    model.m2C_poseData[1].mC_rotation[2]=0x400000;assert(lagi::e022UpdateDragonCue(model,cue,state,sound));
    model.m2C_poseData[1].mC_rotation[2]=0;assert(lagi::e022UpdateDragonCue(model,cue,state,sound));assert(sounds==1);
    cue.bone=2;assert(!lagi::e022UpdateDragonCue(model,cue,state,sound));
    unsigned steps=0;auto init=[&](int* m){assert(steps%3==0);*m=1;++steps;};
    auto translate=[&](const auto&,int* m){assert(*m==1);*m=2;++steps;};
    auto rotate=[&](const auto*,int* m){assert(*m==2);*m=3;++steps;};
    auto submit=[&](Model* m){assert(m==&model&&steps==6);++steps;};
    assert(lagi::e022DrawDragon(model,init,translate,rotate,submit)&&steps==7);
    model.m3C_boneMatrices.pop_back();assert(!lagi::e022DrawDragon(model,init,translate,rotate,submit)&&steps==7);
    model.m2C_poseData[0].m0_translation={9,8,7};model.m2C_poseData[0].mC_rotation={7,8,9};
    assert(!lagi::e022DeleteDragonNpc(npc,&child,&model,&model,false));
    assert(!lagi::e022ClearDragonSlot(slot,&other,&model,true));
    assert(!lagi::e022ClearDragonSlot(slot,&child,&model,false));
    assert(lagi::e022ClearDragonSlot(slot,&child,&model,true));assert(!slot.m0_compressionType&&!slot.m4_pOwner&&!slot.m8_p3dModel);
    assert(!lagi::e022DeleteDragonNpc(npc,&other,&model,&model,true));
    assert(lagi::e022DeleteDragonNpc(npc,&child,&model,&model,true));assert(!npc.workArea);
    assert(model.m2C_poseData[0].m0_translation==defaults.m0_bones[0].m0_translation);
    assert((model.m2C_poseData[0].mC_rotation==std::array<int,3>{7,8,9}));
    std::cout<<"E022 dragon native-field services: PASS\n";
}
