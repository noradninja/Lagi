#include "lagi/garil_multi_lead_attack_two.h"
#include "lagi/garil_multi_lead_attack_three.h"
#include "lagi/lagi_render_bridge.h"
#include "battle/battleDragon.h"
#include "mainMenuDebugTasks.h"
#include "3dEngine.h"
#include "battle/battleIntro.h"
#include "battle/battleGrid.h"
#include "battle/battleResultScreen.h"
#include "kernel/vdp1Allocator.h"

namespace {
struct LagiGarilMultiLeadAmbient : s_workAreaTemplate<LagiGarilMultiLeadAmbient> {
    sAnimatedQuad quad{};
    const sVec3_FP* anchor{};
    sVec3_FP jitter{};
    unsigned phase{};

    static void update(LagiGarilMultiLeadAmbient* self) {
        switch (self->phase) {
        case 0: ++self->phase; break;
        case 1:
            if (sGunShotTask_UpdateSub4(&self->quad)&2)
                ++self->phase;
            break;
        case 2: self->getTask()->markFinished(); break;
        }
    }

    static void draw(LagiGarilMultiLeadAmbient* self) {
        auto position=*self->anchor;
        for (unsigned axis=0;axis<3;++axis)
            position[axis]=lagi::formationAdd(position[axis].asS32(),self->jitter[axis].asS32());
        drawProjectedParticle(&self->quad,&position);
    }

    static TypedTaskDefinition* getTypedTaskDefinition() {
        static TypedTaskDefinition definition{nullptr,&update,&draw,nullptr};
        return &definition;
    }
};
// 060570BA, 060571E4 and 06057338. The 256 independent cursors
// consume the native RNG stream in particle, then axis, order.
struct LagiGarilMultiLeadDeathCloud : s_workAreaTemplate<LagiGarilMultiLeadDeathCloud> {
    struct Particle {
        sVec3_FP position{},velocity{};
        sAnimatedQuad quad{};
        unsigned life{};
    };
    std::array<Particle,256> particles{};

    void seed(const sVec3_FP& origin,u16 vdp1,const std::vector<sVdp1Quad>* descriptor) {
        for (auto& particle:particles) {
            particleInitSub(&particle.quad,vdp1,descriptor);
            for (auto count=randomNumber()&0xFu;count;--count)
                sGunShotTask_UpdateSub4(&particle.quad);
            for (unsigned axis=0;axis<3;++axis)
                particle.position[axis]=lagi::formationAdd(origin[axis].asS32(),
                    static_cast<s32>(randomNumber()&0xFFFFu)-0x7FFF);
            for (unsigned axis=0;axis<3;++axis)
                particle.velocity[axis]=static_cast<s32>(randomNumber()&0x17FFu)-0xBFF;
            particle.life=randomNumber()&0x3Fu;
        }
    }
    static void update(LagiGarilMultiLeadDeathCloud* self) {
        bool anyLive=false;
        for (auto& particle:self->particles) {
            if (!particle.life)
                continue;
            anyLive=true;
            sGunShotTask_UpdateSub4(&particle.quad);
            particle.velocity[1]=lagi::formationAdd(particle.velocity[1].asS32(),-0x2C);
            for (unsigned axis=0;axis<3;++axis)
                particle.position[axis]=lagi::formationAdd(
                    particle.position[axis].asS32(),particle.velocity[axis].asS32());
            --particle.life;
        }
        if (!anyLive)
            self->getTask()->markFinished();
    }
    static void draw(LagiGarilMultiLeadDeathCloud* self) {
        for (auto& particle:self->particles)
            if (particle.life)
                drawProjectedParticle(&particle.quad,&particle.position);
    }
    static TypedTaskDefinition* getTypedTaskDefinition() {
        static TypedTaskDefinition definition{nullptr,&update,&draw,nullptr};
        return &definition;
    }
};
struct LagiGarilMultiLeadTask : s_workAreaTemplateWithCopy<LagiGarilMultiLeadTask> {
    LagiGarilMultiMemberLink* link{};
    lagi::GarilMultiLead motion{};
    lagi::GarilMultiLeadAttackThreeState specialAttack{};
    lagi::GarilMultiDamageState damage{};
    LagiBattleModelTargetState targets{};
    std::array<LagiGarilMultiModelImpact,3> impacts{};
    std::vector<s_3dModel> models;
    sEnemyLifeMeterTask* meter{};
    sVec3_FP world{};
    sVec3_FP effectAnchor{};
    sAnimatedQuad specialQuad{};
    std::uint8_t modelCount{};
    bool targetsRegistered{}, retired{};
    bool projectileActive{};
    bool formationVariant{};
    bool thirdModelHidden{};
    bool modelsHidden{};

