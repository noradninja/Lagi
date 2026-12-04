// 0605470A / AEF34: second large form. No substitute random selection.
void moveControllerDragon(s_battleEngine& engine,s16 lateralDuration=45,s16 otherDuration=60) {
    auto old=shared.fd++;
    auto direction=readSaturnU8(g_BTL_A5_2->getSaturnPtr(0x060aef34+unsigned(old)));
    if(direction==6) {
        shared.fd=0;old=shared.fd++;
        direction=readSaturnU8(g_BTL_A5_2->getSaturnPtr(0x060aef34+unsigned(old)));
    }
    const auto duration=direction==1 || direction==2?lateralDuration:direction>=3 && direction<=5?otherDuration:3;
    battleEngine_initiateEnemyMoveDragon(static_cast<s8>(direction),static_cast<s16>(duration));
    ++shared.ff;shared.command=12;resetControllerTurnReady(engine);
}
void stepControllerSecondForm(s_battleEngine& engine) {
    if(engine.m188_flags.m20_battleIntroRunning)return;
    if(shared.signal==2) {
        shared.command=7;shared.f5=4;
        battleEngine_SetBattleMode(static_cast<eBattleModes>(7));mode=3;
        shared.cumulativeDamage=0;
        shared.largeHP=readSaturnS16(gCommonFile->getSaturnPtr(0x00201874));shared.fa=4;return;
    }
    if(engine.m188_flags.m80 || !engine.m3CC->m8)return;
    if(shared.fe) {
        shared.command=7;shared.f5=4;shared.form=3;
        battleEngine_SetBattleMode(static_cast<eBattleModes>(7));mode=3;
        resetControllerTurnReady(engine);engine.m3CC->m4=0;return;
    }
    if(shared.fb==2) {
        beginControllerAttack(5,9);shared.fb=5;shared.fe=1;engine.m3CC->m2=60;
        resetControllerTurnReady(engine);return;
    }
    if(shared.fb==3) {
        beginControllerAttack(4,9);shared.fb=2;engine.m3CC->m2=60;
        resetControllerTurnReady(engine);return;
    }
    if(shared.ff<1){moveControllerDragon(engine);return;}
    if(engine.m3CC->m2>=6) {
        beginControllerAttack(3,9);shared.fb=3;shared.fc=0;
        resetControllerTurnReady(engine);return;
    }
    if(engine.m22C_dragonCurrentQuadrant==0){moveControllerDragon(engine);return;}
    shared.ff=0;
    if(shared.fc>=2){beginControllerAttack(3,9);shared.fb=3;shared.fc=0;}
    else if(engine.m22C_dragonCurrentQuadrant!=0){++shared.fc;beginControllerAttack(8,9);}
    resetControllerTurnReady(engine);
}
