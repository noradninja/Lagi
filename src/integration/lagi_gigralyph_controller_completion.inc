// BTL_A5_2 06055326: command completion is distinct from boss victory.
void clearControllerTurn(s_battleEngine& engine) {
    engine.m3CC->m8=0;engine.m3CC->m0=0;
    engine.m3CC->m2=0;engine.m3CC->m4=0;
}
void clearControllerSequence(u8 nextAttack) {
    shared.signal=0;shared.fb=nextAttack;shared.fc=0;shared.fd=0;
    shared.fe=0;shared.ff=0;shared.f8=0;
}
void completeControllerCommand(s_battleEngine& engine) {
    if(shared.command)return;
    switch(shared.form) {
    case 0:
        engine.m188_flags.m100_attackAnimationFinished=1;mode=4;
        shared.form=shared.fa;shared.f5=0;clearControllerSequence(2);
        clearControllerTurn(engine);engine.m3CC->m2=135;return;
    case 1:
        if(shared.f5==3){shared.command=7;shared.f5=4;return;}
        if(shared.f5==4) {
            engine.m188_flags.m100_attackAnimationFinished=1;mode=4;
            shared.form=shared.fa;shared.f5=0;clearControllerSequence(0);
            clearControllerTurn(engine);engine.m3CC->m2=60;return;
        }
        break;
    case 2:case 3:
        if(shared.f5==4) {
            shared.f5=0;shared.form=shared.fa;engine.m3CC->m2=57;
            clearControllerSequence(0);
        }
        break;
    case 4:break;
    default:return;
    }
    engine.m188_flags.m100_attackAnimationFinished=1;mode=4;
}
// 0605435C: before the first large-form transition, signal 7 owns command 13.
void stepControllerInitialForm(s_battleEngine& engine) {
    if(engine.m188_flags.m20_battleIntroRunning)return;
    if(shared.signal==7) {
        shared.command=13;battleEngine_SetBattleMode(static_cast<eBattleModes>(7));mode=3;
        engine.m3CC->m2=135;engine.m3CC->m8=0;engine.m3CC->m0=0;
        shared.cumulativeDamage=0;
        shared.largeHP=readSaturnS16(gCommonFile->getSaturnPtr(0x0020185c));shared.fa=1;
        return;
    }
    if(engine.m188_flags.m80)return;
    if(engine.m3CC->m8){engine.m3CC->m8=0;engine.m3CC->m0=0;}
}
// 06054210: only the authored final signal may retire the controller.
void stepControllerFinalWait(s_battleEngine& engine) {
    clearControllerTurn(engine);
    if(shared.signal==0xff) {
        engine.m188_flags.m100_attackAnimationFinished=1;
        getTask()->markFinished();
    }
}