    // 06055FAA selects a descriptor before 0605602E consumes the XYZ jitter.
    // The child follows the live effect anchor for its entire animation.
    void spawnAmbientEffect() {
        if (!(randomNumber()&1))
            return;
        const bool useSecond=(randomNumber()&1)!=0;
        const auto lead=g_BTL_A5->getSaturnPtr(0x060AD058);
        const auto descriptor=readSaturnEA(readSaturnEA(lead+16)+(useSecond?8:4));
        auto* effect=createSubTask<LagiGarilMultiLeadAmbient>(this);
        if (!effect)
            return;
        effect->anchor=&effectAnchor;
        for (unsigned axis=0;axis<3;++axis)
            effect->jitter[axis]=static_cast<s32>(randomNumber()&0xFFF)-0x800;
        particleInitSub(&effect->quad,m4_vd1Allocation->m4_vdp1Memory,
            lagiNativeBattleParticleQuad(descriptor));
    }
    // 06055BEC: use engine-owned camera vectors because the grid retains
    // the reference pointer. 060718E6 marks the absolute attack quadrant.
    void beginCamera(unsigned orientation) {
        auto* engine=gBattleManager->m10_battleOverlay->m4_battleEngine;
        auto& reference=engine->m3E8;
        auto& focus=engine->m3F4_cameraPositionWhileShooting;
        reference=focus=effectAnchor;
        const auto angle=(orientation&3u)<<10;
        reference[0]=lagi::formationAdd(reference[0].asS32(),MTH_Mul(0xF000,getSin(angle)).asS32());
        reference[2]=lagi::formationAdd(reference[2].asS32(),MTH_Mul(0xF000,getCos(angle)).asS32());
        battleEngine_setDesiredCameraPositionPointer(&focus);
        battleEngine_setCurrentCameraPositionPointer(&reference);
        battleEngine_enableAttackCamera();
        engine->m1E0_quadrantBitStatus|=static_cast<u16>(0x100u<<(orientation&3u));
        battleEngine_resetCameraInterpolation();
    }
    void playAnimation(std::uint16_t key) {
        initAnimation(&models[0],m0_fileBundle->getAnimation(key));
    }

