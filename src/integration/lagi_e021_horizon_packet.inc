// 0602CAF4, called only by the E021 background Draw adapter.
#include "lagi/e021_rotation_frame.h"

bool lagiSubmitE021HorizonStrip(const lagi::E021HorizonStrip& strip){
    auto& ctx=graphicEngineStatus.m14_vdp1Context[0];
    if(ctx.mC>=1018||ctx.m1C>=1024||ctx.m0_currentVdp1WriteEA==mainContextVdp1[0].end()||
       !ctx.m20_pCurrentVdp1Packet||ctx.m20_pCurrentVdp1Packet>=ctx.m24_vdp1Packets+1024)return false;
    auto& cmd=*ctx.m0_currentVdp1WriteEA;cmd={};
    cmd.m0_CMDCTRL=strip.ctrl;cmd.m4_CMDPMOD=strip.pmod;cmd.m6_CMDCOLR=strip.color;
    cmd.mC_CMDXA=strip.coordinates[0];cmd.mE_CMDYA=strip.coordinates[1];
    cmd.m10_CMDXB=strip.coordinates[2];cmd.m12_CMDYB=strip.coordinates[3];
    cmd.m14_CMDXC=strip.coordinates[4];cmd.m16_CMDYC=strip.coordinates[5];
    cmd.m18_CMDXD=strip.coordinates[6];cmd.m1A_CMDYD=strip.coordinates[7];
    // Saturn MUL.L, MACL, SHLR16 (not a 64-bit fixed-point quotient).
    const auto reciprocal=std::uint32_t(graphicEngineStatus.m405C.m38_oneOverFarClip.asS32());
    ctx.m20_pCurrentVdp1Packet->m4_bucketTypes=std::uint16_t((strip.sortDepth*reciprocal)>>16);
    ctx.m20_pCurrentVdp1Packet->m6_vdp1EA=&cmd;
    // Authored maximum-depth horizon seam belongs above RBG0 but behind
    // actors. Use the existing background pass, not a foreground UI polygon.
    createVdp1ExtendedCommand(cmd)->depth=1.0f;
    ++ctx.m20_pCurrentVdp1Packet;++ctx.m0_currentVdp1WriteEA;++ctx.m1C;++ctx.mC;
    return true;
}
