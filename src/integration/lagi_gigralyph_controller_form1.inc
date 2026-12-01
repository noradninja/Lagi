// 06054434: first large form, including the authored consumption handoff.
void resetControllerTurnReady(s_battleEngine& engine) {
    engine.m3CC->m8=0;engine.m3CC->m0=0;
}
void beginControllerAttack(u8 command,unsigned battleMode) {
    shared.command=command;
    battleEngine_SetBattleMode(static_cast<eBattleModes>(battleMode));mode=3;
}
void stepControllerFirstForm(s_battleEngine& engine) {
    if(engine.m188_flags.m20_battleIntroRunning)return;
    if(shared.signal==1) {
        if(shared.fb==2 || shared.fb==3) {
            beginControllerAttack(5,9);shared.fb=6;engine.m3CC->m2=135;
            resetControllerTurnReady(engine);return;
        }
        shared.fb=6;engine.m3CC->m2=135;resetControllerTurnReady(engine);
        shared.command=6;shared.f5=3;
        battleEngine_SetBattleMode(static_cast<eBattleModes>(7));mode=3;
        shared.cumulativeDamage=0;
        shared.largeHP=readSaturnS16(gCommonFile->getSaturnPtr(0x00201862));
        shared.fa=2;return;
    }
    if(engine.m188_flags.m80 || !engine.m3CC->m8)return;
    switch(shared.fb) {
    case 2:
        beginControllerAttack(5,9);shared.fb=1;engine.m3CC->m2=135;
        resetControllerTurnReady(engine);return;
    case 3:
        beginControllerAttack(4,9);shared.fb=2;engine.m3CC->m2=75;
        resetControllerTurnReady(engine);return;
    case 1:
        shared.route=1;shared.fb=4;resetControllerTurnReady(engine);return;
    case 4:
        if(shared.fd==1)beginControllerAttack(2,7);
        else if(shared.fc>1) {
            beginControllerAttack(3,7);shared.fb=3;shared.fc=0;
        } else {
            beginControllerAttack(1,9);shared.fb=1;++shared.fc;shared.fd=1;
        }
        resetControllerTurnReady(engine);return;
    default:return;
    }
}