    void advanceAnimation() { stepAnimation(&models[0]); }
    void ambientEffect() { spawnAmbientEffect(); }
    bool engineReady() const {
        return gBattleManager->m10_battleOverlay->m4_battleEngine->m188_flags.m2000;
    }
    void setAnimation(u16 key) { playAnimation(key); }
    int animationFrame() const { return models[0].m16_previousAnimationFrame; }
    bool animationFinished() const {
        const auto* animation=models[0].m30_pCurrentAnimation;
        return !animation || animationFrame()>=animation->m4_numFrames-1;
    }
    void clearShot() { assert(!projectileActive); }
    bool shotActive() const { return projectileActive; }
    void launchShot(unsigned orientation) {
        auto* overlay=gBattleManager->m10_battleOverlay;
        auto* engine=overlay->m4_battleEngine;
        const auto target=lagi::garilMultiLeadShotTarget(orientation,
            multiReadVec(overlay->m18_dragon->m8_position),multiReadVec(engine->m164),
            engine->m45C_perQuadrantDragonSpeed[orientation&3u].asS32());
        lagiCreateGarilMultiProjectile(this,effectAnchor,multiWriteVec(target),projectileActive);
    }
    void playSound(int sound) { playSystemSoundEffect(sound); }
    void releaseCamera() { battleEngine_restoreCameraAfterEnemyAttack(); }
    void focus(const lagi::GarilLeadVector& position) {
        gBattleManager->m10_battleOverlay->m4_battleEngine->m3F4_cameraPositionWhileShooting=
            multiWriteVec(position);
    }
    void beginRamCamera(unsigned quadrant) {
        auto* overlay=gBattleManager->m10_battleOverlay;
        auto* engine=overlay->m4_battleEngine;
        engine->m3E8=overlay->m18_dragon->m8_position;
        battleEngine_setCurrentCameraPositionPointer(&engine->m3E8);
        battleEngine_setDesiredCameraPositionPointer(&engine->m3F4_cameraPositionWhileShooting);
        battleEngine_enableAttackCamera();
        engine->m1E0_quadrantBitStatus|=static_cast<u16>(0x100u<<(quadrant&3u));
    }
    unsigned dragonQuadrant() const {
        return gBattleManager->m10_battleOverlay->m4_battleEngine->m22C_dragonCurrentQuadrant;
    }
    lagi::GarilLeadVector dragonPosition() const {
        return multiReadVec(gBattleManager->m10_battleOverlay->m18_dragon->m8_position);
    }
    lagi::GarilLeadVector battleCenter() const {
        return multiReadVec(gBattleManager->m10_battleOverlay->m4_battleEngine->mC_battleCenter);
    }
    s32 ramHorizontal() const { return readSaturnS32(g_BTL_A5->getSaturnPtr(0x060AD6CC)); }
    s32 ramVertical() const { return readSaturnS32(g_BTL_A5->getSaturnPtr(0x060AD6D0)); }
    lagi::GarilLeadVector restTarget() const {
        const auto row=g_BTL_A5->getSaturnPtr(0x060AD674+(formationVariant?0:12));
        return {readSaturnS32(row),readSaturnS32(row+4),readSaturnS32(row+8)};
    }
    void ramDamage(const lagi::GarilLeadVector& position,const lagi::GarilLeadVector& delta,
        int damageAmount,int type,int tail) {
        auto* dragon=gBattleManager->m10_battleOverlay->m18_dragon;
        auto impactPosition=multiWriteVec(position);
        applyDamageToDragon(dragon->m8C,damageAmount,impactPosition,type,multiWriteVec(delta),tail);
    }
    void stepOrbitCamera(const lagi::GarilMultiLead& lead,u32 angle,s32 rise) {
        auto& reference=gBattleManager->m10_battleOverlay->m4_battleEngine->m3E8;
        const auto height=lagi::formationAdd(reference[1].asS32(),rise);
        reference=multiWriteVec(lagi::garilMultiLeadOrbitReference(
            lead,angle,height,multiSin,multiCos));
    }
    void beginOrbitCamera(const lagi::GarilMultiLead& lead,u32 angle) {
        auto* engine=gBattleManager->m10_battleOverlay->m4_battleEngine;
        engine->m3E8=multiWriteVec(lagi::garilMultiLeadOrbitReference(
            lead,angle,lead.world[1],multiSin,multiCos));
        auto focusPosition=lead.world;
        focusPosition[1]=lagi::formationAdd(focusPosition[1],0xA000);
        focus(focusPosition);
        battleEngine_setDesiredCameraPositionPointer(&engine->m3F4_cameraPositionWhileShooting);
        battleEngine_setCurrentCameraPositionPointer(&engine->m3E8);
        battleEngine_enableAttackCamera();
    }
    void updateCamera() { battleEngine_resetCameraInterpolation(); }
    // 06056B7A through 06056BAC: the original interpolates from the
    // current grid color to RGB(0,31,31) over thirty updates.
    void spawnDeathCloud() {
        const auto lead=g_BTL_A5->getSaturnPtr(0x060AD058);
        const auto descriptor=readSaturnEA(readSaturnEA(lead+16)+4);
        auto* cloud=createSubTask<LagiGarilMultiLeadDeathCloud>(this);
        if (cloud)
            cloud->seed(effectAnchor,m4_vd1Allocation->m4_vdp1Memory,
                lagiNativeBattleParticleQuad(descriptor));
    }
    void beginSpecialEffect() {
        syncM68KSoundCPU();
        auto* grid=gBattleManager->m10_battleOverlay->m8_gridTask;
        battleGrid_setupLightInterpolation(30,grid->m1CC_lightColor,{0,0x1F0000,0x1F0000});
    }
    // 06056C1C uses the first hotpoint, distinct from the second hotpoint
    // at B8 used for the projectile and the ambient child.
    void emitSpecialQuad() {
        sVec3_FP position;
        transformAndAddVec(models[1].m44_hotpointData[0][0],
            position,cameraProperties2.m28[1]);
        sGunShotTask_UpdateSub4(&specialQuad);
        drawProjectedParticle(&specialQuad,&position);
    }
    u32 random() { return randomNumber(); }
    void stepSpecialEffect(unsigned frame,u32 range) {
        const auto color=readSaturnU32(g_BTL_A5->getSaturnPtr(0x060AD6D4+4*frame));
        lagi::azel_bridge::stage_battle_point_light(
            multiReadVec(models[1].m44_hotpointData[0][0]),color,range);
        emitSpecialQuad();
    }
    void endSpecialEffect() {
        lagi::azel_bridge::clear_battle_point_light();
        restoreSpecialEffectLight();
    }

