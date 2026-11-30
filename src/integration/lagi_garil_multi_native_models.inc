// The including translation unit owns the native Azel type declarations.
#include "lagi/garil_multi_native_models.h"

bool lagiGarilMultiRefreshTargets(std::vector<s_3dModel>& models) {
    // 060714B0 copies the model's current hotpoints into stable target
    // storage. Validate every group before writing to any of them.
    for(auto& model:models) {
        if(!model.m52_targetableCount)continue;
        if(!model.m40||!model.m58_targetablePositions||!model.m54_targetables||
            model.m40->size()<model.m50_targetBoneCount||
            model.m44_hotpointData.size()<model.m50_targetBoneCount)return false;
        unsigned count=0;
        for(unsigned bone=0;bone<model.m50_targetBoneCount;++bone) {
            const auto n=(*model.m40)[bone].m4_count;
            if(n>model.m44_hotpointData[bone].size()||n>model.m52_targetableCount-count)return false;
            count+=n;
        }
        if(count!=model.m52_targetableCount)return false;
    }
    for(auto& model:models) {
        if(!model.m52_targetableCount)continue;
        unsigned i=0;
        for(unsigned bone=0;bone<model.m50_targetBoneCount;++bone)
            for(unsigned p=0;p<(*model.m40)[bone].m4_count;++p)
                model.m58_targetablePositions[i++]=model.m44_hotpointData[bone][p];
    }
    return true;
}
void lagiGarilMultiSetDamageWeight(std::vector<s_3dModel>& models,unsigned modelCount,std::uint8_t weight) {
    for(unsigned m=0;m<models.size()&&m<modelCount;++m)
        for(unsigned i=0;i<models[m].m52_targetableCount;++i)
            models[m].m54_targetables[i].m60=static_cast<std::int8_t>(weight<128?int(weight):int(weight)-256);
}
bool lagiGarilMultiApplyDamage(s_workAreaCopy* owner,std::vector<s_3dModel>& models,
    lagi::GarilMultiDamageState& damage,std::uint32_t& flags,sEnemyLifeMeterTask& meter,
    sVec3_FP& world,std::array<LagiGarilMultiModelImpact,3>& impacts) {
    struct Hooks {
        s_workAreaCopy* owner;
        std::vector<s_3dModel>& models;
        sVec3_FP& world;
        std::array<LagiGarilMultiModelImpact,3>& impacts;
        void hitNumber(sBattleTargetable& target) {
            // 06062934 accepts impact kinds 1,2,3 for critical digits.
            // Existing shared hit display accepts 1/2. A synchronous copy
            // maps the third kind only for the display, not combat state.
            if(target.m5E_impactForce==3) {
                auto display=target;display.m5E_impactForce=2;
                createHitSparkEffect(owner,display,0);
            } else createHitSparkEffect(owner,target,0);
        }
        void hitEffect(sBattleTargetable& target) {
            // 06078934, type 1, scale 30000, null velocity/acceleration.
            // Use the active A5 table, not A3's generic cached descriptors.
            auto* resource=dramAllocatorEnd[0].mC_fileBundle;
            if(!resource||!g_BTL_A5)return;
            const unsigned index=gBattleManager->m2_currentBattleOverlayId==1?5:4;
            const auto descriptor=readSaturnEA(g_BTL_A5->getSaturnPtr(0x060B40EC+4*index));
            createParticleEffect(resource,lagiNativeBattleParticleQuad(descriptor),
                getBattleTargetablePosition(target),nullptr,nullptr,0x30000,nullptr,0);
        }
        void recordImpact(std::size_t m,unsigned i) {
            if(m>=impacts.size())return;
            auto& impact=impacts[m];impact.marker=10;
            const auto& position=models[m].m58_targetablePositions[i];
            for(unsigned axis=0;axis<3;++axis)impact.position[axis]=position[axis].asS32();
        }
        bool displayWindow(){return bool(gBattleManager->m10_battleOverlay->m4_battleEngine->m188_flags.m1000);}
        void damageNumber(std::int16_t n){createDamageDisplayTask(owner,n,&world,1);}
    } hooks{owner,models,world,impacts};
    return lagi::garilMultiUpdateDamage(models,damage,flags,meter.m31,hooks);
}
void lagiGarilMultiRetireTargets(std::vector<s_3dModel>& models,bool& retired) {
    if(retired)return;
    retired=true;
    // 060717E8 does not modify the actor's native low flags. Keep target
    // storage valid until the owning task is actually deleted.
    for(auto& model:models)
        for(unsigned i=0;i<model.m52_targetableCount;++i)deleteTargetable(&model.m54_targetables[i]);
}
