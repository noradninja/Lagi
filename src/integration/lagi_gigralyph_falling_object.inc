// BTL_A5_2 06057ED4 factory, 060580EC Update, 06058474 Draw.
struct LagiGigralyphFallingObject : s_workAreaTemplateWithCopy<LagiGigralyphFallingObject> {
    LagiGigralyphLargeActor* actor{};
    std::array<s_3dModel,2> models{};
    sVec3_FP position{},rotation{},velocity{},acceleration{},angularVelocity{};
    s32 radius=0x14000;
    s16 timer{};u8 phase{};bool impacted{},hitDone{};
    bool step() {
        auto* overlay=gBattleManager->m10_battleOverlay;
        auto* dragon=overlay->m18_dragon;
        if(!dragon || !overlay->m8_gridTask)return false;
        switch(phase) {
        case 0:
            if(position[1].asS32()<0xd000) {
                phase=1;impacted=true;hitDone=true;
                position[1]=lagi::formationSubtract(position[1].asS32(),0xd000);
                auto& grid=*overlay->m8_gridTask;
                grid.m28[1]=lagi::formationAdd(grid.m28[1].asS32(),0x1000);
                const auto impulse=lagi::formationAdd(static_cast<s32>(performModulo2(0x2d82d8,randomNumber())),-0x16c16c);
                auto angle=lagi::formationAdd(grid.m84_cameraRotationDelta[0].asS32(),lagi::formationAdd(impulse,impulse));
                if(angle>=0x16c16c)angle=0x16c16c;else if(angle<=-0x16c16c)angle=-0x16c16c;
                grid.m84_cameraRotationDelta[0]=angle;playSystemSoundEffect(0x6a);
                acceleration.zeroize();velocity.zeroize();
            } else {
                for(unsigned i=0;i<3;++i) {
                    velocity[i]=lagi::formationAdd(velocity[i].asS32(),acceleration[i].asS32());
                    position[i]=lagi::formationAdd(lagi::formationAdd(position[i].asS32(),
                        overlay->m4_battleEngine->m1A0_battleAutoScrollDelta[i].asS32()),velocity[i].asS32());
                    rotation[i]=lagi::formationAdd(rotation[i].asS32(),angularVelocity[i].asS32());
                }
            }
            break;
        case 1:
            stepAnimation(&models[1]);
            if(static_cast<s16>(models[1].m16_previousAnimationFrame)>=
                int(models[1].m30_pCurrentAnimation?models[1].m30_pCurrentAnimation->m4_numFrames:0)-1) {
                timer=0;phase=2;velocity[1]=-0x555;
            }
            break;
        case 2: {
            const auto delta=position-dragon->m8_position;
            if(sqrt_F(dot3_FP(&delta,&delta)).asS32()>=0x200000)getTask()->markFinished();
            const auto old=timer;timer=lagi::gigralyphSignedWord(timer+1);
            if(old>150)getTask()->markFinished();
            for(unsigned i=0;i<3;++i)position[i]=lagi::formationAdd(position[i].asS32(),velocity[i].asS32());
            break;
        }
        default:break;
        }
        if(!hitDone) {
            sVec3_FP view,contact;transformAndAddVecByCurrentMatrix(&position,&view);
            if(lagiBattleViewContactPoint(view,radius,dragon->m8C.m40,dragon->m8C.m4C,contact)) {
                applyDamageToDragon(dragon->m8C,48+performModulo2(5,randomNumber()),contact,3,velocity,0);
                hitDone=true;
            }
        }
        if(phase>=1) {
            auto dust=readGigralyphVector(position);dust[1]=0;
            dust[0]=lagi::formationAdd(dust[0],lagi::formationAdd(performModulo2(0x1e000,randomNumber()),-0xf000));
            dust[2]=lagi::formationAdd(dust[2],lagi::formationAdd(performModulo2(0x1e000,randomNumber()),-0xf000));
            if(!spawnGigraParticle(this,{dust,{},10}))return false;
        }
        return true;
    }
    static void Update(LagiGigralyphFallingObject* self) {
        if(!self->step()){self->actor->shared->fault=true;self->getTask()->markFinished();}
    }
    static void Draw(LagiGigralyphFallingObject* self) {
        pushCurrentMatrix();translateCurrentMatrix(self->position);rotateCurrentMatrixYXZ(self->rotation);
        auto& model=self->models[self->impacted?1:0];model.m18_drawFunction(&model);popMatrix();
    }
    static TypedTaskDefinition* getTypedTaskDefinition() {
        static TypedTaskDefinition definition={nullptr,&Update,&Draw,nullptr};return &definition;
    }
};
bool spawnGigralyphFallingObject(LagiGigralyphLargeActor* actor,const sVec3_FP* anchor,unsigned location) {
    if(!actor || !anchor || location>8 || dramAllocatorEnd.size()<=8)return false;
    auto* resource=dramAllocatorEnd[8].mC_fileBundle;
    if(!resource || !resource->m0_fileBundle || !resource->m4_vd1Allocation)return false;
    auto* task=createSubTaskWithCopy<LagiGigralyphFallingObject>(actor);if(!task)return true;
    lagi::tasks::register_work_area_disposer(task,[](void* p){delete static_cast<LagiGigralyphFallingObject*>(p);});
    task->actor=actor;task->m0_fileBundle=resource->m0_fileBundle;task->m4_vd1Allocation=resource->m4_vd1Allocation;
    constexpr s32 grid[9][2]={{0,0},{-0x20000,-0x20000},{0,-0x20000},{0x20000,-0x20000},
        {-0x20000,0},{0x20000,0},{-0x20000,0x20000},{0,0x20000},{0x20000,0x20000}};
    sVec3_FP offset;
    if(location) {
        offset[0]=lagi::formationAdd(lagi::formationAdd(static_cast<s32>(randomNumber()&0x3ffffu),grid[location][0]),-0x20000);
        offset[2]=lagi::formationAdd(lagi::formationAdd(static_cast<s32>(randomNumber()&0x3ffffu),grid[location][1]),-0x20000);
    }
    offset[1]=0x64000;
    task->angularVelocity[1]=lagi::formationAdd(performModulo2(0x5b05b0,randomNumber()),-0x2d82d8);
    task->rotation[0]=lagi::formationAdd(performModulo2(0xe38e38,randomNumber()),-0x71c71c);
    task->rotation[2]=lagi::formationAdd(performModulo2(0xe38e38,randomNumber()),-0x71c71c);
    task->velocity[1]=lagi::formationAdd(static_cast<s32>(randomNumber()&0x1fffu),-0x4000);
    task->acceleration[1]=-176;
    for(unsigned i=0;i<3;++i)task->position[i]=lagi::formationAdd((*anchor)[i].asS32(),offset[i].asS32());
    for(unsigned i=0;i<2;++i) {
        const auto ea=0x060AFE7C+12*i;
        const auto hierarchyKey=readSaturnU16(g_BTL_A5_2->getSaturnPtr(ea));
        const auto poseKey=readSaturnU16(g_BTL_A5_2->getSaturnPtr(ea+2));
        const auto animationKey=i?readSaturnU16(g_BTL_A5_2->getSaturnPtr(ea+4)):0;
        auto* bundle=task->m0_fileBundle;auto* hierarchy=bundle->getModelHierarchy(hierarchyKey);
        if(!hierarchy){task->getTask()->markFinished();return false;}
        const auto bones=hierarchy->countNumberOfBones();auto* pose=bundle->getStaticPose(poseKey,bones);
        auto* animation=animationKey?bundle->getAnimation(animationKey):nullptr;
        if(!bones || !pose || pose->m0_bones.size()!=bones || (animationKey&&(!animation||animation->m2_numBones!=bones)) ||
            !init3DModelRawData(task,&task->models[i],0,bundle,hierarchyKey,animation,pose,nullptr,nullptr)) {
            task->getTask()->markFinished();return false;
        }
        stepAnimation(&task->models[i]);
    }
    return true;
}
