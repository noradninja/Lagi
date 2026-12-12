#include "lagi/vdp2_dirty_audit.h"
// Staged E022 native scene services. Include in the admitted scene TU only;
// the future owner must establish liveness and generation before each call.
#include "lagi/e022_background.h"
#include "lagi/disc_image.h"
#include "lagi/resident_video.h"
#include <vector>

bool lagiInitializeE022Background(sTownOverlay& overlay){
    lagi::E022BackgroundPlan p;
    if(overlay.m_base!=p.base||!lagi::decodeE022Background(overlay.m_data,overlay.m_dataSize,p)||
       !vdp2Controls.m4_pendingVdp2Regs||coefficientA0.size()!=512||coefficientA1.size()!=512)return false;
    std::array<std::vector<std::uint8_t>,2> files;
    for(unsigned i=0;i<files.size();++i)
        if(!lagi::disc::read_file(p.files[i],files[i])||files[i].size()!=p.fileSize[i])return false;
    reinitVdp2();initNBG1Layer();
    for(unsigned i=0;i<2;++i)asyncDmaCopy(overlay.getSaturnPtr(p.paletteSource[i]),getVdp2Cram(p.paletteDest[i]),0x200,0);
    const sLayerConfig rgb[]={{m2_CHCN,1},{m5_CHSZ,1},{m6_PNB,1},{m7_CNSM,0},{m27_RPMD,2},
        {m11_SCN,8},{m34_W0E,1},{m37_W0A,1},{m0_END,0}};
    const sLayerConfig a[]={{m31_RxKTE,1},{m0_END,0}},b[]={{m0_END,0}};
    setupRGB0(rgb);setupRotationParams(a);setupRotationParams2(b);
    for(unsigned i=0;i<2;++i){
        auto* dest=getVdp2Vram(p.fileDest[i]);std::memcpy(dest,files[i].data(),files[i].size());
        lagi::vdp2_dirty::markDestination(dest, files[i].size());
        lagi::resident_video::record_load(p.files[i],dest,files[i].size());
    }
    auto& regs=*vdp2Controls.m4_pendingVdp2Regs;
    regs.mE_RAMCTL=(regs.mE_RAMCTL&0xff00u)|0xb4u;regs.m10_CYCA0=0x13ff57ffu;
    setupRotationMapPlanes(0,p.maps[0]);setupRotationMapPlanes(1,p.maps[1]);
    setupVdp2Table(6,coefficientA0,coefficientA1,getVdp2Vram(0x20000),0x80);
    initRotationCoefficientTables(5,getVdp2Vram(0x24000));
    setVdp2VramU16(0x25000,0);setVdp2VramU16(0x25002,0);
    lagi::applyE022BackgroundRegisters(regs);vdp2Controls.m_isDirty=true;return true;
}

void lagiUpdateE022Background(lagi::E022BackgroundFrame& f){f.ground=0;}

bool lagiDrawE022Background(const lagi::E022BackgroundFrame& f){
    lagi::E022RotationFrame p;
    if(!vdp2Controls.m4_pendingVdp2Regs||vdp2Controls.m0_doubleBufferIndex>1||!lagi::makeE022RotationFrame(f,p))return false;
    auto index=vdp2Controls.m0_doubleBufferIndex;
    auto* bank=gVdp2CoefficientTables[0][index];
    if(!bank||bank->size()<424)return false;
    const auto focal=intDivide(f.projection[0],fixedPoint::fromInteger(f.projection[1]));
    auto pivot=[&](unsigned plane){auto& t=gCoefficientTables[plane][index];t.m34=t.m3C=p.pivotX;t.m36=t.m3E=p.pivotY;t.m38=p.pivotZ;t.m40=0;};
    beginRotationPass(0,focal);pivot(0);
    buildRotationMatrixPitchYaw(fixedPoint(p.pitch),fixedPoint(p.yaw));
    scaleRotationMatrix(fixedPoint(p.scale),fixedPoint(p.scale));writeRotationParams(fixedPoint(p.roll));
    const auto v=lagi::e022GroundTranslation(p,{gVdp2RotationMatrix.m[0][2].asS32(),
        gVdp2RotationMatrix.m[1][2].asS32(),gVdp2RotationMatrix.m[2][2].asS32()});
    gVdp2RotationMatrix.Mx=v[0];gVdp2RotationMatrix.My=v[1];gVdp2RotationMatrix.Mz=v[2];
    drawCinematicBar(6);commitRotationPass();
    const auto scroll=lagi::e022SkyScroll(f.rotation[1],computeRotationScrollOffset());
    beginRotationPass(1,focal);pivot(1);
    buildRotationMatrixRoll(fixedPoint(p.roll));
    const auto scaleY=intDivide(f.clipping[3]-f.clipping[1],0x00e00000);
    scaleRotationMatrix(intDivide(f.clipping[2]-f.clipping[0],0x01600000),scaleY);
    setRotationScrollOffset(scroll[0],scroll[1]);commitRotationPass();
    auto& regs=*vdp2Controls.m4_pendingVdp2Regs;
    regs.mC0_WPSX0=p.window[0];regs.mC2_WPSY0=p.window[1];regs.mC4_WPEX0=p.window[2];regs.mC6_WPEY0=p.window[3];
    vdp2Controls.m_isDirty=true;return true;
}
