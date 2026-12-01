// BTL_A5_2 06056308 / 0605652E / 06056FA0. Native slot-8 model shot.
struct LagiGigralyphProjectile : s_workAreaTemplateWithCopy<LagiGigralyphProjectile> {
    LagiGigralyphLargeActor* actor{};
    sBattleTargetable* target{};
    const sVec3_FP* source{};
    const sVec3_FP* dragonPosition{};
    s_3dModel model{};
    sVec3_FP position{},rotation{},velocity{},acceleration{},angularVelocity{},offset{};
    sVec2_FP releaseAngles{};
    s32 scale{},speed=0x4000;
    s16 timer{};
    u8 phase{},kind{};
    bool trail(const sVec3_FP& at,const sVec3_FP& delta) {
        const auto* engine=gBattleManager->m10_battleOverlay->m4_battleEngine;
        return spawnGigraParticle(this,lagi::sampleGigralyphProjectileTrail(
            readGigralyphVector(at),readGigralyphVector(delta),readGigralyphVector(engine->m1A0_battleAutoScrollDelta),
            [](){return randomNumber();},[](u32 n,u32 r){return performModulo2(n,r);}));
    }
    void scroll() {
        const auto& delta=gBattleManager->m10_battleOverlay->m4_battleEngine->m1A0_battleAutoScrollDelta;
        for(unsigned i=0;i<3;++i)position[i]=lagi::formationAdd(position[i].asS32(),delta[i].asS32());
    }
    void integrate() {
        for(unsigned i=0;i<3;++i) {
            velocity[i]=lagi::formationAdd(velocity[i].asS32(),acceleration[i].asS32());
            position[i]=lagi::formationAdd(position[i].asS32(),velocity[i].asS32());
        }
        scroll();
    }
    bool smoke() {
        if(model.m44_hotpointData.empty() || model.m44_hotpointData[0].empty())return true;
        sVec3_FP world;
        // Native +DC is the model's drawn view-space hotpoint buffer.
        transformAndAddVec(model.m44_hotpointData[0][0],world,cameraProperties2.m28[0]);
        const auto& delta=gBattleManager->m10_battleOverlay->m4_battleEngine->m1A0_battleAutoScrollDelta;
        return spawnGigraParticle(this,{readGigralyphVector(world),readGigralyphVector(delta),0});
    }
    void completeTarget() {
        actor->completedProjectiles=u8(actor->completedProjectiles+1);
        deleteTargetable(target); // Native 0606632C, not task deletion.
    }
    void release() {
        velocity[0]=MTH_Mul_5_6(getCos(releaseAngles[0].getInteger()),getSin(releaseAngles[1].getInteger()),speed);
        velocity[1]=MTH_Mul(-getSin(releaseAngles[0].getInteger()),speed);
        velocity[2]=MTH_Mul_5_6(getCos(releaseAngles[0].getInteger()),getCos(releaseAngles[1].getInteger()),speed);
        for(unsigned i=0;i<3;++i)
            acceleration[i]=lagi::formationSubtract(
                lagi::formationSubtract((*dragonPosition)[i].asS32(),position[i].asS32())>>9,velocity[i].asS32()>>4);
        timer=64;playSystemSoundEffect(0x6c);phase=2;
    }
    bool step() {
        auto* overlay=gBattleManager->m10_battleOverlay;
        if(!actor || !actor->shared || !target || !source || !dragonPosition)return false;
        switch(phase) {
        case 0:
            if(!(randomNumber()&7u) && !trail(position,{0,0x528,0}))return false;
            scroll();scale=lagi::formationAdd(scale,0x1999);
            if(scale>=0x10000) {
                scale=0x10000;
                auto key=readSaturnU16(g_BTL_A5_2->getSaturnPtr(0x060AFE68+12*kind));
                auto* animation=m0_fileBundle->getAnimation(key);
                if(!animation || animation->m2_numBones!=model.m12_numBones)return false;
                initAnimation(&model,animation);phase=1;
            }
            stepAnimation(&model);return true;
        case 1:
            if(!(randomNumber()&7u)) {
                if(!trail(position,{0,0x528,0}))return false;
            } else if(model.m16_previousAnimationFrame>45) {
                sVec3_FP local,view,world;
                local[2]=performModulo2(0x199,randomNumber())+0x4cc;
                local[0]=performModulo2(0x199,randomNumber());local[1]=performModulo2(0x199,randomNumber());
                pushCurrentMatrix();translateCurrentMatrix(position);rotateCurrentMatrixYXZ(rotation);
                transformAndAddVecByCurrentMatrix(&local,&view);
                transformAndAddVec(view,world,cameraProperties2.m28[0]);popMatrix();
                const auto delta=position-world;
                if(!trail(position,delta) || !trail(position,delta))return false;
            }
            scroll();
            if(model.m16_previousAnimationFrame>=int((model.m30_pCurrentAnimation?model.m30_pCurrentAnimation->m4_numFrames:0)-1))release();
            else stepAnimation(&model);
            return true;
        case 2: {
            integrate();
            computeLookAt(*dragonPosition-position,releaseAngles);
            rotation[0]=releaseAngles[0];rotation[1]=releaseAngles[1];
            rotation[2]=lagi::formationAdd(rotation[2].asS32(),0x1555555);
            if(timer%2==0 && !smoke())return false;
            sVec3_FP view,contact;
            transformAndAddVecByCurrentMatrix(&position,&view);
            if(lagiBattleViewContactPoint(view,speed,target->m40,target->m4C,contact)) {
                applyDamageToDragon(*target,11+performModulo2(3,randomNumber()),contact,2,velocity,0);
                completeTarget();
                if(!(overlay->m18_dragon->m1C0_statusModifiers&0x400)) {phase=5;return true;}
                phase=4;acceleration.zeroize();
                for(unsigned i=0;i<3;++i)velocity[i]=MTH_Mul(-0x1999,velocity[i]);
                acceleration[1]=-176;timer=30;velocity[1]=lagi::formationAdd(velocity[1].asS32(),0x1000);
                angularVelocity[0]=lagi::formationAdd(performModulo2(0x222222,randomNumber()),-0x111111);
                angularVelocity[1]=lagi::formationAdd(performModulo2(0x222222,randomNumber()),-0x111111);
                angularVelocity[2]=lagi::formationAdd(performModulo2(0xb60b6,randomNumber()),-0x5b05b);
                // Original falls through the bounce integration on impact.
                integrate();
                for(unsigned i=0;i<3;++i)rotation[i]=lagi::formationAdd(rotation[i].asS32(),angularVelocity[i].asS32());
            } else {
                const auto old=timer;timer=lagi::gigralyphSignedWord(timer-1);
                if(old<0){completeTarget();phase=5;}
            }
            return true;
        }
        case 3: {
            const auto old=timer;timer=lagi::gigralyphSignedWord(timer-1);
            if(old<0) {
                phase=5;applyDamageToDragon(*target,11+performModulo2(3,randomNumber()),
                    overlay->m18_dragon->m8_position,1,velocity,0);
            }
            for(unsigned i=0;i<3;++i)position[i]=lagi::formationAdd(overlay->m18_dragon->m8_position[i].asS32(),offset[i].asS32());
            return true;
        }
        case 4: {
            const auto old=timer;timer=lagi::gigralyphSignedWord(timer-1);if(old<0)phase=5;
            integrate();for(unsigned i=0;i<3;++i)rotation[i]=lagi::formationAdd(rotation[i].asS32(),angularVelocity[i].asS32());
            return timer%2!=0 || smoke();
        }
        case 5:
            // Native emits five animated type-0 particles, then retires.
            for(unsigned n=0;n<5;++n) {
                sVec3_FP angles{static_cast<s32>(randomNumber()),static_cast<s32>(randomNumber()),static_cast<s32>(randomNumber())};
                sVec3_FP local{0,0,0x800},view,world;
                pushCurrentMatrix();translateCurrentMatrix(position);rotateCurrentMatrixYXZ(angles);
                transformAndAddVecByCurrentMatrix(&local,&view);
                transformAndAddVec(view,world,cameraProperties2.m28[0]);popMatrix();
                auto delta=position-world;const auto& scrollDelta=overlay->m4_battleEngine->m1A0_battleAutoScrollDelta;
                for(unsigned i=0;i<3;++i)delta[i]=lagi::formationAdd(delta[i].asS32(),scrollDelta[i].asS32());
                if(!spawnGigraParticle(this,{readGigralyphVector(position),readGigralyphVector(delta),0}))return false;
            }
            getTask()->markFinished();return true;
        default:return true;
        }
    }
    static void Update(LagiGigralyphProjectile* self) {
        if(!self->step()){self->actor->shared->fault=true;self->getTask()->markFinished();}
    }
    static void Draw(LagiGigralyphProjectile* self) {
        pushCurrentMatrix();translateCurrentMatrix(self->position);
        scaleCurrentMatrixRow0(self->scale);scaleCurrentMatrixRow1(self->scale);scaleCurrentMatrixRow2(self->scale);
        rotateCurrentMatrixYXZ(self->rotation);rotateCurrentMatrixY(0x8000000);
        self->model.m18_drawFunction(&self->model);popMatrix();
    }
    static TypedTaskDefinition* getTypedTaskDefinition() {
        static TypedTaskDefinition definition={nullptr,&Update,&Draw,nullptr};return &definition;
    }
};

