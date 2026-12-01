// Original BTL_A5_2 0606558E, descriptor060B1A10: Init/Delete are null.
// Host destruction is registered only to release the typed model vectors.
struct LagiGigralyphHitEffect : s_workAreaTemplateWithCopy<LagiGigralyphHitEffect> {
    s_3dModel model{};
    npcFileDeleter* resource{};
    lagi::GigralyphHitEffectState state{};
    static void Update(LagiGigralyphHitEffect* self) {
        auto* engine=gBattleManager->m10_battleOverlay->m4_battleEngine;
        struct Hooks {
            LagiGigralyphHitEffect* self;
            void animate(){stepAnimation(&self->model);}
            void debris(const lagi::GigralyphHitEffectState& s,const lagi::GigralyphVec& v) {
                auto position=writeGigralyphVector(s.position);
                auto rotation=writeGigralyphVector(s.rotation);
                auto velocity=writeGigralyphVector(v);
                // 06065490..060654C6 -> 06065DBC. The resource is the
                // parent of debris, which must outlive this finishing effect.
                createBoneDebris(self->resource,self->resource,&self->model,
                    &position,&rotation,&velocity,nullptr,-44,0x1fffff,
                    0,0,0,s.scale,s.debrisLifetime);
            }
            void finish(){self->getTask()->markFinished();}
        } hooks{self};
        lagi::stepGigralyphHitEffect(self->state,
            readGigralyphVector(engine->m1A0_battleAutoScrollDelta),hooks);
    }
    static void Draw(LagiGigralyphHitEffect* self) {
        const auto position=writeGigralyphVector(self->state.position);
        const auto rotation=writeGigralyphVector(self->state.rotation);
        pushCurrentMatrix();
        translateCurrentMatrix(position);
        scaleCurrentMatrixRow0(self->state.scale);
        scaleCurrentMatrixRow1(self->state.scale);
        scaleCurrentMatrixRow2(self->state.scale);
        rotateCurrentMatrixYXZ(rotation);
        self->model.m18_drawFunction(&self->model);
        popMatrix();
    }
    static TypedTaskDefinition* getTypedTaskDefinition() {
        static TypedTaskDefinition definition={nullptr,&Update,&Draw,nullptr};
        return &definition;
    }
};
// Allocation failure skips this optional effect exactly as the native factory.
// Missing required resource/model metadata faults the encounter instead.
bool spawnGigralyphHitEffect(s_workAreaCopy* owner,const sVec3_FP& position,
                             const sVec3_FP& rotation) {
    if(!owner || !g_BTL_A5_2 || dramAllocatorEnd.size()<=8)return false;
    auto* resource=dramAllocatorEnd[8].mC_fileBundle;
    if(!resource || !resource->m0_fileBundle || !resource->m4_vd1Allocation)return false;
    auto* bundle=resource->m0_fileBundle;
    const auto hierarchyKey=readSaturnU16(g_BTL_A5_2->getSaturnPtr(0x060AFEA0));
    const auto poseKey=readSaturnU16(g_BTL_A5_2->getSaturnPtr(0x060AFEA2));
    const auto animationKey=readSaturnU16(g_BTL_A5_2->getSaturnPtr(0x060AFEA4));
    auto* hierarchy=bundle->getModelHierarchy(hierarchyKey);
    if(!hierarchy)return false;
    const auto bones=hierarchy->countNumberOfBones();
    auto* pose=bundle->getStaticPose(poseKey,bones);
    auto* animation=bundle->getAnimation(animationKey);
    if(!bones || !pose || pose->m0_bones.size()!=bones ||
       !animation || animation->m2_numBones!=bones)return false;
    auto* task=createSiblingTaskWithCopy<LagiGigralyphHitEffect>(owner);
    if(!task)return true;
    lagi::tasks::register_work_area_disposer(task,[](void* p){delete static_cast<LagiGigralyphHitEffect*>(p);});
    task->resource=resource;
    task->m0_fileBundle=bundle;task->m4_vd1Allocation=resource->m4_vd1Allocation;
    task->state.position=readGigralyphVector(position);
    task->state.rotation=readGigralyphVector(rotation);
    // Native +E4..EC are zeroed allocation scratch, not the descriptor's
    // impact vector. That vector was copied to rotation +14..1C.
    if(!init3DModelRawData(task,&task->model,0,bundle,hierarchyKey,animation,pose,nullptr,nullptr)) {
        task->getTask()->markFinished();return false;
    }
    stepAnimation(&task->model);
    return true;
}
