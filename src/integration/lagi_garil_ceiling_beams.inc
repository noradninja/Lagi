// BTL_A5_2 ceiling sprites, 06062A28..06062E54. Slot 6 owns the
// original SCRBTLA5.CGB allocation; use copied typed allocation fields.
#include "lagi/garil_ceiling_beams.h"
#include "kernel/vdp1Allocator.h"
#include "trigo.h"
#include "lagi/platform.h"

static lagi::GarilBeamVec lagiReadGarilBeamVec(const sVec3_FP& v) {
    return {v[0].asS32(),v[1].asS32(),v[2].asS32()};
}
struct LagiGarilCeilingBeam : public s_workAreaTemplateWithCopy<LagiGarilCeilingBeam> {
    sVec3_FP position{};
    s32 angle{};
    static void Update(LagiGarilCeilingBeam* self) {
        const auto z=gBattleManager->m10_battleOverlay->m18_dragon->m8_position[2].asS32();
        if(lagi::garilBeamPassed(z,self->position[2].asS32(),0x200000))self->getTask()->markFinished();
    }
    static void Draw(LagiGarilCeilingBeam* self) {
        if(!self->m4_vd1Allocation)return;
        sVec3_FP local(0,lagi::garilBeamLength,0),point,world,a,b;
        // The original performs view -> inverse-view -> view for the
        // rotated lower endpoint. Preserve the fixed-point round trips.
        pushCurrentMatrix();
        translateCurrentMatrix(&self->position);
        rotateCurrentMatrixShiftedZ(self->angle);
        transformAndAddVecByCurrentMatrix(&local,&point);
        transformAndAddVec(point,world,cameraProperties2.m28[0]);
        popMatrix();
        transformAndAddVecByCurrentMatrix(&self->position,&a);
        transformAndAddVecByCurrentMatrix(&world,&b);
        lagi::GarilBeamLine line{lagiReadGarilBeamVec(a),lagiReadGarilBeamVec(b)};
        const auto& clip=graphicEngineStatus.m405C;
        lagi::GarilBeamQuad q{};
        if(!lagi::projectGarilBeam(line,0x3000,0xa000,
            clip.m10_nearClipDistance.asS32(),clip.m14_farClipDistance.asS32(),
            clip.m18_widthScale.asS32(),clip.m1C_heightScale.asS32(),
            {clip.mC,clip.mE,clip.mA,clip.m8},{clip.m4,clip.m6,clip.m2,clip.m0},
            [](s32 y,s32 x){return atan2(y,x);},
            [](s32 angle){return getSin(angle).asS32();},
            [](s32 angle){return getCos(angle).asS32();},q))return;
        auto& ctx=graphicEngineStatus.m14_vdp1Context[0];
        if(ctx.mC>=1018 || ctx.m0_currentVdp1WriteEA==mainContextVdp1[0].end() ||
            ctx.m20_pCurrentVdp1Packet>=ctx.m24_vdp1Packets+1024)return;
        auto& cmd=*ctx.m0_currentVdp1WriteEA;cmd={};
        cmd.m0_CMDCTRL=lagi::garilBeamControl;cmd.m4_CMDPMOD=lagi::garilBeamMode;
        cmd.m6_CMDCOLR=lagi::garilBeamColor;
        cmd.m8_CMDSRCA=self->m4_vd1Allocation->m4_vdp1Memory+lagi::garilBeamSource;
        cmd.mA_CMDSIZE=lagi::garilBeamSize;
        cmd.mC_CMDXA=static_cast<s16>(q[0][0]);cmd.mE_CMDYA=static_cast<s16>(-q[0][1]);
        cmd.m10_CMDXB=static_cast<s16>(q[1][0]);cmd.m12_CMDYB=static_cast<s16>(-q[1][1]);
        cmd.m14_CMDXC=static_cast<s16>(q[2][0]);cmd.m16_CMDYC=static_cast<s16>(-q[2][1]);
        cmd.m18_CMDXD=static_cast<s16>(q[3][0]);cmd.m1A_CMDYD=static_cast<s16>(-q[3][1]);
        ctx.m20_pCurrentVdp1Packet->m4_bucketTypes=lagi::garilBeamBucket(line[1][2],clip.m38_oneOverFarClip.asS32());
        ctx.m20_pCurrentVdp1Packet->m6_vdp1EA=&cmd;
        ++ctx.m20_pCurrentVdp1Packet;++ctx.m0_currentVdp1WriteEA;++ctx.m1C;++ctx.mC;
        const float z0=float(line[0][2])/65536.f,z1=float(line[1][2])/65536.f;
        const float depths[4]={z0,z0,z1,z1};
        lagiRecordVdp1WorldDepth(&cmd,depths);
        static unsigned budget=3;
        if(budget){--budget;lagi::platform::logging::writef("[GarilCeilingBeam] draw CTRL=%04X PMOD=%04X COLR=%04X SRCA=%04X SIZE=%04X\n",
            unsigned(cmd.m0_CMDCTRL),unsigned(cmd.m4_CMDPMOD),unsigned(cmd.m6_CMDCOLR),unsigned(cmd.m8_CMDSRCA),unsigned(cmd.mA_CMDSIZE));}
    }
};
struct LagiGarilCeilingSpawner : public s_workAreaTemplate<LagiGarilCeilingSpawner> {
    npcFileDeleter* bundle{};
    lagi::GarilBeamVec origin{};
    unsigned row=7;
    bool paused{},ownsResource{};
    void spawn(unsigned index,bool forward) {
        static const LagiGarilCeilingBeam::TypedTaskDefinition def={nullptr,&LagiGarilCeilingBeam::Update,&LagiGarilCeilingBeam::Draw,nullptr};
        const auto p=lagi::garilBeamPosition(origin,index,forward,[](u32 ea){return readSaturnS32(g_BTL_A5_2->getSaturnPtr(ea));});
        auto* beam=createSubTaskWithCopy<LagiGarilCeilingBeam>(bundle,&def);
        if(!beam)return;
        beam->position={p[0],p[1],p[2]};
        beam->angle=lagi::garilBeamAngles[randomNumber()&3];
    }
    static void Init(LagiGarilCeilingSpawner* self) {
        self->bundle=allocateNPC(self,6);self->ownsResource=true;
        if(!self->bundle || !self->bundle->m4_vd1Allocation){self->getTask()->markFinished();return;}
        self->origin=lagiReadGarilBeamVec(gBattleManager->m10_battleOverlay->m18_dragon->m8_position);
        for(int i=7;i>=0;--i)self->spawn(unsigned(i),false);
        self->row=7;self->spawn(self->row,true);
        lagi::platform::logging::writef("[GarilCeilingBeam] init rows=8 forward=1 slot=6\n");
    }
    static void Update(LagiGarilCeilingSpawner* self) {
        auto* overlay=gBattleManager->m10_battleOverlay;
        const bool pause=(overlay->m8_gridTask->m1C8_flags&0x40)!=0;
        if(pause!=self->paused) {
            self->paused=pause;
            if(pause)self->bundle->getTask()->markPaused();else self->bundle->getTask()->clearPaused();
        }
        if(pause)return;
        const auto dragon=lagiReadGarilBeamVec(overlay->m18_dragon->m8_position);
        if(!lagi::garilBeamPassed(dragon[2],self->origin[2],0x80000))return;
        self->origin=dragon;self->row=lagi::nextGarilBeamRow(self->row);self->spawn(self->row,true);
    }
    static void Delete(LagiGarilCeilingSpawner* self) {
        if(self->ownsResource){self->ownsResource=false;decreaseNPCRefCount(6);}
    }
};
static void lagiCreateGarilCeilingBeams(p_workArea parent) {
    static const LagiGarilCeilingSpawner::TypedTaskDefinition def={&LagiGarilCeilingSpawner::Init,&LagiGarilCeilingSpawner::Update,nullptr,&LagiGarilCeilingSpawner::Delete};
    createSubTask<LagiGarilCeilingSpawner>(parent,&def);
}