    void restoreSpecialEffectLight() {
        auto* grid=gBattleManager->m10_battleOverlay->m8_gridTask;
        grid->m1CC_lightColor=grid->m1D8_newLightColor;
    }
    void updateAttachment(bool engineFrozen) {
        const auto event=lagi::garilMultiLeadStepScale(motion,damage.health,engineFrozen);
        auto& attachment=models[1];
        if (event.attachmentAnimationKey) {
            // 060219C2 binds a bundle color stream, not a skeletal animation.
            auto* stream=m0_fileBundle->getRawFileAtOffset(event.attachmentAnimationKey);
            const bool resetDraw=!attachment.m38_pColorAnim || !stream;
            attachment.m38_pColorAnim=stream;
            if (resetDraw)
                initModelDrawFunction(&attachment);
            attachment.m14=0;
        }
        if (event.advanceAttachment && attachment.m38_pColorAnim) {
            // 0602199E advances the signed color-frame field at +14.
            auto frame=lagi::garilMultiDamageWord(static_cast<unsigned>(attachment.m14)+1u);
            const auto count=READ_BE_U16(attachment.m38_pColorAnim);
            attachment.m14=frame>=static_cast<int>(count)?0:frame;
        }
    }

    bool initialize(bool variant) {
        const auto descriptor=g_BTL_A5->getSaturnPtr(0x060AD058);
        if (readSaturnU8(descriptor+2)!=3 ||
            !lagiCreateBattleEnemyModels(this,m0_fileBundle,modelCount,models,
                readSaturnEA(descriptor+8),3))
            return false;
        // 06055868 reads the second hotpoint of model 1's first bone.
        const auto& attachmentHotpoints=models[1].m44_hotpointData;
        if (models[0].m2C_poseData.size()<=6 || attachmentHotpoints.empty() ||
            attachmentHotpoints[0].size()<2)
            return false;
        if (!lagiInitBattleEnemyModelTargets(this,0,models,targets,{}))
            return false;
        targetsRegistered=true;
        meter=createEnemyLifeMeterTask(&world,0,&damage.health,readSaturnU8(descriptor+1));
        if (!meter)
            return false;
        playAnimation(readSaturnU16(readSaturnEA(descriptor+12)));

        // The allocator runs 06055754 before the factory writes the resting
        // coordinates. The original variant test selects row 1 for zero.
        // 060557BC initializes the cursor from the first effect-list entry.
        const auto quadDescriptor=readSaturnEA(readSaturnEA(descriptor+16));
        if (!m4_vd1Allocation)
            return false;
        particleInitSub(&specialQuad,m4_vd1Allocation->m4_vdp1Memory,
            lagiNativeBattleParticleQuad(quadDescriptor));
        formationVariant=variant;
        motion.target=motion.local=restTarget();
        return true;
    }

