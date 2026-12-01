// 06054ED2: final-form controller; signal4 schedules the actual death task.
void stepControllerFourthForm(s_battleEngine& engine) {
    if(engine.m188_flags.m20_battleIntroRunning)return;
    if(shared.signal==4) {
        shared.command=15;battleEngine_SetBattleMode(static_cast<eBattleModes>(2));mode=5;return;
    }
    if(engine.m188_flags.m80 || !engine.m3CC->m8)return;
    const auto quadrant=unsigned(engine.m22C_dragonCurrentQuadrant);
    if(!shared.fb) {
        if(shared.ff<2 || quadrant==0){moveControllerDragon(engine,60,90);return;}
        shared.ff=0;beginControllerAttack(quadrant==2?11:8,9);
        resetControllerTurnReady(engine);return;
    }
    if(quadrant==2)++shared.f8;else shared.f8=0;
    auto move=[&](s8 direction) {
        battleEngine_initiateEnemyMoveDragon(direction,90);shared.command=12;
        resetControllerTurnReady(engine);
    };
    const auto roll=randomNumber()&0xffff;
    if(static_cast<s8>(shared.f8)>=2) {
        if(roll>=0xb333){move(1);return;}
        if(quadrant==2){beginControllerAttack(11,9);resetControllerTurnReady(engine);}
        return;
    }
    if(quadrant==0) {
        move(roll<0x4ccc?1:roll<0x9999?2:3);return;
    }
    if(roll<0x1999){move(1);return;}
    if(roll<0x3333){move(2);return;}
    if(roll<0x4ccc){move(3);return;}
    beginControllerAttack(roll<0xa666?11:8,9);
    resetControllerTurnReady(engine);
}
