// BTL_A5_2 commands 8 (0605E794) and 11 (060604E0).
// Share camera mechanics, retain their distinct authored cadence/count/masks.
bool stepProjectileCommand(s_battleEngine& engine,bool command11) {
    auto* overlay=gBattleManager->m10_battleOverlay;
    if(!overlay->m8_gridTask || !overlay->m18_dragon)return false;
    auto camera=[&](bool followDragon) {
        const auto eyeOffset=writeGigralyphVector(command13.camera418);
        const auto targetOffset=writeGigralyphVector(command13.camera448);
        if(command13.phase==2) {
            // Original phase 2 updates target before eye; neither angle advances.
            battleEngineSub1_UpdateSub2(&engine.m424,followDragon?overlay->m18_dragon->m8_position:meterAnchor,targetOffset,cameraTargetRotation);
            battleEngineSub1_UpdateSub2(&engine.m418,meterAnchor,eyeOffset,cameraEyeRotation);
        } else {
            battleEngineSub1_UpdateSub2(&engine.m418,meterAnchor,eyeOffset,cameraEyeRotation);
            battleEngineSub1_UpdateSub2(&engine.m424,meterAnchor,targetOffset,cameraTargetRotation);
        }
    };
    switch(command13.phase) {
    case 0:
        if(!engine.m188_flags.m2000)return true;
        battleEngine_displayAttackName(command11?12:16,30,0);
        completedProjectiles=0;command13.phase=1;formTimers[0]=0;
        formTimers[1]=formTimers[2]=command11?(modelVariant==4?10:8):4;
        battleEngine_enableAttackCamera();sEnemyAttackCamera_updateSub0(1);
        resetCameraReferences(*overlay->m8_gridTask);
        command13.camera418=engine.m22C_dragonCurrentQuadrant==2?
            lagi::GigralyphVec{0,0x14000,-0x50000}:lagi::GigralyphVec{0,0x28000,-0x3c000};
        command13.camera448={0,0xa000,-0x14000};
        cameraEyeRotation.zeroize();cameraTargetRotation.zeroize();
        cameraEyeVelocity.zeroize();cameraTargetVelocity.zeroize();cameraEyeVelocity[0]=-0x5b05b;
        camera(false);
        battleEngine_setDesiredCameraPositionPointer(&engine.m424);
        battleEngine_setCurrentCameraPositionPointer(&engine.m418);
        battleEngine_resetCameraInterpolation();return true;
    case 1: {
        if(cameraEyeRotation[0].asS32()<=-0x2aaaaaa)cameraEyeVelocity[0]=0;
        stepCommandCameraAngles();camera(false);
        const auto old=formTimers[0];formTimers[0]=lagi::gigralyphSignedWord(old+1);
        if(old<=(command11?2:5))return true;
        formTimers[0]=0;
        const auto remaining=formTimers[1];formTimers[1]=lagi::gigralyphSignedWord(remaining-1);
        if(remaining>0) {
            if(!groups[0].registered)return false;
            return spawnGigralyphProjectile(this,&groups[0].records[0].m10_position,&overlay->m18_dragon->m8C,command11?1:0);
        }
        command13.phase=2;formTimers[1]=0;return true;
    }
    case 2: {
        const auto old=formTimers[0];formTimers[0]=lagi::gigralyphSignedWord(old+1);
        if(old>=50){command13.camera448[1]=0;command13.camera448[2]=-0xa000;}
        camera(old>=50);
        if(completedProjectiles<formTimers[2])return true;
        completedProjectiles=0;if(!command11)formTimers[0]=0;command13.phase=3;
        battleEngine_FlagQuadrantBitForAttack(command11?4:14);
        battleEngine_restoreCameraDefault();battleEngine_resetBattleCameraPreset();
        resetCameraReferences(*overlay->m8_gridTask);return true;
    }
    case 3:finishCommand();return true;
    default:return true;
    }
}
bool stepCommand8(s_battleEngine& engine){return stepProjectileCommand(engine,false);}
bool stepCommand11(s_battleEngine& engine){return stepProjectileCommand(engine,true);}
