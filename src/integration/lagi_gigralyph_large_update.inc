// Original 06061EF4 dispatcher. 0/9/10 and out-of-range bytes return.
bool stepNativeCommand(s_battleEngine& engine) {
    switch(shared->command) {
    case 1:return stepCommand1(engine);
    case 2:return stepCommand2(engine);
    case 3:return stepCommand3(engine);
    case 4:return stepCommand4(engine);
    case 5:return stepCommand5(engine);
    case 6:return stepCommand6(engine);
    case 7:
        switch(shared->form) {
        case 1:return stepFirstFormTransition(engine);
        case 2:return stepSecondFormTransition(engine);
        case 3:return stepThirdFormTransition(engine);
        default:return true;
        }
    case 8:return stepCommand8(engine);
    case 11:return stepCommand11(engine);
    case 12:return stepCommand12(engine);
    case 13:return stepCommand13(engine);
    case 14:return stepCommand14(engine);
    case 15:return stepCommand15(engine);
    default:return true;
    }
}
// 06059D60 and 0605B0A2, excluding original debug-key injection.
bool stepLargeNativeFrame(s_battleEngine& engine) {
    ++nativeFrame;
    const auto quadrant=unsigned(engine.m22C_dragonCurrentQuadrant);
    if(modelForm>4 || quadrant>=4)return largeFailure("frame.form-quadrant");
    for(unsigned g=0;g<4;++g) {
        const auto weight=readSaturnU8(g_BTL_A5_2->getSaturnPtr(0x060B0854+16*modelForm+4*g+quadrant));
        for(unsigned p=0;p<groups[g].registered;++p)groups[g].records[p].m60=weight;
    }
    if(mode==1) {
        if(!stepNativeCommand(engine))return largeFailure("frame.command");
        if(!stepAmbientEffects())return largeFailure("frame.ambient");
    }
    if(!stepBodyPose(engine))return largeFailure("frame.pose");
    if(!updateDamage(engine))return largeFailure("frame.damage");
    if(!updateFormAnimations())return largeFailure("frame.animation");
    if(!updateFormMorph())return largeFailure("frame.morph");
    return true;
}
static void Update(LagiGigralyphLargeActor* self) {
    if(!self->shared || !self->shared->constructionReady || self->shared->fault)return;
    auto* overlay=gBattleManager->m10_battleOverlay;
    const auto command=self->shared->command;
    const auto signal=self->shared->signal;
    const auto phase=self->command13.phase;
    const auto form=self->modelForm;
    if(!overlay || !overlay->m4_battleEngine || !self->stepLargeNativeFrame(*overlay->m4_battleEngine)) {
        self->shared->fault=true;
        self->logLargeTransition(self->failureStage?self->failureStage:"frame.engine");
        return;
    }
    if((command==6 || command==7 || self->shared->command==6 || self->shared->command==7) &&
       (command!=self->shared->command || phase!=self->command13.phase ||
        signal!=self->shared->signal || form!=self->modelForm))
        self->logLargeTransition("actor transition");
}
