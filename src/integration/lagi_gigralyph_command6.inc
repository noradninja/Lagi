// BTL_A5_2 0605EC1C normal authored consumption sequence.
void stepCommandCameraAngles() {
    for(unsigned axis=0;axis<3;++axis) {
        cameraEyeRotation[axis]=lagi::formationAdd(cameraEyeRotation[axis].asS32(),cameraEyeVelocity[axis].asS32());
        cameraTargetRotation[axis]=lagi::formationAdd(cameraTargetRotation[axis].asS32(),cameraTargetVelocity[axis].asS32());
    }
}
void updateCenterCommandCamera(s_battleEngine& engine) {
    battleEngineSub1_UpdateSub2(&engine.m418,engine.mC_battleCenter,writeGigralyphVector(command13.camera418),cameraEyeRotation);
    battleEngineSub1_UpdateSub2(&engine.m424,engine.mC_battleCenter,writeGigralyphVector(command13.camera448),cameraTargetRotation);
}
bool stepCommand6(s_battleEngine& engine) {
    auto* overlay=gBattleManager->m10_battleOverlay;
    if(!overlay->m8_gridTask)return false;
    auto stage=[&](unsigned offset) {
        for(unsigned i=0;i<3;++i)
            if(!playDamageAnimation(i+1,readSaturnU16(g_BTL_A5_2->getSaturnPtr(0x060AFEB8+offset+2*i)),false))return false;
        return true;
    };
    auto stepGroups=[&]() {for(unsigned i=1;i<4;++i)stepAnimation(&models[i]);};
    switch(command13.phase) {
    case 0:
        if(!engine.m188_flags.m2000)return true;
        if(!stage(0))return false;
        stepGroups();stepAnimation(&models[0]);
        command13.phase=1;formTimers[0]=0;shared->signal=6;
        battleEngine_enableAttackCamera();sEnemyAttackCamera_updateSub0(1);
        resetCameraReferences(*overlay->m8_gridTask);
        command13.camera418={0,0,-0x46000};command13.camera448={0,-0xa000,-0x28000};
        cameraEyeRotation={-0xe38e38,0x4000000,0};cameraTargetRotation.zeroize();
        cameraEyeVelocity={0x1ef29,-0x452d4,0};cameraTargetVelocity.zeroize();
        updateCenterCommandCamera(engine);
        battleEngine_setDesiredCameraPositionPointer(&engine.m424);
        battleEngine_setCurrentCameraPositionPointer(&engine.m418);
        battleEngine_resetCameraInterpolation();return true;
    case 1:
        stepCommandCameraAngles();updateCenterCommandCamera(engine);
        formTimers[0]=lagi::gigralyphSignedWord(formTimers[0]+1);
        if(formTimers[0]>=86){command13.phase=2;formTimers[0]=0;shared->route=2;}
        stepGroups();stepAnimation(&models[0]);return true;
    case 2:
        stepCommandCameraAngles();updateCenterCommandCamera(engine);
        formTimers[0]=lagi::gigralyphSignedWord(formTimers[0]+1);
        if(formTimers[0]>=86) {
            if(!stage(8))return false;
            command13.phase=3;formTimers[0]=0;
        }
        stepGroups();stepAnimation(&models[0]);return true;
    case 3:
        stepCommandCameraAngles();updateCenterCommandCamera(engine);
        formTimers[0]=lagi::gigralyphSignedWord(formTimers[0]+1);
        if(formTimers[0]>=86) {
            if(!stage(16))return false;
            command13.phase=4;formTimers[0]=0;
        }
        if(formTimers[0]==65) {
            shared->signal=5;playSystemSoundEffect(0x73);battleEngine_displayAttackName(14,30,0);
            sVec3_FP angular;
            for(unsigned axis=0;axis<3;++axis)
                angular[axis]=lagi::formationAdd(static_cast<s32>(performModulo2(0x16c16c,randomNumber())),-0xb60b6);
            // Native06084C14 rotation impulse: additive with per-axis clamp.
            auto& delta=overlay->m8_gridTask->m84_cameraRotationDelta;
            for(unsigned axis=0;axis<3;++axis) {
                auto v=lagi::formationAdd(delta[axis].asS32(),angular[axis].asS32());
                if(v>=0x16c16c)v=0x16c16c;else if(v<=-0x16c16c)v=-0x16c16c;
                delta[axis]=v;
            }
        }
        stepGroups();return true;
    case 4:
        stepCommandCameraAngles();updateCenterCommandCamera(engine);
        formTimers[0]=lagi::gigralyphSignedWord(formTimers[0]+1);
        if(formTimers[0]>=90){command13.phase=6;formTimers[0]=0;}
        stepGroups();return true;
    case 6:
        // Original keeps camera references alive for the controller handoff.
        updateCenterCommandCamera(engine);finishCommand();return true;
    default:return true;
    }
}
