// Compiled inside the adapted dragonData.cpp, after the original factory.
#include "lagi/native_checked_dragon_factory.h"
#include "lagi/native_canonical_dragon_bundle.h"
#include "lagi/garil_boss_growth_replacement.h"
#include "lagi/native_task_disposal.h"
#include <memory>

namespace {
struct LagiCanonicalDragonState : s_dragonState {
    std::unique_ptr<lagi::NativeCanonicalDragonBundle> canonical;
};
void disposeCanonicalDragon(void* area){
    auto* state=static_cast<LagiCanonicalDragonState*>(area);
    // Destroy the concrete state and its model vectors before freeing the
    // decoded animation/pose/model objects they refer to.
    auto owner=std::move(state->canonical);
    delete state;
}
bool checkedDragonAnimCount(const sDragonAnimData& data,unsigned& count){
    if(!data.m0 || !data.m0->m_data)return false;
    unsigned total=1;
    for(const auto& group:data.m4){
        if(group.empty())continue;
        bool terminated=false;
        for(const auto& row:group){
            if(row.count<0){terminated=true;break;}
            if(!row.m_data || total==255)return false;
            ++total;
        }
        if(!terminated)return false;
    }
    count=total;return true;
}
}
s_dragonState* lagiCreateCheckedCanonicalDragon(s_workArea* parent,unsigned level,
    const lagi::BossGrowthResourcePair& resources){
    auto* parentTask=lagi::tasks::find_linked_work_area_task(parent);
    if(!parent || !parentTask || parentTask->isFinished() || level<1 || level>5)return nullptr;
    const auto& base=gDragonMorphDataPerLevel[level].m_m8[0];
    const auto& offsets=dragonAnimOffsets[level];
    if(!offsets.m_data || offsets.m_count!=18)return nullptr;
    for(unsigned i=0;i<offsets.m_count;++i)
        if(unsigned(offsets.m_data[i])!=unsigned(offsets.m_data[0])+4*i)return nullptr;
    const lagi::BossGrowthReplacementKeys keys{base.m0_modelIndex,base.m2_shadowModelIndex,
        base.m4_poseModelIndex,offsets.m_data[0],offsets.m_count};
    lagi::BossGrowthReplacementInfo info;
    if(!lagi::preflightBossGrowthReplacement(resources.mcb,resources.cgb,keys,info))return nullptr;
    auto* animData=getDragonDataByIndex(static_cast<e_dragonLevel>(level));
    unsigned expectedCount=0;
    if(!animData || !checkedDragonAnimCount(*animData,expectedCount))return nullptr;
    auto owner=std::make_unique<lagi::NativeCanonicalDragonBundle>();
    if(!owner->prepare(resources.mcb,lagi::bossGrowthCanonicalTextureOffset/8))return nullptr;
    auto* bundle=owner->get();
    // Decode all factory animation keys before attaching the work area.
    for(unsigned i=0;i<offsets.m_count;++i){
        auto* animation=bundle->getAnimation(offsets.m_data[i]);
        if(!animation || animation->m2_numBones!=info.bones)return nullptr;
    }
    auto* animation=bundle->getAnimation(offsets.m_data[0]);
    auto* pose=bundle->getStaticPose(base.m4_poseModelIndex,info.bones);
    auto* body=bundle->getModelHierarchy(base.m0_modelIndex);
    auto* shadow=bundle->getModelHierarchy(base.m2_shadowModelIndex);
    if(!pose || pose->m0_bones.size()!=info.bones || !body || !shadow || body==shadow ||
       body->countNumberOfBones()!=info.bones || shadow->countNumberOfBones()!=info.bones)return nullptr;
    auto* state=createSubTaskFromFunction<LagiCanonicalDragonState>(parent,nullptr);
    if(!state)return nullptr;
    state->canonical=std::move(owner);
    lagi::tasks::register_work_area_disposer(state,&disposeCanonicalDragon);
    auto fail=[&]()->s_dragonState*{state->getTask()->markFinished();return nullptr;};
    state->m0_pDragonModelBundle=bundle;state->m4_vdp1Allocation=nullptr;
    state->m8_parentTask=parent;state->mC_dragonType=static_cast<s32>(level);
    state->m14_modelIndex=base.m0_modelIndex;state->m18_shadowModelIndex=base.m2_shadowModelIndex;
    state->m20_dragonAnimOffsets=offsets.m_data;state->m24_dragonAnimCount=offsets.m_count;state->m88=1;
    auto& model=state->m28_dragon3dModel;
    if(!init3DModelRawData(state,&model,0x300,bundle,base.m0_modelIndex,animation,pose,0,base.m8_hotPoints))return fail();
    auto& runtime=state->m78_animData;
    runtime.m0_animData=animData;
    const auto count=countNumAnimData(&runtime,animData);
    if(count!=expectedCount)return fail();
    runtime.countAnims=static_cast<u8>(count);
    runtime.m4_boneMatrices=&model.m3C_boneMatrices;
    runtime.m8_runtimeAnimData=static_cast<s_runtimeAnimData*>(allocateHeapForTask(state,count*sizeof(s_runtimeAnimData)));
    if(!runtime.m8_runtimeAnimData)return fail();
    initRuntimeAnimData(animData,runtime.m8_runtimeAnimData);
    // Sound-bank setup and global publication belong to the later commit.
    return state;
}