// Native factory retains source/dragon/target pointers owned by its actor tree.
// Only allocation failure skips creation; resource mismatches fault the caller.
bool spawnGigralyphProjectile(LagiGigralyphLargeActor* actor,const sVec3_FP* source,
    sBattleTargetable* target,unsigned kind) {
    if(!actor || !source || !target || kind>1 || dramAllocatorEnd.size()<=8)return false;
    auto* resource=dramAllocatorEnd[8].mC_fileBundle;
    if(!resource || !resource->m0_fileBundle || !resource->m4_vd1Allocation)return false;
    auto* bundle=resource->m0_fileBundle;
    const auto row=0x060AFE64+(kind==1?12:0);
    const auto hierarchyKey=readSaturnU16(g_BTL_A5_2->getSaturnPtr(row));
    const auto poseKey=readSaturnU16(g_BTL_A5_2->getSaturnPtr(row+2));
    const auto hotpointEA=readSaturnU32(g_BTL_A5_2->getSaturnPtr(row+8));
    const auto animationKey=readSaturnU16(g_BTL_A5_2->getSaturnPtr(0x060AFEB8+(kind==1?0x2a:0x28)));
    auto* hierarchy=bundle->getModelHierarchy(hierarchyKey);if(!hierarchy)return false;
    const auto bones=hierarchy->countNumberOfBones();
    auto* pose=bundle->getStaticPose(poseKey,bones);auto* animation=bundle->getAnimation(animationKey);
    if(!bones || !pose || pose->m0_bones.size()!=bones || !animation || animation->m2_numBones!=bones)return false;
    auto* task=createSubTaskWithCopy<LagiGigralyphProjectile>(actor);if(!task)return true;
    lagi::tasks::register_work_area_disposer(task,[](void* p){delete static_cast<LagiGigralyphProjectile*>(p);});
    task->actor=actor;task->source=source;task->target=target;task->kind=u8(kind);
    task->dragonPosition=&gBattleManager->m10_battleOverlay->m18_dragon->m8_position;
    task->m0_fileBundle=bundle;task->m4_vd1Allocation=resource->m4_vd1Allocation;
    task->offset[0]=lagi::formationAdd(performModulo2(0x14000,randomNumber()),-0xa000);
    task->offset[2]=lagi::formationAdd(performModulo2(0x14000,randomNumber()),-0xa000);
    task->offset[1]=lagi::formationAdd(performModulo2(0xa000,randomNumber()),0xa000);
    for(unsigned i=0;i<3;++i)task->position[i]=lagi::formationAdd((*source)[i].asS32(),task->offset[i].asS32());
    computeLookAt(*source-task->position,task->releaseAngles);
    task->releaseAngles[0]=lagi::formationAdd(task->releaseAngles[0].asS32(),(randomNumber()&1)?-0x71c71c:0x71c71c);
    task->releaseAngles[1]=lagi::formationAdd(task->releaseAngles[1].asS32(),(randomNumber()&1)?-0xe38e38:0xe38e38);
    task->rotation[0]=task->releaseAngles[0];task->rotation[1]=task->releaseAngles[1];
    task->model.m_hotpointBundles.emplace_back(g_BTL_A5_2->getSaturnPtr(hotpointEA));
    auto* points=&task->model.m_hotpointBundles.back();
    if(!points->getData(bones) || !init3DModelRawData(task,&task->model,0,bundle,
        hierarchyKey,animation,pose,nullptr,points)) {task->getTask()->markFinished();return false;}
    stepAnimation(&task->model);return true;
}
