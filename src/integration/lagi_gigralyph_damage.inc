// BTL_A5_2 0605C644 normal live hit path (debug force-form input omitted).
bool playDamageAnimation(unsigned modelIndex,u32 animationKey,bool advance) {
    if(modelIndex>=models.size())return false;
    auto& model=models[modelIndex];
    auto* animation=animationKey?m0_fileBundle->getAnimation(animationKey):nullptr;
    if(animationKey && (!animation || animation->m2_numBones!=model.m12_numBones))return false;
    setupModelAnimation(&model,animation); // MAIN06021690
    if(advance)stepAnimation(&model);
    return true;
}
bool playDamageAnimationTable(unsigned modelIndex,u32 table,bool advance) {
    return playDamageAnimation(modelIndex,readSaturnU32(g_BTL_A5_2->getSaturnPtr(table)),advance);
}
bool reactToFormHit(unsigned group,s_battleEngine& engine) {
    if(modelForm==2) {
        // Reverse group order, with an immediate step after EACH reset.
        for(unsigned i=4;i>0;--i)
            if(!playDamageAnimationTable(i,0x060AF900+4*(i-1),true))return false;
        return playDamageAnimationTable(0,0x060AFE3C,true);
    }
    if(modelForm!=3 && modelForm!=4)return true;
    if(modelForm==3 && (groupFlags[0]&0x800))return true;
    groupFlags[0]&=~0x300u;
    if(modelForm>4 || !playDamageAnimationTable(1,0x060AF980+4*modelForm,false))return false;
    if(modelForm==4)return true;
    if(engine.m22C_dragonCurrentQuadrant==1 && group==2) {
        if(!playDamageAnimation(3,readSaturnU16(g_BTL_A5_2->getSaturnPtr(0x060AFED2)),false))return false;
        groupFlags[2]|=0x400;shared->fb=1;
        battleEngine_displayAttackName(0x0f,30,0);
    } else if(engine.m22C_dragonCurrentQuadrant==3 && group==1) {
        if(!playDamageAnimation(2,readSaturnU16(g_BTL_A5_2->getSaturnPtr(0x060AFED0)),false))return false;
        groupFlags[1]|=0x400;shared->fc=1;
        battleEngine_displayAttackName(0x26,30,0);
    }
    return true;
}
// A detached dragon-owned meter can outlive this actor and its form's HP.
// Copy the live value into the METER's task heap before releasing our handle.
// Reward ownership stays in the existing meter Update (bit1), not this actor.
bool releaseFormMeter(sEnemyLifeMeterTask*& value,u8 bits) {
    if(!value || !value->m24)return false;
    auto* hp=static_cast<s16*>(allocateHeapForTask(value,sizeof(s16)));
    if(!hp)return false;
    *hp=*value->m24;value->m24=hp;
    value->m10=meterAnchor;value->m0=nullptr;
    value->m31|=bits;value=nullptr;
    return true;
}
// The Saturn sets meter flags in place (0605CB30..3A, 0605CBFE..CC1C).
// Our detached handles are null once retirement is handed to the meter task.
// Distinguish intentional retirement from a never-created/missing meter.
// A replacement meter starts a new ownership epoch; form2/3 switches
// without a new meter allocation preserve the existing epoch.
bool mainDamageMeterRetired{},auxDamageMeterRetired{};
bool finishDamageMeter(sEnemyLifeMeterTask*& value,bool& retired,u8 bits) {
    if(!value)return retired;
    if(retired || !releaseFormMeter(value,bits))return false;
    retired=true;
    return true;
}
bool updateDamage(s_battleEngine& engine) {
    if(lagi::gigralyphDamageBlocked(flags))return true;
    bool fresh=false;
    for(unsigned group=0;group<groups.size();++group)
    for(unsigned point=0;point<groups[group].registered;++point) {
        auto& target=groups[group].records[point];
        if(!lagi::gigralyphAcceptHit(flags,target.m50_flags))continue;
        fresh=true;target.m50_flags&=~0xa0000u;
        playSystemSoundEffect(0x70);
        const auto kind=static_cast<u8>(target.m5E_impactForce);
        const auto reaction=lagi::gigralyphHitReaction(kind);
        if(reaction.particle) {
            // 0607B7DC(type0, overlay!=1) -> table index2, NPC slot0.
            if(dramAllocatorEnd.empty())return false;
            auto* resource=dramAllocatorEnd[0].mC_fileBundle;
            auto* quad=lagiNativeBattleParticleQuad(readSaturnEA(g_BTL_A5_2->getSaturnPtr(0x060B451C)));
            if(!resource || !resource->m4_vd1Allocation || !quad || quad->empty())return false;
            createParticleEffect(resource,quad,&target.m28,nullptr,nullptr,0x8000,nullptr,0);
        }
        if(reaction.flash) {
            flags|=0x800000u;reactionPosition=target.m1C;
            reactionTimer=reaction.reactionTimer;
        }
        if(reaction.strong){flags|=0x20000000u;reactionHold=reaction.holdTimer;}
        if(!spawnGigralyphHitEffect(this,target.m28,target.m34_impactVector))return false;
        lagi::applyGigralyphHitImpulse(rotationVelocity,readGigralyphVector(target.m34_impactVector),kind);
        flags|=0x40000000u;
        createHitSparkEffect(this,target,0);
        accountHit(target.m58);
        if(!reactToFormHit(group,engine))return false;
    }
    if(fresh) {
        if(meter && !mainDamageMeterRetired)meter->m31|=2;
        else if(meter || !mainDamageMeterRetired)return largeFailure("damage.refresh-meter");
        // The meter is already retiring. Still process the hit and display
        // gate; the original actor does not stop damage accounting here.
    }
    const auto decision=pendingDecision(bool(engine.m188_flags.m1000));
    if(!decision.display)return true;
    createDamageDisplayTask(this,pendingDamage,&meterAnchor,1);
    pendingDamage=0;
    if(decision.deathSetup) {
        flags|=0x80000000u;playSystemSoundEffect(0x72);flags|=0x10000000u;
        formTimers.fill(0);shared->signal=4;
        battleEngine_FlagQuadrantBitForSafety(0);
        battleEngine_FlagQuadrantBitForAttack(0);
        battleEngine_FlagQuadrantBitForDanger(0xf);
        const s32 altitude=engine.m364_perQuadrantDragonAltitude[engine.m22C_dragonCurrentQuadrant];
        for(auto& value:engine.m374_perQuadrantEnemyAltitude)value=altitude; // 060599D4
    }
    if(decision.finishMeter && !finishDamageMeter(meter,mainDamageMeterRetired,9))
        return largeFailure("damage.retire-main");
    if(decision.retireAuxMeter && !finishDamageMeter(auxiliaryMeter,auxDamageMeterRetired,8))
        return largeFailure("damage.retire-aux");
    if(decision.signal)shared->signal=decision.signal;
    if(decision.setFB7)shared->fb=7;
    return true;
}