    static void fail(LagiGarilMultiLeadTask* self) {
        self->link->state=MemberState::Failed;
        self->getTask()->markFinished();
    }

    bool stepDeath() {
        const auto events=lagi::garilMultiLeadStepDeath(motion);
        if (events.meterDefeated && meter) {
            auto* hp=static_cast<s16*>(allocateHeapForTask(meter,sizeof(s16)));
            if (!hp)
                return false;
            *hp=damage.health;
            meter->m24=hp;
            meter->m10=world;
            meter->m0=nullptr;
            lagiBattleEnemyDefeated(meter);
            meter=nullptr;
        }
        if (events.retireTargets)
            lagiGarilMultiRetireTargets(models,retired);
        if (events.debris) {
            spawnDeathCloud();
            playSystemSoundEffect(0x6C);
            sVec3_FP rotation{0,motion.yaw,0};
            createBoneDebrisExplosion(this,&models[0],&world,&rotation,nullptr,nullptr,
                -44,dramAllocatorEnd[6].mC_fileBundle,0x060B056C,0x1FFFFF,0,0x10000,0);
        }
        if (events.hideModels)
            modelsHidden=true;
        return true;
    }
    static void update(LagiGarilMultiLeadTask* self) {
        if (self->link->task!=self || self->link->state!=MemberState::Ready)
            return;
        auto* engine=gBattleManager->m10_battleOverlay->m4_battleEngine;
        auto& motion=self->motion;
        motion.flags=self->link->flags;
        if (!self->retired && !lagiGarilMultiRefreshTargets(self->models)) {
            fail(self);
            return;
        }
        lagi::garilMultiLeadCommonMotion(motion,multiReadVec(engine->mC_battleCenter));
        self->world=multiWriteVec(motion.world);
        // Hotpoints were produced by the preceding Draw. 06055856 passes
        // cameraProperties2 + 0x58, the inverse view from that frame.
        transformAndAddVec(self->models[1].m44_hotpointData[0][1],
            self->effectAnchor,cameraProperties2.m28[1]);
        // 060558BA writes wrapper +6C+24. Native model wrappers are 6C bytes
        // and contain their model at +18, so this is model 1's hierarchy key.
        self->models[1].mC_modelIndexOffset=readSaturnU16(
            g_BTL_A5->getSaturnPtr(0x060AD630+2*motion.modelFrame));
        lagiGarilMultiSetDamageWeight(self->models,2,lagi::garilMultiLeadDamageWeight(
            engine->m22C_dragonCurrentQuadrant,motion.orientation));

        auto& body=self->models[0];
        if (self->meter && lagiGarilMultiApplyDamage(self,self->models,self->damage,motion.flags,
                *self->meter,self->world,self->impacts)) {
            motion.flags|=1u;
            self->playAnimation(0x214);
            playSystemSoundEffect(0x65);
        } else if (motion.flags&1u) {
            const int frames=body.m30_pCurrentAnimation?body.m30_pCurrentAnimation->m4_numFrames:0;
            if (body.m16_previousAnimationFrame>=frames-1) {
                motion.flags=(motion.flags&~1u)|0x1000u;
                self->playAnimation(0x210);
            }
        }
        // The damage routine's exit branches into 060573CE before mode dispatch.
        self->updateAttachment(engine->m188_flags.m80);
        switch (motion.mode) {
        case 0:
            stepAnimation(&body);
            lagi::garilMultiLeadSelectIdleMode(motion);
            break;
        case 1:
            lagi::garilMultiLeadAttackOne(motion,*self);
            break;
        case 2:
            lagi::garilMultiLeadAttackTwo(motion,*self);
            break;
        case 3:
            lagi::garilMultiLeadAttackThree(motion,self->specialAttack,*self);
            break;
        case 11:
            if (!self->stepDeath()) {
                fail(self);
                return;
            }
            break;
        default:
            fail(self);
            return;
        }
        self->link->flags=motion.flags;
        self->link->world=motion.world;
    }

