// MAIN06021E04: setupModelAnimation (not initAnimation) retains root semantics.
bool transitionFormAnimation(unsigned index,u32 key,unsigned frames) {
    if(index>=models.size())return false;
    auto& model=models[index];auto* animation=key?m0_fileBundle->getAnimation(key):nullptr;
    if(key && (!animation || animation->m2_numBones!=model.m12_numBones))return false;
    const bool interpolate=setupPoseInterpolation(&model,frames) && !(model.mA_animationFlags&0x200);
    setupModelAnimation(&model,animation);
    if(interpolate)model.m18_drawFunction=&lagiGigralyphInterpolatedDraw;
    return true;
}
void finishCommand() {shared->command=0;command13.phase=0;formTimers[0]=0;}
// BTL_A5_2 06060CA6: side-group animation command14, not the consumption task.
bool stepCommand14(s_battleEngine& engine) {
    auto animation=[&](unsigned index,unsigned offset) {
        return playDamageAnimation(index,readSaturnU16(g_BTL_A5_2->getSaturnPtr(0x060AFEB8+offset)),false);
    };
    auto stepSides=[&]() {stepAnimation(&models[1]);stepAnimation(&models[2]);stepAnimation(&models[3]);};
    switch(command13.phase) {
    case 0: {
        unsigned held=0;
        if(groupFlags[2]&0x400)++held;else if(!animation(3,0x20))return false;
        if(groupFlags[1]&0x400)++held;else if(!animation(2,0x1e))return false;
        if(held==2){command13.phase=4;return true;}
        if(!held) {
            for(unsigned i=0;i<groups[0].registered;++i)groups[0].records[i].m50_flags|=0x100000;
            engine.m188_flags.m2_needToSortEnemiesByDistanceFromDragon=1;
            playSystemSoundEffect(0x76);
        }
        groupFlags[0]|=0x800;
        if(!animation(1,0x1c))return false;
        stepSides();playSystemSoundEffect(0x76);command13.phase=1;return true;
    }
    case 1:
        stepSides();if(animationComplete(1))command13.phase=2;return true;
    case 2:
        if(engine.m188_flags.m20_battleIntroRunning)return true;
        battleEngine_SetBattleMode(static_cast<eBattleModes>(7));
        if(!animation(1,0x22))return false;
        if(!(groupFlags[2]&0x400) && !animation(3,0x26))return false;
        if(!(groupFlags[1]&0x400) && !animation(2,0x24))return false;
        stepSides();command13.phase=3;return true;
    case 3:
        stepSides();if(!animationComplete(1))return true;
        command13.phase=4;formTimers[0]=9;
        for(unsigned index:{1u,3u,2u,4u}) {
            const auto table=readSaturnU32(g_BTL_A5_2->getSaturnPtr(0x060AF9E4+4*(index-1)));
            if((index==3 && (groupFlags[2]&0x400)) || (index==2 && (groupFlags[1]&0x400)))continue;
            if(!transitionFormAnimation(index,readSaturnU32(g_BTL_A5_2->getSaturnPtr(table+4*modelForm)),9))return false;
        }
        for(unsigned i=0;i<groups[0].registered;++i)groups[0].records[i].m50_flags&=~0x100000u;
        engine.m188_flags.m2_needToSortEnemiesByDistanceFromDragon=1;return true;
    case 4:
        for(unsigned i=1;i<5;++i)updateAndInterpolateAnimation(&models[i]);
        formTimers[0]=lagi::gigralyphSignedWord(formTimers[0]-1);
        if(formTimers[0]<=0){finishCommand();groupFlags[0]&=~0x800u;}return true;
    default:finishCommand();return true;
    }
}
