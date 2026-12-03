// BTL_A5_2 0605F888/0605FEA4: identical native later-form state machines
// with separate authored animation/text/default-core and danger selections.
bool stepLaterFormTransition(s_battleEngine& engine,bool third) {
    auto* overlay=gBattleManager->m10_battleOverlay;if(!overlay->m8_gridTask)return false;
    flags|=0x10;
    switch(command13.phase) {
    case 0:
        if(!engine.m188_flags.m2000)break;
        command13.phase=1;formTimers[0]=0;modelVariant=shared->fa;
        if(!setFormDragonAltitudes(engine,modelVariant))return false;
        battleEngine_displayAttackName(third?(modelVariant==4?5:3):(modelVariant==3?4:5),30,0);
        {
        const u32 transitions=third?(modelVariant==4?0x060AF950:0x060AF930):(modelVariant==3?0x060AF920:0x060AF940);
        for(unsigned i=4;i>0;--i)
            if(!playDamageAnimationTable(i,transitions+4*(i-1),false))return false;
        if(!playDamageAnimationTable(0,third?(modelVariant==4?0x060AFE58:0x060AFE50):(modelVariant==3?0x060AFE4C:0x060AFE54),false))return false;
        }
        playSystemSoundEffect(0x75);
        battleEngine_enableAttackCamera();sEnemyAttackCamera_updateSub0(1);resetCameraReferences(*overlay->m8_gridTask);
        command13.camera418={0,0,-0x3c000};command13.camera448={};
        cameraEyeRotation={0x1555555,0x2000000,0};cameraTargetRotation.zeroize();
        cameraEyeVelocity={-0x369d0,-0x51eb8,0};cameraTargetVelocity.zeroize();
        updateCenterCommandCamera(engine);
        battleEngine_setDesiredCameraPositionPointer(&engine.m424);battleEngine_setCurrentCameraPositionPointer(&engine.m418);battleEngine_resetCameraInterpolation();
        break;
    case 1:
        stepCommandCameraAngles();updateCenterCommandCamera(engine);
        morphWeight=lagi::formationSubtract(morphWeight,0x28f);
        if(morphWeight<=0) {
            morphWeight=0;command13.phase=2;formTimers[0]=0;
            engine.m1AC_battleAutoScrollDeltaBackup[2]=engine.m1A0_battleAutoScrollDelta[2];
            if(!updateFormBattleMotion(engine))return false;
        } else {
            if(!updateFormBattleMotion(engine))return false;
            if(!formTimers[0] && animationComplete(4)) {
                formTimers[0]=1;
                for(unsigned i=4;i>0;--i) {
                    const auto table=readSaturnU32(g_BTL_A5_2->getSaturnPtr(0x060AF9E4+4*(i-1)));
                    if(!playDamageAnimationTable(i,table+4*modelVariant,false))return false;
                }
                if(!playDamageAnimationTable(0,modelVariant==4?0x060AFE44:(third?0x060AFE38:0x060AFE40),false))return false;
            }
        }
        break;
    case 2: {
        stepCommandCameraAngles();updateCenterCommandCamera(engine);
        const auto old=formTimers[0];formTimers[0]=lagi::gigralyphSignedWord(old+1);
        if(old<=10)break;
        if(!replaceFormHotpoints(modelVariant))return false;
        morphWeight=0x10000;command13.phase=3;formTimers[0]=0;modelForm=modelVariant;
        if(modelForm==4) {
            if(meter)return false;
            meter=createEnemyLifeMeterTask(&meterAnchor,0,&shared->largeHP,27);if(!meter)return false;
            mainDamageMeterRetired=false;
            battleEngine_FlagQuadrantBitForSafety(0xe);battleEngine_FlagQuadrantBitForDanger(1);
        } else {battleEngine_FlagQuadrantBitForSafety(4);battleEngine_FlagQuadrantBitForDanger(third?1:0);}
        battleEngine_restoreCameraDefault();battleEngine_resetBattleCameraPreset();resetCameraReferences(*overlay->m8_gridTask);
        flags&=~0x40000000u;break;
    }
    case 3:engine.m188_flags.m2_needToSortEnemiesByDistanceFromDragon=1;finishCommand();break;
    default:break;
    }
    stepAllFormAnimations();return true;
}

bool stepSecondFormTransition(s_battleEngine& engine) {return stepLaterFormTransition(engine,false);}
bool stepThirdFormTransition(s_battleEngine& engine) {return stepLaterFormTransition(engine,true);}
