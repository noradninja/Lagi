// BTL_A5_2 0605E196: authored altitude return, distinct from command 3.
bool stepCommand5(s_battleEngine& engine) {
    auto* overlay=gBattleManager->m10_battleOverlay;
    const auto quadrant=unsigned(engine.m22C_dragonCurrentQuadrant);
    if(!overlay->m8_gridTask || !overlay->m18_dragon || !overlay->mC_targetSystem || quadrant>=4)return false;
    auto camera=[&]() {
        battleEngineSub1_UpdateSub2(&engine.m418,overlay->m18_dragon->m8_position,
            writeGigralyphVector(command13.camera418),cameraEyeRotation);
        battleEngineSub1_UpdateSub2(&engine.m424,meterAnchor,
            writeGigralyphVector(command13.camera448),cameraTargetRotation);
    };
    switch(command13.phase) {
    case 0:
        if(!engine.m188_flags.m2000)return true;
        command13.phase=1;formTimers[0]=0;playSystemSoundEffect(0x68);flags&=~0x80u;
        altitudeTween.mC_startValue[1]=engine.m270_enemyAltitude[1];
        altitudeTween.m24_targetValue[1]=lagi::formationAdd(overlay->mC_targetSystem->m204_cameraMaxAltitude,
            readSaturnS32(g_BTL_A5_2->getSaturnPtr(0x060AFDEC+4*quadrant)));
        altitudeTween.m38_interpolationLength=30;vec2FPInterpolator_Init(&altitudeTween);
        // 0605E288/2AE write +29C, the relative pitch, not linear velocity.
        if(modelForm==1)rotationOffset[0]=-0x1c71c71;
        else if(modelForm==2)rotationOffset[0]=0;
        battleEngine_FlagQuadrantBitForDanger(0);
        battleEngine_enableAttackCamera();sEnemyAttackCamera_updateSub0(1);
        resetCameraReferences(*overlay->m8_gridTask);
        command13.camera418={0,lagi::formationAdd(lagi::formationSubtract(
            overlay->mC_targetSystem->m204_cameraMaxAltitude,engine.mC_battleCenter[1].asS32()),0x1e000),0};
        command13.camera448={};cameraEyeRotation.zeroize();cameraTargetRotation.zeroize();
        cameraEyeOffsetVelocity=FP_Div(lagi::formationSubtract(0,command13.camera418[1]),0x3c0000).asS32();
        camera();battleEngine_setDesiredCameraPositionPointer(&engine.m424);
        battleEngine_setCurrentCameraPositionPointer(&engine.m418);
        battleEngine_resetCameraInterpolation();return true;
    case 1:
        command13.camera418[1]=lagi::formationAdd(command13.camera418[1],cameraEyeOffsetVelocity);
        camera();
        if(modelForm==1 || modelForm==2) {
            if(vec2FPInterpolator_Step(&altitudeTween)) {
                playSystemSoundEffect(0x68);command13.phase=2;
                // 060599D4 takes OLD altitude, before this pass publishes tween Y.
                for(auto& altitude:engine.m374_perQuadrantEnemyAltitude)altitude=engine.m270_enemyAltitude[1].asS32();
                battleEngine_FlagQuadrantBitForSafety(modelForm==1?0:4);
                battleEngine_FlagQuadrantBitForDanger(modelForm==1?0:1);
                battleEngine_restoreCameraDefault();battleEngine_resetBattleCameraPreset();
                resetCameraReferences(*overlay->m8_gridTask);
            } else if(engine.m270_enemyAltitude[1].asS32()>0)flags&=~0x80u;
            engine.m270_enemyAltitude[1]=altitudeTween.m0_currentValue[1];
        }
        // Original emits type 11 at a selected on/below-plane target, with
        // neither the generic ground emitter's X/Z jitter nor extra RNG.
        for(unsigned group=0;group<4;++group) {
            const auto count=groups[group].registered;if(!count)return false;
            const auto point=performModulo2(count,randomNumber());
            auto position=readGigralyphVector(groups[group].records[point].m10_position);
            if(position[1]>0)continue;
            position[1]=0;
            if(!spawnGigraParticle(this,lagi::GigraParticleSeed{position,{},11}))return false;
        }
        return true;
    case 2:engine.m188_flags.m2_needToSortEnemiesByDistanceFromDragon=1;finishCommand();return true;
    default:return true;
    }
}
