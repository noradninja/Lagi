// BTL_A5_2 0605D220: three original squash/recovery pulses.
// +3F8/+3FA are shared native tween counters, not elapsed wall time.
bool stepCommand2(s_battleEngine& engine) {
    constexpr u32 tables[]={0x060AFBBC,0x060AFBD4,0x060AFBEC};
    auto endpoint=[&](bool end) {
        for(unsigned group=0;group<3;++group)
            for(unsigned axis=0;axis<3;++axis)
                groupScale[group][axis]=readSaturnS32(g_BTL_A5_2->getSaturnPtr(tables[group]+(end?12:0)+4*axis));
    };
    auto tween=[&](s32 angle) {
        const s32 weight=getSin((u32(angle)>>16)&0xfff).asS32();
        for(unsigned group=0;group<3;++group)
            for(unsigned axis=0;axis<3;++axis) {
                const auto a=readSaturnS32(g_BTL_A5_2->getSaturnPtr(tables[group]+4*axis));
                const auto b=readSaturnS32(g_BTL_A5_2->getSaturnPtr(tables[group]+12+4*axis));
                groupScale[group][axis]=lagi::formationAdd(a,lagi::blendTwoModelLong(
                    lagi::formationSubtract(b,a),0,weight,0));
            }
    };
    switch(command13.phase) {
    case 0:
        if(!engine.m188_flags.m2000)return true;
        battleEngine_displayAttackName(6,30,0);
        command13.phase=1;formTimers[0]=0;tweenFrame=0;tweenDuration=20;
        battleEngine_setupAttackCamera(&engine.mC_battleCenter,0x3c000,0,0);return true;
    case 1:
        tweenFrame=lagi::gigralyphSignedWord(tweenFrame+1);
        if(tweenFrame>tweenDuration) {
            tweenFrame=tweenDuration;endpoint(true);command13.phase=2;
        } else tween(tweenFrame?static_cast<s32>((std::int64_t(0x4000000)*tweenFrame)/tweenDuration):0x4000000);
        return true;
    case 2:
        tweenFrame=lagi::gigralyphSignedWord(tweenFrame-1);
        if(tweenFrame<0) {
            endpoint(false);
            const auto old=formTimers[0];formTimers[0]=lagi::gigralyphSignedWord(old+1);
            if(old<2){tweenFrame=0;command13.phase=1;}
            else {formTimers[0]=0;command13.phase=3;}
        } else tween(tweenFrame?static_cast<s32>((std::int64_t(0x4000000)*tweenFrame)/tweenDuration):0);
        return true;
    case 3:finishCommand();return true;
    default:return true;
    }
}
