// Native0605CD84/0605CE38/060621DA: camera references remain engine-owned.
void resetCameraReferences(s_battleGrid& grid) {
    grid.mE4_currentCameraReferenceCenter=grid.m134_desiredCameraPosition;
    grid.mF0_currentCameraReferenceForward=grid.m140_desiredCameraTarget;
    grid.m108_deltaCameraPosition.zeroize();grid.m114_deltaCameraTarget.zeroize();
}
void updateCommandCamera(s_battleEngine& engine,const lagi::GigralyphVec& eye,
                          const lagi::GigralyphVec& target) {
    const auto eyeOffset=writeGigralyphVector(eye),targetOffset=writeGigralyphVector(target);
    const auto* dragon=gBattleManager->m10_battleOverlay->m18_dragon;
    // 06064DB0 is the existing native world->view->inverse-view helper.
    battleEngineSub1_UpdateSub2(&engine.m418,dragon->m8_position,eyeOffset,cameraEyeRotation);
    battleEngineSub1_UpdateSub2(&engine.m424,meterAnchor,targetOffset,cameraTargetRotation);
}
bool stepCommand13(s_battleEngine& engine) {
    auto* overlay=gBattleManager->m10_battleOverlay;
    if(!overlay->m8_gridTask || !overlay->m18_dragon)return false;
    bool okay=true;
    struct Hooks {
        LagiGigralyphLargeActor* self;s_battleEngine& engine;bool& okay;
        void sound(int id){playSystemSoundEffect(id);}
        void beginCamera(const lagi::GigralyphVec& eye,const lagi::GigralyphVec& target) {
            battleEngine_enableAttackCamera();
            // Original three rows at060B4A98 are byte-identical to the
            // shared BTL_A3 table used by this native preset service.
            sEnemyAttackCamera_updateSub0(1);
            self->resetCameraReferences(*gBattleManager->m10_battleOverlay->m8_gridTask);
            self->cameraEyeRotation.zeroize();self->cameraTargetRotation.zeroize();
            self->cameraEyeVelocity.zeroize();self->cameraTargetVelocity.zeroize();
            self->updateCommandCamera(engine,eye,target);
            battleEngine_setDesiredCameraPositionPointer(&engine.m424);
            battleEngine_setCurrentCameraPositionPointer(&engine.m418);
            battleEngine_resetCameraInterpolation();
        }
        void updateCamera(const lagi::GigralyphVec& eye,const lagi::GigralyphVec& target) {
            self->updateCommandCamera(engine,eye,target);
        }
        void midpoint(){displayFormationName(1,1,11);} // 060739A0, not a fabricated particle
        void resetCamera() {
            battleEngine_restoreCameraDefault();battleEngine_resetBattleCameraPreset();
            self->resetCameraReferences(*gBattleManager->m10_battleOverlay->m8_gridTask);
        }
        void ground() {
            okay=okay && lagi::emitGigralyphGround(11,
                [&](unsigned group){return self->groups[group].registered;},
                [&](unsigned group,unsigned point){return readGigralyphVector(self->groups[group].records[point].m10_position);},
                [](){return randomNumber();},[](u32 n,u32 r){return performModulo2(n,r);},
                [&](const lagi::GigraParticleSeed& seed){return spawnGigraParticle(self,seed);});
        }
    } hooks{this,engine,okay};
    command13.timer=formTimers[0];command13.soundTimer=formTimers[2];
    // Native+DC is the Z DESIRED position, not current local+298. Body
    // spring06059DEC consumes this same field later in the common tail.
    lagi::stepGigralyphCommand13(command13,motion.desired[2],shared->command,
        bool(engine.m188_flags.m2000),hooks);
    formTimers[0]=command13.timer;formTimers[2]=command13.soundTimer;
    return okay;
}
