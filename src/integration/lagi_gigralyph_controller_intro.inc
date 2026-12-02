// 06055774: authored intro camera/dialogue, not a skipped battle intro.
// Parent Update precedes child Update/Delete in the Vita task scheduler.
// Observe the finished child while still linked, never dereference a stale
// borrowed work area after the scheduler unlinks its task.
s_task* findIntroDialogueTask() {
    if(!introDialogue)return nullptr;
    for(auto* child=getTask()->m4_pSubTask;child;child=child->m0_pNextTask)
        if(child->getWorkArea()==introDialogue)return child;
    return nullptr;
}
void resetControllerCameraReferences(s_battleGrid& grid) {
    grid.mE4_currentCameraReferenceCenter=grid.m134_desiredCameraPosition;
    grid.mF0_currentCameraReferenceForward=grid.m140_desiredCameraTarget;
    grid.m108_deltaCameraPosition.zeroize();grid.m114_deltaCameraTarget.zeroize();
}
void clearControllerCamera() {
    introEyeOffset.zeroize();introEyeVelocity.zeroize();
    introEyeRotation.zeroize();introEyeAngularVelocity.zeroize();
    introTargetOffset.zeroize();introTargetVelocity.zeroize();
    introTargetRotation.zeroize();introTargetAngularVelocity.zeroize();
}
void advanceControllerAngles(sVec3_FP& angle,const sVec3_FP& velocity) {
    for(unsigned axis=0;axis<3;++axis)angle[axis]=lagi::formationAdd(angle[axis].asS32(),velocity[axis].asS32());
}
bool stepControllerIntro(s_battleEngine& engine) {
    auto* overlay=gBattleManager->m10_battleOverlay;
    if(!overlay->m8_gridTask || !overlay->m18_dragon || !small || shared.smallRetired)return false;
    auto targetDragon=[&] {
        battleEngineSub1_UpdateSub2(&engine.m424,overlay->m18_dragon->m8_position,introTargetOffset,introTargetRotation);
    };
    auto targetSmall=[&] {
        battleEngineSub1_UpdateSub2(&engine.m418,small->meterAnchor,introEyeOffset,introEyeRotation);
        battleEngineSub1_UpdateSub2(&engine.m424,small->meterAnchor,introTargetOffset,introTargetRotation);
    };
    switch(shared.introPhase) {
    case 0:
        if(!engine.m3D0)return true;
        engine.m3D0->clearDeleteMethod();engine.m3D0->getTask()->markFinished();
        engine.m3D0=nullptr;
        battleEngine_restoreCameraDefault();battleEngine_resetBattleCameraPreset();
        resetControllerCameraReferences(*overlay->m8_gridTask);
        introTimers[0]=0;introTimers[1]=0;
        battleEngine_SetBattleMode(static_cast<eBattleModes>(2));++shared.introPhase;
        battleEngine_enableAttackCamera();clearControllerCamera();
        introTargetOffset[2]=-0x32000;
        introTargetRotation[0]=0xaaaaaa;introTargetRotation[1]=0x2000000;
        introTargetAngularVelocity[0]=-0x5b05b;introTargetAngularVelocity[1]=-0x12345;
        targetDragon();battleEngine_setDesiredCameraPositionPointer(&engine.m424);
        battleEngine_resetCameraInterpolation();return true;
    case 1:case 2:case 3:
        advanceControllerAngles(introTargetRotation,introTargetAngularVelocity);targetDragon();
        if(shared.introPhase==1) {
            if(engine.m188_flags.m2000){introTimers[0]=0;introTimers[1]=0;++shared.introPhase;}
            return true;
        }
        if(shared.introPhase==2) {
            if(!engine.m188_flags.m2000)return true;
            introDialogue=createSubTaskWithArg<sFormationIntroEffectTask>(this,g_BTL_A5_2->getSaturnPtr(0x060aefc8));
            if(!introDialogue)return false;
            lagi::tasks::register_work_area_disposer(introDialogue,[](void* p){delete static_cast<sFormationIntroEffectTask*>(p);});
            ++shared.introPhase;return true;
        }
        if(!findIntroDialogueTask())return false;
        if(introDialogue->m3_entryIndex<1)return true;
        introEyeOffset[2]=0x14000;
        introEyeRotation[0]=0;introEyeRotation[1]=0x71c71c7;
        introEyeAngularVelocity[0]=-0x2468a;introEyeAngularVelocity[1]=0xb60b6;
        introTargetOffset.zeroize();introTargetRotation.zeroize();introTargetAngularVelocity.zeroize();
        targetSmall();battleEngine_setCurrentCameraPositionPointer(&engine.m418);
        battleEngine_resetCameraInterpolation();shared.introPhase=5;return true;
    case 5: {
        advanceControllerAngles(introEyeRotation,introEyeAngularVelocity);
        if(introEyeRotation[0].asS32()<-0x2000000)introEyeAngularVelocity[0]=0;
        if(introEyeOffset[2].asS32()<0x3c000)
            introEyeOffset[2]=lagi::formationAdd(introEyeOffset[2].asS32(),0x199);
        targetSmall();
        auto* task=findIntroDialogueTask();
        if(!task)return false; // missed/aborted dialogue is not a completed intro
        if(!task->isFinished())return true;
        introDialogue=nullptr;battleEngine_restoreCameraDefault();
        engine.m188_flags.m100_attackAnimationFinished=1;++shared.introPhase;return true;
    }
    case 6:displayFormationName(0,1,11);++shared.introPhase;return true;
    case 7:mode=1;shared.introPhase=0;return true;
    default:return true;
    }
}
