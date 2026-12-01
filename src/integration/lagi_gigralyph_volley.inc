// BTL_A5_2 0605701C factory / 060571BC monitor Update.
struct LagiGigralyphVolley : s_workAreaTemplateWithCopy<LagiGigralyphVolley> {
    LagiGigralyphLargeActor* actor{};
    std::array<LagiGigralyphVolleyProjectile*,4> shots{};
    s16 completed{},recovery{},timeout=180;u8 phase{};
    static void Update(LagiGigralyphVolley* self) {
        auto* engine=gBattleManager->m10_battleOverlay->m4_battleEngine;
        switch(self->phase) {
        case 0:self->phase=1;break;
        case 1:
            if(battleEngine_isPlayerTurnActive())return;
            if(self->completed>=4){self->completed=0;self->phase=6;break;}
            self->timeout=lagi::gigralyphSignedWord(self->timeout-1);
            if(self->timeout<0) {
                battleEngine_SetBattleMode(eBattleModes::m7);self->phase=3;
                for(unsigned i=4;i>0;--i) {
                    auto*& shot=self->shots[i-1];
                    if(shot && !shot->getTask()->isFinished())shot->flags|=0x08000000;
                    else shot=nullptr;
                }
            }
            break;
        case 2:case 4:break;
        case 3:
            if(self->completed>=4) {
                engine->m188_flags.m100_attackAnimationFinished=1;self->phase=6;
                battleEngine_FlagQuadrantBitForAttack(15);
            }
            break;
        case 6: {
            const auto old=self->recovery;self->recovery=lagi::gigralyphSignedWord(old+1);
            if(old>30) {
                self->actor->shared->fd=0;battleEngine_FlagQuadrantBitForSafety(0);
                self->getTask()->markFinished();
            }
            break;
        }
        default:self->phase=6;break;
        }
    }
    static TypedTaskDefinition* getTypedTaskDefinition() {
        static TypedTaskDefinition definition={nullptr,&Update,nullptr,nullptr};return &definition;
    }
};
bool createGigralyphVolleyProjectile(LagiGigralyphVolley* monitor,unsigned index,unsigned form) {
    auto* actor=monitor->actor;auto* bundle=monitor->m0_fileBundle;
    auto* task=createSubTaskWithCopy<LagiGigralyphVolleyProjectile>(monitor);
    if(!task)return true; // Preserve missing-child timeout behavior, never invent completion.
    lagi::tasks::register_work_area_disposer(task,[](void* p){delete static_cast<LagiGigralyphVolleyProjectile*>(p);});
    monitor->shots[index]=task;task->handle=&monitor->shots[index];task->completed=&monitor->completed;task->actor=actor;
    task->source=&actor->groups[3].records[0].m10_position;
    task->dragonTarget=&gBattleManager->m10_battleOverlay->m18_dragon->m8C;
    task->dragonPosition=getBattleTargetablePosition(*task->dragonTarget);
    auto vary=[](u32 range,s32 bias){return lagi::formationAdd(performModulo2(range,randomNumber()),bias);};
    if(form==1) {
        task->offset[0]=vary(0x14000,-0xa000);
        task->offset[2]=lagi::formationSubtract(-0x14000,performModulo2(0xa000,randomNumber()));
        task->offset[1]=lagi::formationAdd(static_cast<s32>(randomNumber()&0x7fffu),-0x4000);
    } else if(form==3) {
        const auto q=gBattleManager->m10_battleOverlay->m4_battleEngine->m22C_dragonCurrentQuadrant;
        task->offset[0]=vary(0x14000,q==1?0x1e000:q==3?-0x32000:-0xa000);
        task->offset[2]=vary(0x14000,q==0?0x1e000:q==2?-0x32000:-0xa000);
        task->offset[1]=lagi::formationAdd(static_cast<s32>(randomNumber()&0x7fffu),-0x8000);
    }
    task->position=*task->source;
    sVec2_FP ignored;computeLookAt(*task->dragonPosition-task->position,ignored);
    task->meshFrame=s16(performModulo2(20,randomNumber()));
    const auto hierarchyKey=readSaturnU16(g_BTL_A5_2->getSaturnPtr(0x060AFD54+2*task->meshFrame));
    const auto poseKey=readSaturnU32(g_BTL_A5_2->getSaturnPtr(0x060AFD7C+4*task->meshFrame));
    auto* hierarchy=bundle->getModelHierarchy(hierarchyKey);if(!hierarchy){task->getTask()->markFinished();return false;}
    const auto bones=hierarchy->countNumberOfBones();auto* pose=bundle->getStaticPose(poseKey,bones);
    if(!bones || !pose || pose->m0_bones.size()!=bones){task->getTask()->markFinished();return false;}
    // Draw swaps the original twenty hierarchy indices over this one native pose.
    for(unsigned i=0;i<20;++i) {
        auto* frame=bundle->getModelHierarchy(readSaturnU16(g_BTL_A5_2->getSaturnPtr(0x060AFD54+2*i)));
        if(!frame || frame->countNumberOfBones()!=bones){task->getTask()->markFinished();return false;}
    }
    task->model.m_hotpointBundles.emplace_back(g_BTL_A5_2->getSaturnPtr(0x060AF7F8));
    auto* points=&task->model.m_hotpointBundles.back();
    if(!points->getData(bones) || !init3DModelRawData(task,&task->model,0,bundle,hierarchyKey,nullptr,pose,nullptr,points)) {
        task->getTask()->markFinished();return false;
    }
    stepAnimation(&task->model);
    initTargetable(&task->target,task,&task->targetPosition,0x1000,0xf0000000u,0,0,10);
    auto* engine=gBattleManager->m10_battleOverlay->m4_battleEngine;
    for(const auto& e:engine->m49C_enemies)
        if(e.m0_isActive!=-1 && e.m4_targetable==&task->target){task->registered=true;break;}
    if(!task->registered){task->getTask()->markFinished();return false;}
    return true;
}
bool spawnGigralyphVolley(LagiGigralyphLargeActor* actor,unsigned form) {
    if(!actor || !actor->shared || !actor->shared->controller || form>0xff ||
        !actor->groups[3].registered || !actor->m0_fileBundle || !actor->m4_vd1Allocation)return false;
    auto* task=createSubTaskWithCopy<LagiGigralyphVolley>(actor->shared->controller);if(!task)return true;
    lagi::tasks::register_work_area_disposer(task,[](void* p){delete static_cast<LagiGigralyphVolley*>(p);});
    task->actor=actor;task->m0_fileBundle=actor->m0_fileBundle;task->m4_vd1Allocation=actor->m4_vd1Allocation;
    for(unsigned i=0;i<4;++i)if(!createGigralyphVolleyProjectile(task,i,form)){task->getTask()->markFinished();return false;}
    for(unsigned n=0;n<20;++n) {
        const auto x=lagi::formationAdd(static_cast<s32>(randomNumber()&0x1fffu),-0x1000);
        const auto z=lagi::formationAdd(static_cast<s32>(randomNumber()&0x1fffu),-0x1000);
        const lagi::GigraParticleSeed seed{readGigralyphVector(actor->groups[3].records[0].m10_position),
            {lagi::formationAdd(x,x),-0x2000,lagi::formationAdd(z,z)},2};
        if(!spawnGigraParticle(task,seed)){task->getTask()->markFinished();return false;}
    }
    return true;
}
