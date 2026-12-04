// BTL_A5_2 0605F370, command7 while controller F9=1.
bool stepFirstFormTransition(s_battleEngine& engine) {
    auto* overlay=gBattleManager->m10_battleOverlay;
    if(!overlay->m8_gridTask)return largeFailure("form2.grid");
    flags|=0x10;stepCommandCameraAngles();updateCenterCommandCamera(engine);
    switch(command13.phase) {
    case 0: {
        const auto old=formTimers[0];formTimers[0]=lagi::gigralyphSignedWord(old+1);
        if(old<=10)break;
        command13.phase=1;formTimers[0]=0;engine.m230=2;
        battleEngine_displayAttackName(3,30,0);modelVariant=shared->fa;
        if(!setFormDragonAltitudes(engine,modelVariant))return largeFailure("form2.altitudes");
        for(unsigned i=4;i>0;--i)if(!playDamageAnimationTable(i,0x060AF910+4*(i-1),false))return largeFailure("form2.transition-animation");
        playSystemSoundEffect(0x75);
        command13.camera418[2]=-0x3c000;command13.camera448[1]=command13.camera448[2]=0;
        cameraEyeRotation[0]=0x1555555;cameraEyeRotation[1]=0x2aaaaaa;
        cameraEyeVelocity[0]=-0x369d0;cameraEyeVelocity[1]=-0x6d3a0;
        updateCenterCommandCamera(engine);
        battleEngine_setDesiredCameraPositionPointer(&engine.m424);
        battleEngine_setCurrentCameraPositionPointer(&engine.m418);
        battleEngine_resetCameraInterpolation();break;
    }
    case 1:
        morphWeight=lagi::formationSubtract(morphWeight,0x28f);
        if(morphWeight<=0) {
            morphWeight=0;command13.phase=2;formTimers[0]=0;
            engine.m1AC_battleAutoScrollDeltaBackup[2]=engine.m1A0_battleAutoScrollDelta[2];
            // 0605F658/670 -> actor+29C, consumed by angular spring 06059FDC.
            rotationOffset[0]=lagi::blendTwoModelLong(morphWeight,0,-0x1c71c71,0);
            if(!updateFormBattleMotion(engine))return largeFailure("form2.motion");
        } else {
            // 0605F658/670 -> actor+29C, consumed by angular spring 06059FDC.
            rotationOffset[0]=lagi::blendTwoModelLong(morphWeight,0,-0x1c71c71,0);
            if(!updateFormBattleMotion(engine))return largeFailure("form2.motion");
            if(!formTimers[0] && animationComplete(4)) {
                formTimers[0]=1;
                for(unsigned i=4;i>0;--i) {
                    const auto table=readSaturnU32(g_BTL_A5_2->getSaturnPtr(0x060AF9E4+4*(i-1)));
                    if(!playDamageAnimationTable(i,table+4*modelVariant,false))return largeFailure("form2.idle-animation");
                }
                if(!playDamageAnimationTable(0,0x060AFE38,false))return largeFailure("form2.core-animation");
            }
        }
        break;
    case 2: {
        const auto old=formTimers[0];formTimers[0]=lagi::gigralyphSignedWord(old+1);
        if(old>10) {
            if(!replaceFormHotpoints(modelVariant))return largeFailure("form2.hotpoints");
            // Original 0605F7DA/EE replaces the old handles unconditionally.
            // Keep dragon-owned old meters safe without awarding a defeat.
            if(!retireSupersededFormMeter(meter) ||
               !retireSupersededFormMeter(auxiliaryMeter))return largeFailure("form2.old-meter");
            morphWeight=0x10000;command13.phase=3;formTimers[0]=0;modelForm=modelVariant;
            meter=createEnemyLifeMeterTask(&meterAnchor,0,&shared->largeHP,25);
            if(!meter)return largeFailure("form2.meter25");
            auxiliaryMeter=createEnemyLifeMeterTask(&meterAnchor,0,&shared->largeHP,26);
            if(!auxiliaryMeter)return largeFailure("form2.meter26");
            mainDamageMeterRetired=auxDamageMeterRetired=false;
            battleEngine_FlagQuadrantBitForSafety(4);battleEngine_FlagQuadrantBitForDanger(1);
            battleEngine_restoreCameraDefault();battleEngine_resetBattleCameraPreset();resetCameraReferences(*overlay->m8_gridTask);
            flags&=~0x40000000u;
        }
        // 06062140 then 060620B8: the authored double step is retained.
        for(unsigned i=4;i>0;--i)updateAndInterpolateAnimation(&models[i]);
        stepAnimation(&models[0]);break;
    }
    case 3:
        engine.m188_flags.m2_needToSortEnemiesByDistanceFromDragon=1;finishCommand();break;
    default:break;
    }
    stepAllFormAnimations();return true;
}
