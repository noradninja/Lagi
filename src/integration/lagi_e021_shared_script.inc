// Include from the future typed E021 overlay TU, after native town headers.
// These are ONLY the independently traced shared callbacks. They do not
// authorize E021 entry before its remaining actor/background services exist.
namespace {
s32 e021SetColorOffset(s32 value){
    // Original 06058D08: signed byte fade priority comparison, both buffers.
    if(static_cast<s8>(g_fadeControls.m_4D)>=static_cast<s8>(g_fadeControls.m_4C)){
        vdp2Controls.m20_registers[0].m112_CLOFSL=static_cast<u16>(value);
        vdp2Controls.m20_registers[1].m112_CLOFSL=static_cast<u16>(value);
        vdp2Controls.m_isDirty=true;
    }
    return 0;
}
s32 e021FadeMask(s32 color,s32 duration,s32 mask){
    // 06058D5C: each selected channel samples its own current color.
    // Do not synchronize the channels or introduce an independent host timer.
    if(mask&1)fadePalette(&g_fadeControls.m0_fade0,
        convertColorToU32ForFade(g_fadeControls.m0_fade0.m0_color),static_cast<u16>(color),duration);
    if(mask&2)fadePalette(&g_fadeControls.m24_fade1,
        convertColorToU32ForFade(g_fadeControls.m24_fade1.m0_color),static_cast<u16>(color),duration);
    return 0; // authored caller ignores result; host script ABI requires s32
}
}
void lagiBindE021SharedScriptFunctions(sKernelScriptFunctions& functions){
    functions.m_zeroArg[0x06057d54]={&townStartCutscenePlayback,"townStartCutscenePlayback"};
    functions.m_zeroArg[0x06057d76]={&townIsCutsceneDone,"townIsCutsceneDone"};
    functions.m_zeroArg[0x06057db4]={&townGetCutsceneHalfPosition,"townGetCutsceneHalfPosition"};
    functions.m_zeroArg[0x06057dec]={&townDeleteCutscene,"townDeleteCutscene"};
    functions.m_zeroArg[0x06057294]={&disableMainLogic,"disableMainLogic"};
    functions.m_zeroArg[0x060572a2]={&enableMainLogic,"enableMainLogic"};
    functions.m_oneArg[0x06057d2c]={&createEPKPlayer,"createEPKPlayer"};
    functions.m_oneArg[0x06058d08]={&e021SetColorOffset,"E021 color offset"};
    functions.m_threeArg[0x06058d5c]={&e021FadeMask,"E021 masked palette fade"};
}
