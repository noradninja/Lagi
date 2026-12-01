// BTL_A5_2 0605DCD0: falling-object attack, with shake before mode gate.
bool stepCommand4(s_battleEngine& engine) {
    auto* overlay=gBattleManager->m10_battleOverlay;
    if(!overlay->m8_gridTask || !overlay->m18_dragon)return false;
    formTimers[2]=lagi::gigralyphSignedWord(formTimers[2]-1);
    if(formTimers[2]<=0){formTimers[2]=110;playSystemSoundEffect(0x6a);}
    if(formTimers[2]%5==0) {
        auto& grid=*overlay->m8_gridTask;
        grid.m28[1]=lagi::formationAdd(grid.m28[1].asS32(),0x1000);
        for(unsigned i=0;i<3;++i) {
            const auto impulse=lagi::formationAdd(static_cast<s32>(performModulo2(0x2d82d8,randomNumber())),-0x16c16c);
            auto value=lagi::formationAdd(grid.m84_cameraRotationDelta[i].asS32(),lagi::formationAdd(impulse,impulse));
            if(value>=0x16c16c)value=0x16c16c;else if(value<=-0x16c16c)value=-0x16c16c;
            grid.m84_cameraRotationDelta[i]=value;
        }
    }
    auto camera=[&]() {
        battleEngineSub1_UpdateSub2(&engine.m418,overlay->m18_dragon->m8_position,
            writeGigralyphVector(command13.camera418),cameraEyeRotation);
        battleEngineSub1_UpdateSub2(&engine.m424,overlay->m18_dragon->m8_position,
            writeGigralyphVector(command13.camera448),cameraTargetRotation);
    };
    switch(command13.phase) {
    case 0:
        if(!engine.m188_flags.m2000)return true;
        battleEngine_displayAttackName(7,30,0);command13.phase=1;formTimers[0]=0;
        battleEngine_enableAttackCamera();sEnemyAttackCamera_updateSub0(1);
        resetCameraReferences(*overlay->m8_gridTask);
        command13.camera418={0,0,-0x28000};command13.camera448={0,0,-0xa000};
        cameraEyeRotation.zeroize();cameraTargetRotation.zeroize();
        cameraEyeVelocity.zeroize();cameraTargetVelocity.zeroize();
        camera();battleEngine_setDesiredCameraPositionPointer(&engine.m424);
        battleEngine_setCurrentCameraPositionPointer(&engine.m418);
        battleEngine_resetCameraInterpolation();return true;
    case 1: {
        camera();const auto old=formTimers[0];formTimers[0]=lagi::gigralyphSignedWord(old+1);
        if(old>10){command13.phase=2;formTimers[0]=0;formTimers[1]=5;}
        return true;
    }
    case 2: {
        camera();const auto old=formTimers[0];formTimers[0]=lagi::gigralyphSignedWord(old+1);
        if(old<=10)return true;
        if(formTimers[1]<0 || formTimers[1]>5)return false;
        const auto location=readSaturnU8(g_BTL_A5_2->getSaturnPtr(0x060B0918+formTimers[1]));
        if(!spawnGigralyphFallingObject(this,&overlay->m18_dragon->m8_position,location))return false;
        formTimers[0]=0;formTimers[1]=lagi::gigralyphSignedWord(formTimers[1]-1);
        if(formTimers[1]<0) {
            formTimers[1]=0;battleEngine_FlagQuadrantBitForAttack(15);
            battleEngine_FlagQuadrantBitForSafety(0);battleEngine_FlagQuadrantBitForDanger(0);command13.phase=3;
        }
        return true;
    }
    case 3:
        camera();formTimers[1]=lagi::gigralyphSignedWord(formTimers[1]+1);
        if(formTimers[1]>60) {
            command13.phase=4;battleEngine_restoreCameraDefault();battleEngine_resetBattleCameraPreset();
            resetCameraReferences(*overlay->m8_gridTask);
        }
        return true;
    case 4:finishCommand();return true;
    default:return true;
    }
}
