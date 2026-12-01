// BTL_A5_2 06061886: death camera, descent, animation and retreat.
void updateDeathCamera(s_battleEngine& engine) {
    battleEngineSub1_UpdateSub2(&engine.m418,engine.mC_battleCenter,
        writeGigralyphVector(command13.camera418),cameraEyeRotation);
    battleEngineSub1_UpdateSub2(&engine.m424,meterAnchor,
        writeGigralyphVector(command13.camera448),cameraTargetRotation);
}
bool emitDeathEffects() {
    return lagi::emitGigralyphDeath(
        [&](unsigned group){return groups[group].registered;},
        [&](unsigned group,unsigned point){return readGigralyphVector(groups[group].records[point].m10_position);},
        [](){return randomNumber();},[](u32 n,u32 r){return performModulo2(n,r);},
        [&](const lagi::GigraParticleSeed& seed){return spawnGigraParticle(this,seed);});
}
void deathCameraImpulse(s32 range,s32 bias) {
    auto& delta=gBattleManager->m10_battleOverlay->m8_gridTask->m84_cameraRotationDelta;
    for(unsigned axis=0;axis<3;++axis) {
        auto v=lagi::formationAdd(delta[axis].asS32(),
            lagi::formationAdd(static_cast<s32>(performModulo2(range,randomNumber())),bias));
        if(v>=0x16c16c)v=0x16c16c;else if(v<=-0x16c16c)v=-0x16c16c;
        delta[axis]=v;
    }
}
bool stepCommand15(s_battleEngine& engine) {
    auto* overlay=gBattleManager->m10_battleOverlay;
    if(!overlay->m8_gridTask || !overlay->mC_targetSystem)return false;
    formTimers[2]=lagi::gigralyphSignedWord(formTimers[2]+1);
    switch(command13.phase) {
    case 0:
        altitudeTween.mC_startValue[1]=0;
        altitudeTween.m24_targetValue[1]=lagi::formationSubtract(
            overlay->mC_targetSystem->m204_cameraMaxAltitude,engine.mC_battleCenter[1].asS32());
        altitudeTween.m38_interpolationLength=200;vec2FPInterpolator_Init(&altitudeTween);
        command13.phase=1;
        battleEngine_enableAttackCamera();sEnemyAttackCamera_updateSub0(1);
        resetCameraReferences(*overlay->m8_gridTask);
        command13.camera418={0,0x19000,-0x32000};command13.camera448={};
        cameraEyeRotation.zeroize();cameraEyeRotation[1]=0x4000000;
        cameraEyeVelocity.zeroize();cameraEyeVelocity[1]=0x51eb8;
        cameraTargetRotation.zeroize();cameraTargetVelocity.zeroize();
        updateDeathCamera(engine);
        battleEngine_setDesiredCameraPositionPointer(&engine.m424);
        battleEngine_setCurrentCameraPositionPointer(&engine.m418);
        battleEngine_resetCameraInterpolation();return true;
    case 1:
        stepCommandCameraAngles();updateDeathCamera(engine);
        if(!emitDeathEffects())return false;
        if(vec2FPInterpolator_Step(&altitudeTween)) {
            for(unsigned i=4;i>0;--i)
                if(!playDamageAnimationTable(i,0x060AF970+4*(i-1),false))return false;
            if(!playDamageAnimationTable(0,0x060AFE60,false))return false;
            formTimers[0]=60;command13.phase=2;cameraEyeRotation[1]=0x8000000;
            // Original 06073C48 uses the shared native formation dialogue task.
            createSubTaskWithArg<sFormationIntroEffectTask>(this,g_BTL_A5_2->getSaturnPtr(0x060B0920));
            playSystemSoundEffect(0x6a);formTimers[2]=0;playSystemSoundEffect(0x6b);
            deathCameraImpulse(0x16c16c,-0xb60b6);
        }
        motion.desired[1]=altitudeTween.m0_currentValue[1].asS32();return true;
    case 2:
    case 3: {
        if(formTimers[2]>110){formTimers[2]=0;playSystemSoundEffect(0x6a);}
        stepCommandCameraAngles();updateDeathCamera(engine);
        if(!emitDeathEffects())return false;
        const bool retreat=command13.phase==3;
        if(!retreat) {
            formTimers[0]=lagi::gigralyphSignedWord(formTimers[0]-1);
            if(formTimers[0]<0){formTimers[0]=0;command13.phase=3;}
        } else {
            motion.desired[2]=lagi::formationAdd(motion.desired[2],0x2000);
            if(motion.desired[2]>=0x280000) {
                shared->signal=0xff;command13.phase=4;
                battleEngine_restoreCameraDefault();battleEngine_resetBattleCameraPreset();
                resetCameraReferences(*overlay->m8_gridTask);
            }
        }
        if(formTimers[2]%5==0)
            deathCameraImpulse(retreat?0xb60b6:0x16c16c,retreat?-0x5b05b:-0xb60b6);
        return true;
    }
    case 4:finishCommand();return true;
    default:return true;
    }
}
