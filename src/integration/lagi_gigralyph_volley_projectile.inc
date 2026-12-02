// BTL_A5_2 0605731E / 06057618 / 06057E24: targetable four-shot volley.
struct LagiGigralyphVolleyProjectile : s_workAreaTemplateWithCopy<LagiGigralyphVolleyProjectile> {
    LagiGigralyphLargeActor* actor{};
    LagiGigralyphVolleyProjectile** handle{};
    s16* completed{};
    s_3dModel model{};
    sBattleTargetable* target{}; // backing storage belongs to the battle overlay
    sBattleTargetable* dragonTarget{};
    const sVec3_FP* source{};
    const sVec3_FP* dragonPosition{};
    sVec3_FP position{},rotation{},offset{},velocity{},acceleration{},angularVelocity{};
    sVec3_FP* targetPosition{};
    sVec2_FP desiredAngles{};
    s32 spread{},flags{};s16 timer{},meshFrame{};u8 phase{};bool registered{};
    void advanceMesh() {meshFrame=lagi::gigralyphSignedWord(meshFrame+1);if(meshFrame>=20)meshFrame=0;}
    void placeFromSource(bool interpolate) {
        for(unsigned i=0;i<3;++i)position[i]=lagi::formationAdd((*source)[i].asS32(),
            interpolate?lagi::formationMultiply(spread,offset[i].asS32()):offset[i].asS32());
    }
    void retireTarget(){if(registered && target && !(target->m50_flags&0x40000u))deleteTargetable(target); }
    void enterBurst() {phase=3;retireTarget();m_DrawMethod=nullptr;}
    bool burst() {
        playSystemSoundEffect(0x67);
        const auto& scroll=gBattleManager->m10_battleOverlay->m4_battleEngine->m1A0_battleAutoScrollDelta;
        for(unsigned n=0;n<10;++n) {
            sVec3_FP angles{static_cast<s32>(randomNumber()),static_cast<s32>(randomNumber()),static_cast<s32>(randomNumber())};
            sVec3_FP local{0,0,0x800},view,world;
            pushCurrentMatrix();translateCurrentMatrix(position);rotateCurrentMatrixYXZ(angles);
            transformAndAddVecByCurrentMatrix(&local,&view);transformAndAddVec(view,world,cameraProperties2.m28[0]);popMatrix();
            auto delta=position-world;
            for(unsigned i=0;i<3;++i)delta[i]=lagi::formationAdd(delta[i].asS32(),scroll[i].asS32());
            if(!spawnGigraParticle(this,{readGigralyphVector(position),readGigralyphVector(delta),12}))return false;
        }
        *completed=lagi::gigralyphSignedWord(*completed+1);phase=4;return true;
    }
    bool step() {
        if(!actor || !actor->shared || !completed || !source || !dragonPosition || !dragonTarget || !target || !targetPosition)return false;
        auto* overlay=gBattleManager->m10_battleOverlay;
        advanceMesh();
        switch(phase) {
        case 0:
            if(spread<0x10000) {
                spread=lagi::formationAdd(spread,0x51e);placeFromSource(true);
                computeLookAt(*dragonPosition-position,desiredAngles);advanceMesh();
            } else {placeFromSource(false);spread=0x10000;timer=240;phase=1;}
            break;
        case 1:
            placeFromSource(false);
            if(flags&0x08000000) {
                phase=2;velocity.zeroize();
                for(unsigned i=0;i<3;++i)acceleration[i]=lagi::formationSubtract(
                    lagi::formationSubtract((*dragonPosition)[i].asS32(),position[i].asS32())>>13,velocity[i].asS32()>>6);
                timer=128;
            } else if(target->m50_flags&0x80000) {target->m50_flags&=~0x80000u;enterBurst();}
            else if(actor->shared->form==2 || actor->shared->form==4)enterBurst();
            break;
        case 2: {
            timer=lagi::gigralyphSignedWord(timer-1);
            auto accel=readGigralyphVector(acceleration);
            lagi::retargetGigralyphVolley(timer,readGigralyphVector(*dragonPosition),readGigralyphVector(position),readGigralyphVector(velocity),accel);
            acceleration=writeGigralyphVector(accel);
            for(unsigned i=0;i<3;++i) {
                velocity[i]=lagi::formationAdd(velocity[i].asS32(),acceleration[i].asS32());
                position[i]=lagi::formationAdd(lagi::formationAdd(position[i].asS32(),velocity[i].asS32()),overlay->m4_battleEngine->m1A0_battleAutoScrollDelta[i].asS32());
            }
            sVec3_FP contact;
            // Original consumes the target system's previous-pass view spheres.
            if(lagiBattleViewContactPoint(target->m40,target->m4C,dragonTarget->m40,dragonTarget->m4C,contact)) {
                applyDamageToDragon(*dragonTarget,9+performModulo2(3,randomNumber()),contact,1,velocity,0);
                retireTarget();
                if(overlay->m18_dragon->m1C0_statusModifiers&0x400){enterBurst();break;}
                phase=5;timer=s16(30+performModulo2(20,randomNumber()));offset.zeroize();position=overlay->m18_dragon->m8_position;
                angularVelocity[0]=lagi::formationAdd(performModulo2(0x16c16c,randomNumber()),-0xb60b6);
                angularVelocity[1]=lagi::formationAdd(performModulo2(0x16c16c,randomNumber()),-0xb60b6);angularVelocity[2]=0;
            } else {
                computeLookAt(*dragonPosition-position,desiredAngles);rotation[0]=desiredAngles[0];rotation[1]=desiredAngles[1];
            }
            break;
        }
        case 3:if(!burst())return false;break;
        case 4:getTask()->markFinished();break;
        case 5: {
            const auto old=timer;timer=lagi::gigralyphSignedWord(timer-1);
            if(old<0) {
                enterBurst();applyDamageToDragon(*dragonTarget,2+performModulo2(3,randomNumber()),
                    gBattleManager->m10_battleOverlay->m18_dragon->m8_position,1,velocity,0);
            }
            for(unsigned i=0;i<3;++i) {
                position[i]=lagi::formationAdd(overlay->m18_dragon->m8_position[i].asS32(),offset[i].asS32());
                rotation[i]=lagi::formationAdd(rotation[i].asS32(),angularVelocity[i].asS32());
            }
            advanceMesh();break;
        }
        default:break;
        }
        transformAndAddVecByCurrentMatrix(&position,targetPosition);return true;
    }
    static void Update(LagiGigralyphVolleyProjectile* self) {
        if(!self->step()){self->actor->shared->fault=true;self->getTask()->markFinished();}
    }
    static void Draw(LagiGigralyphVolleyProjectile* self) {
        pushCurrentMatrix();translateCurrentMatrix(self->position);
        scaleCurrentMatrixRow0(0x8000);scaleCurrentMatrixRow1(0x8000);scaleCurrentMatrixRow2(0x8000);
        rotateCurrentMatrixYXZ(self->rotation);rotateCurrentMatrixY(0x8000000);
        self->model.mC_modelIndexOffset=readSaturnU16(g_BTL_A5_2->getSaturnPtr(0x060AFD54+2*self->meshFrame));
        self->model.m18_drawFunction(&self->model);popMatrix();
    }
    static void Delete(LagiGigralyphVolleyProjectile* self) {
        self->retireTarget();if(self->handle)*self->handle=nullptr;
    }
    static TypedTaskDefinition* getTypedTaskDefinition() {
        static TypedTaskDefinition definition={nullptr,&Update,&Draw,&Delete};return &definition;
    }
};