    void hideAttachment(bool hidden) { thirdModelHidden=hidden; }

    // 06055988 draws the body, the bone-attached model, then the hotpoint model.
    static void draw(LagiGarilMultiLeadTask* self) {
        if (self->link->task!=self || self->link->state!=MemberState::Ready || self->modelsHidden)
            return;
        auto& body=self->models[0];
        auto& attachment=self->models[1];
        auto& tip=self->models[2];
        const sVec3_FP rotation{0,self->motion.yaw,0};

        pushCurrentMatrix();
        translateCurrentMatrix(self->world);
        rotateCurrentMatrixYXZ(rotation);
        body.m18_drawFunction(&body);

        const auto& root=body.m2C_poseData[0];
        const auto& joint=body.m2C_poseData[6]; // Native byte offset 438, stride B4.
        pushCurrentMatrix();
        translateCurrentMatrix(root.m0_translation);
        rotateCurrentMatrixYXZ(root.mC_rotation);
        translateCurrentMatrix(joint.m0_translation);
        rotateCurrentMatrixYXZ(joint.mC_rotation);
        scaleCurrentMatrixRow0(self->motion.scale);
        scaleCurrentMatrixRow2(self->motion.scale);
        attachment.m18_drawFunction(&attachment);
        popMatrix();
        popMatrix();

        if (!self->thirdModelHidden) {
            sVec3_FP position;
            transformAndAddVec(attachment.m44_hotpointData[0][0],
                position,cameraProperties2.m28[0]);
            pushCurrentMatrix();
            translateCurrentMatrix(position);
            rotateCurrentMatrixYXZ(rotation);
            tip.m18_drawFunction(&tip);
            popMatrix();
        }
    }
    static void retire(LagiGarilMultiLeadTask* self) {
        if (self->targetsRegistered)
            lagiGarilMultiRetireTargets(self->models,self->retired);
        lagiRetireBattleEnemyMeter(self->meter);
        if (self->link->task==self) {
            self->link->task=nullptr;
            if (self->link->state!=MemberState::Failed)
                self->link->state=MemberState::Retired;
        }
    }

    static TypedTaskDefinition* getTypedTaskDefinition() {
        static TypedTaskDefinition definition{nullptr,&update,&draw,&retire};
        return &definition;
    }
};
}

bool lagiCreateGarilMultiLead(s_workAreaCopy* formation,
    LagiGarilMultiMemberLink& link,bool variant)
{
    if (!formation || !g_BTL_A5 || link.state!=MemberState::Empty ||
        link.task || dramAllocatorEnd.size()<=0xAu)
        return false;
    auto* resource=dramAllocatorEnd[0xA].mC_fileBundle;
    if (!resource || !resource->m0_fileBundle)
        return false;
    auto* lead=createSubTaskWithCopy<LagiGarilMultiLeadTask>(formation);
    if (!lead)
        return false;
    lagi::tasks::register_work_area_disposer(lead,
        [](void* p){delete static_cast<LagiGarilMultiLeadTask*>(p);});
    lead->m0_fileBundle=resource->m0_fileBundle;
    lead->m4_vd1Allocation=resource->m4_vd1Allocation;
    lead->link=&link;
    link.task=lead;
    link.state=MemberState::Pending;
    if (!lead->initialize(variant)) {
        LagiGarilMultiLeadTask::fail(lead);
        return false;
    }
    link.state=MemberState::Ready;
    return true;
}
