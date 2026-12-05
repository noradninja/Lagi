// Include only in the future native E021 TU, with common/VDP2, map6 and
// cinematicBarsTask declarations visible. Keep the shared coefficient owner.
#include "lagi/e021_rotation_frame.h"

// The caller owns the original 0602CAF4 polygon packet submission; it must
// provide a real implementation, not a no-op. No live task is registered yet.
bool lagiDrawE021Background(const lagi::E021RotationFrame& frame,
    bool (*submitStrip)(const lagi::E021HorizonStrip&)){
    lagi::E021RotationPass passes[2];
    if(!submitStrip||!vdp2Controls.m4_pendingVdp2Regs||vdp2Controls.m0_doubleBufferIndex>1||
       !lagi::makeE021RotationPass(frame,0,passes[0])||!lagi::makeE021RotationPass(frame,1,passes[1]))return false;
    // Actual shared coefficient generator writes up to 424 entries for
    // eRMM_params. Both banks must have been initialized before draw.
    for(unsigned plane=0;plane<2;++plane){
        auto* bank=gVdp2CoefficientTables[plane][vdp2Controls.m0_doubleBufferIndex];
        if(!bank||bank->size()<424)return false;
    }
    bool stripSubmitted=false;
    for(unsigned plane=0;plane<2;++plane){
        const auto& p=passes[plane];
        beginRotationPass(plane,fixedPoint(p.focal));
        auto& t=gCoefficientTables[plane][vdp2Controls.m0_doubleBufferIndex];
        t.m34=t.m3C=p.pivotX;t.m36=t.m3E=p.pivotY;t.m38=p.pivotZ;t.m40=0;
        buildRotationMatrixPitchYaw(fixedPoint(p.pitch),fixedPoint(p.yaw));
        scaleRotationMatrix(fixedPoint(p.scale),fixedPoint(p.scale));
        writeRotationParams(fixedPoint(p.roll));
        const auto v=lagi::e021RotationTranslation(p,{gVdp2RotationMatrix.m[0][2].asS32(),
            gVdp2RotationMatrix.m[1][2].asS32(),gVdp2RotationMatrix.m[2][2].asS32()});
        gVdp2RotationMatrix.Mx=v[0];gVdp2RotationMatrix.My=v[1];gVdp2RotationMatrix.Mz=v[2];
        drawCinematicBar(6+plane);commitRotationPass();
        if(plane==0)stripSubmitted=submitStrip(lagi::e021HorizonStrip(computeRotationScrollOffset()));
    }
    const auto window=lagi::e021Window(frame);auto* regs=vdp2Controls.m4_pendingVdp2Regs;
    regs->mC0_WPSX0=window[0];regs->mC2_WPSY0=window[1];regs->mC4_WPEX0=window[2];regs->mC6_WPEY0=window[3];
    vdp2Controls.m_isDirty=true;
    return stripSubmitted;
}
