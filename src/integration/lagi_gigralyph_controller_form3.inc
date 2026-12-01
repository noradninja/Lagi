// 06054A84: third large form; side-animation check precedes intro gating.
void stepControllerThirdForm(s_battleEngine& engine) {
    const auto quadrant=unsigned(engine.m22C_dragonCurrentQuadrant);
    if((engine.m38C_battleMode==static_cast<eBattleModes>(0) ||
        engine.m38C_battleMode==static_cast<eBattleModes>(3)) && quadrant==2 &&
       (!shared.fb || !shared.fc)) {shared.command=14;mode=3;return;}
    if(engine.m188_flags.m20_battleIntroRunning)return;
    if(shared.signal==3) {
        shared.command=7;shared.f5=4;shared.fa=4;
        battleEngine_SetBattleMode(static_cast<eBattleModes>(7));mode=3;
        shared.cumulativeDamage=0;
        shared.largeHP=readSaturnS16(gCommonFile->getSaturnPtr(0x00201872));return;
    }
    if(engine.m188_flags.m80 || !engine.m3CC->m8)return;
    if(quadrant==2)++shared.f8;else shared.f8=0;
    if(shared.fb){const auto old=shared.fb++;if(old>=4)shared.fb=0;}
    if(shared.fc){const auto old=shared.fc++;if(old>=4)shared.fc=0;}
    if(engine.m3CC->m2>=6 && !shared.fd) {
        shared.fa=2;shared.command=7;shared.f5=4;
        battleEngine_SetBattleMode(static_cast<eBattleModes>(7));mode=3;
        resetControllerTurnReady(engine);engine.m3CC->m4=0;return;
    }
    auto move=[&](s8 direction,s16 duration) {
        battleEngine_initiateEnemyMoveDragon(direction,duration);shared.command=12;
        resetControllerTurnReady(engine);
    };
    if(static_cast<s8>(shared.f8)>=3) {
        if(!shared.fd) {
            const auto roll=randomNumber()&0xffff;
            if(roll>=0xb333){move(1,90);return;}
            if(quadrant==2){beginControllerAttack(8,9);resetControllerTurnReady(engine);}
            return;
        }
        if(quadrant==2)beginControllerAttack(8,9);
        else if(quadrant!=0)beginControllerAttack(11,9);
        resetControllerTurnReady(engine);return;
    }
    if(shared.fd==1) {
        if(quadrant!=0)beginControllerAttack(8,9);
        resetControllerTurnReady(engine);return;
    }
    const auto roll=randomNumber()&0xffff;
    if(roll<0x1999){move(1,90);return;}
    if(roll<0x3333){move(2,90);return;}
    if(roll<0x4ccc) {
        if(quadrant==1 || quadrant==3){move(3,120);return;}
        if(quadrant==0)beginControllerAttack(8,9);
        else if(quadrant==2)beginControllerAttack(11,9);
        resetControllerTurnReady(engine);return;
    }
    if(roll<0xa666){beginControllerAttack(1,9);shared.fd=1;}
    else if(quadrant!=0)beginControllerAttack(8,9);
    resetControllerTurnReady(engine);
}
