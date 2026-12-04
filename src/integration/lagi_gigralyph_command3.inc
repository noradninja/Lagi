// BTL_A5_2 0605D7AA: dive/ground-plane attack camera and enemy altitude.
bool stepCommand3(s_battleEngine& engine) {
    auto* overlay=gBattleManager->m10_battleOverlay;
    if(!overlay->m8_gridTask || !overlay->m18_dragon || !overlay->mC_targetSystem)return false;
    switch(command13.phase) {
    case 0:
        if(!engine.m188_flags.m2000)return true;
        battleEngine_displayAttackName(13,30,0);command13.phase=1;formTimers[0]=0;
        altitudeTween.mC_startValue[1]=engine.m270_enemyAltitude[1];
        altitudeTween.m24_targetValue[1]=lagi::formationSubtract(overlay->mC_targetSystem->m204_cameraMaxAltitude,0xa000);
        altitudeTween.m38_interpolationLength=30;vec2FPInterpolator_Init(&altitudeTween);
        rotationOffset[0]=0; // 0605D854 -> actor+29C, pitch offset.
        battleEngine_enableAttackCamera();sEnemyAttackCamera_updateSub0(1);
        resetCameraReferences(*overlay->m8_gridTask);
        command13.camera418={0,0x28000,-0x3c000};command13.camera448={};
        cameraEyeRotation.zeroize();cameraTargetRotation.zeroize();
        cameraEyeVelocity.zeroize();cameraTargetVelocity.zeroize();
        cameraEyeRotation[1]=static_cast<s32>(u32(engine.m22C_dragonCurrentQuadrant)*0x4000000u);
        updateCommandCamera(engine,command13.camera418,command13.camera448);
        battleEngine_setDesiredCameraPositionPointer(&engine.m424);
        battleEngine_setCurrentCameraPositionPointer(&engine.m418);
        battleEngine_resetCameraInterpolation();return true;
    case 1: {
        updateCommandCamera(engine,command13.camera418,command13.camera448);
        if(vec2FPInterpolator_Step(&altitudeTween)) {
            playSystemSoundEffect(0x68);flags|=0x80;formTimers[2]=0;command13.phase=2;
            const auto altitude=engine.m270_enemyAltitude[1].asS32();
            for(auto& value:engine.m374_perQuadrantEnemyAltitude)value=altitude;
            battleEngine_FlagQuadrantBitForSafety(0xf);battleEngine_FlagQuadrantBitForDanger(0);
            battleEngine_restoreCameraDefault();battleEngine_resetBattleCameraPreset();resetCameraReferences(*overlay->m8_gridTask);
        }
        engine.m270_enemyAltitude[1]=altitudeTween.m0_currentValue[1];
        // This command samples once per group WITHOUT the ground emitter's
        // X/Z jitter. Preserve RNG order, including the finishing pass.
        for(unsigned group=0;group<4;++group) {
            const auto count=groups[group].registered;if(!count)return false;
            const auto point=performModulo2(count,randomNumber());
            auto position=readGigralyphVector(groups[group].records[point].m10_position);
            if(position[1]>0)continue;
            position[1]=0;
            if(!spawnGigraParticle(this,lagi::GigraParticleSeed{position,{},11}))return false;
        }
        return true;
    }
    case 2:
        engine.m188_flags.m2_needToSortEnemiesByDistanceFromDragon=1;finishCommand();return true;
    default:return true;
    }
}
