// BTL_A5_2 06060978: authored roll while the dragon changes quadrant.
bool stepCommand12(s_battleEngine& engine) {
    auto amplitude=[&](bool second) {
        if(modelForm<2 || modelForm>4)return;
        const auto code=formTimers[2];
        if(code<0 || code>5)turnRollAmplitude=0;
        else {
            // First half: 0/2/4 positive. Second: 0/3/4 positive.
            const bool positive=second?(code==0||code==3||code==4):(code==0||code==2||code==4);
            turnRollAmplitude=positive?0x1555555:-0x1555555;
        }
    };
    auto roll=[&]() {
        rotation[2]=lagi::blendTwoModelLong(turnRollAmplitude,0,
            getSin((u32(turnRollPhase)>>16)&0xfff).asS32(),0);
    };
    switch(command13.phase) {
    case 0: {
        formTimers[0]=engine.m2E8_dragonMovementInterpolator2.m68_rate;
        formTimers[1]=formTimers[2]=0;command13.phase=1;turnRollPhase=0;
        if(formTimers[0]<=0)return false;
        turnRollIncrement=0x8000000/formTimers[0];
        const unsigned q=unsigned(engine.m22C_dragonCurrentQuadrant),direction=unsigned(engine.m22E_dragonMoveDirection);
        if(q<4 && direction>=1 && direction<=5) {
            constexpr unsigned codes[4][5]={{0,1,6,2,3},{0,0,6,4,4},{1,0,6,3,2},{1,1,6,5,5}};
            const auto code=codes[q][direction-1];formTimers[2]=static_cast<s16>(code);
            if(code==6)turnRollIncrement=0;
            else if(code==2 || code==3) {
                const auto half=formTimers[0]>>1;if(half<=0)return false;
                turnRollIncrement=0x8000000/half;
            } else command13.phase=2;
        }
        amplitude(false);
        if(modelForm>=2 && modelForm<=4 && formTimers[2]==6)command13.phase=3;
        break;
    }
    case 1:
        turnRollPhase=lagi::formationAdd(turnRollPhase,turnRollIncrement);
        if(turnRollPhase>=0x8000000){++command13.phase;turnRollPhase=0;amplitude(true);}
        else roll();
        break;
    case 2:
        turnRollPhase=lagi::formationAdd(turnRollPhase,turnRollIncrement);
        if(turnRollPhase>=0x8000000){turnRollPhase=0;++command13.phase;}
        roll();break;
    default:break;
    }
    if(!engine.m188_flags.m400000)finishCommand();
    return true;
}
