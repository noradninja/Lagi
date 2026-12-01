// BTL_A5_2 0605CE64: native targetable volley setup and orbit camera.
bool stepCommand1(s_battleEngine& engine) {
    auto* overlay=gBattleManager->m10_battleOverlay;
    if(!overlay->m8_gridTask || !groups[3].registered)return false;
    auto camera=[&]() {
        const auto& anchor=groups[3].records[0].m10_position;
        battleEngineSub1_UpdateSub2(&engine.m418,anchor,writeGigralyphVector(command13.camera418),cameraEyeRotation);
        battleEngineSub1_UpdateSub2(&engine.m424,anchor,writeGigralyphVector(command13.camera448),cameraTargetRotation);
    };
    switch(command13.phase) {
    case 0:
        if(!engine.m188_flags.m2000)return true;
        battleEngine_displayAttackName(8,30,0);command13.phase=1;formTimers[0]=0;
        battleEngine_enableAttackCamera();sEnemyAttackCamera_updateSub0(1);
        resetCameraReferences(*overlay->m8_gridTask);
        command13.camera418={};command13.camera448={};
        if(modelVariant==1 || modelVariant==3)command13.camera418={0,modelVariant==3?-0x14000:0,-0x28000};
        cameraEyeRotation.zeroize();cameraTargetRotation.zeroize();cameraEyeVelocity.zeroize();cameraTargetVelocity.zeroize();
        // Native +434 / +440 are YAW and yaw velocity, not pitch.
        cameraEyeRotation[1]=modelVariant==1?-0xe38e38:modelVariant==3?-0x1555555:0;
        cameraEyeVelocity[1]=modelVariant==1?0x5b05b:modelVariant==3?0xb60b6:0;
        camera();battleEngine_setDesiredCameraPositionPointer(&engine.m424);
        battleEngine_setCurrentCameraPositionPointer(&engine.m418);
        battleEngine_resetCameraInterpolation();return true;
    case 1: {
        stepCommandCameraAngles();camera();const auto old=formTimers[0];formTimers[0]=lagi::gigralyphSignedWord(old+1);
        if(old>30) {
            if(!spawnGigralyphVolley(this,modelVariant))return false;
            playSystemSoundEffect(0x66);formTimers[0]=0;command13.phase=2;
        }
        return true;
    }
    case 2: {
        stepCommandCameraAngles();camera();const auto old=formTimers[0];formTimers[0]=lagi::gigralyphSignedWord(old+1);
        if(old>60) {
            battleEngine_restoreCameraDefault();battleEngine_resetBattleCameraPreset();
            resetCameraReferences(*overlay->m8_gridTask);finishCommand();
        }
        return true;
    }
    default:return true;
    }
}
