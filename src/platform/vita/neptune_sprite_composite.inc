// Completed-VDP1 composition: accepted type3 RBG0/BACK route, or the
// register-gated type0 RBG0-ratio/NBG0/BACK route. Never per primitive.
#include "neptune_vdp1_color_banks.inc"
#include "neptune_vdp1_replay.inc"
#include "neptune_vdp1_history_frame.inc"
#if LAGI_BATTLE_VFX_TRACE
static bool g_battleVfxMeasure=false;
static unsigned g_battleVfxHistoryBeginUs=0,g_battleVfxClearUs=0;
static bool g_battleVfxClearSkipped=false;
#endif
// Called at an inactive native publication or movie boundary, on the render
// thread. Keep the legacy bank zero; retire the additional boss-only storage.
static void retireVdp1HistoryExtras() {
    if(!g_probeContext || (!g_vdp1ColorBanks[1].pixels && !g_vdp1ReplayScratch.pixels && !g_vdp1ReplayProgram))return;
    sceGxmFinish(g_probeContext);
    releaseVdp1HistoryFrameResources();
    releaseVdp1Replay();
    releaseVdp1ColorBank(g_vdp1ColorBanks[1]);
}
static SceGxmFragmentProgram* g_spriteCompositeProgram=nullptr;
static SceGxmShaderPatcherId g_spriteCompositeId{};
static bool g_spriteCompositeRegistered=false;
static void* g_spriteLookupPixels=nullptr;
static SceUID g_spriteLookupUid=-1;
static SceGxmTexture g_spriteLookupTexture{};
static const SceGxmProgramParameter *g_spriteGeometry=nullptr,*g_spriteBackColor=nullptr;
static SceGxmFragmentProgram* g_rbgRatioCompositeProgram=nullptr;
static SceGxmShaderPatcherId g_rbgRatioCompositeId{};
static bool g_rbgRatioCompositeRegistered=false,g_rbgRatioCompositeFrame=false;
static SceGxmFragmentProgram* g_rbgDiagnosticProgram=nullptr;
static SceGxmShaderPatcherId g_rbgDiagnosticId{};
static bool g_rbgDiagnosticRegistered=false;
static const SceGxmProgramParameter *g_diagGeometry=nullptr,*g_diagBack=nullptr,*g_diagState=nullptr,*g_diagInfo=nullptr;
static const SceGxmProgramParameter *g_rbgRatioGeometry=nullptr,*g_rbgRatioBack=nullptr,*g_rbgRatioState=nullptr;
static const SceGxmProgramParameter *g_rbgLineAddress=nullptr,*g_rbgLineRotation=nullptr;
// Small, frame-matched scanline palette; the final pass reuses sampler3.
// Like coefficient rows and raw VRAM, rewritten only with the previous
// render frame retired (producer free-slot + final sceGxmFinish).
static SceUID g_rbgLineColorRowsUid=-1;
static void* g_rbgLineColorRowsPixels=nullptr;
static SceGxmTexture g_rbgLineColorRowsTexture{};
static bool g_rbgLineColorRowsAttempted=false;
static SceUID g_rbgLineColorLookupUid=-1;
static void* g_rbgLineColorLookupPixels=nullptr;
static SceGxmTexture g_rbgLineColorLookupTexture{};
static bool g_rbgLineColorLookupAttempted=false;
static SceUID g_rbgLineColorMapUid=-1;
static void* g_rbgLineColorMapPixels=nullptr;
static SceGxmTexture g_rbgLineColorMapTexture{};
static bool g_rbgLineColorMapAttempted=false,g_rbgLineColorMapValid=false;
static lagi::RbgLineColorNativeMapPlan g_rbgLineColorMapPlan{};
static unsigned g_profileLineMode=0,g_profileLineMapPlanUs=0,g_profileLineMapExpandUs=0,g_profileLineMapUploadUs=0,g_profileLineMapReuse=0;
static float g_profileLineDot=0.f;
static unsigned g_profileLineFixedValid=0,g_profileLineFixedDot=0,g_profileLineRowSpecial=0;
static void resetRbgLineMapProfile() {
    g_profileLineDot=0.f;
    g_profileLineFixedValid=g_profileLineFixedDot=g_profileLineRowSpecial=0;
    g_profileLineMode=g_profileLineMapPlanUs=g_profileLineMapExpandUs=g_profileLineMapUploadUs=g_profileLineMapReuse=0;
}
static SceGxmFragmentProgram* g_rbgLineMapProgram=nullptr;
static SceGxmShaderPatcherId g_rbgLineMapId{};
static bool g_rbgLineMapRegistered=false,g_rbgLineMapProgramAttempted=false;
static const SceGxmProgramParameter *g_rbgLineMapGeometry=nullptr,*g_rbgLineMapBack=nullptr,*g_rbgLineMapState=nullptr;
static bool prepareRbgLineMapProgram() {
    if(g_rbgLineMapProgram)return true;
    if(g_rbgLineMapProgramAttempted)return false;
    g_rbgLineMapProgramAttempted=true;
    const auto* fp=reinterpret_cast<const SceGxmProgram*>(_binary_lagi_rbg_line_map_composite_f_gxp_start);
    const auto* vp=reinterpret_cast<const SceGxmProgram*>(_binary_lagi_texture_v_gxp_start);
    if(sceGxmProgramCheck(fp)<0)return false;
    if(sceGxmShaderPatcherRegisterProgram(g_probeShaderPatcher,fp,&g_rbgLineMapId)<0)return false;
    g_rbgLineMapRegistered=true;
    g_rbgLineMapGeometry=sceGxmProgramFindParameterByName(fp,"geometry");
    g_rbgLineMapBack=sceGxmProgramFindParameterByName(fp,"backColor");
    g_rbgLineMapState=sceGxmProgramFindParameterByName(fp,"rbgState");
    if(!g_rbgLineMapGeometry||!g_rbgLineMapBack||!g_rbgLineMapState)return false;
    return sceGxmShaderPatcherCreateFragmentProgram(g_probeShaderPatcher,g_rbgLineMapId,
        SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,SCE_GXM_MULTISAMPLE_NONE,nullptr,vp,&g_rbgLineMapProgram)>=0
        &&g_rbgLineMapProgram;
}
static void releaseRbgLineMapProgram() {
    if(g_probeShaderPatcher&&g_rbgLineMapProgram)
        sceGxmShaderPatcherReleaseFragmentProgram(g_probeShaderPatcher,g_rbgLineMapProgram);
    if(g_probeShaderPatcher&&g_rbgLineMapRegistered)
        sceGxmShaderPatcherUnregisterProgram(g_probeShaderPatcher,g_rbgLineMapId);
    g_rbgLineMapProgram=nullptr;g_rbgLineMapRegistered=false;g_rbgLineMapProgramAttempted=false;
    g_rbgLineMapGeometry=g_rbgLineMapBack=g_rbgLineMapState=nullptr;
}
static SceGxmFragmentProgram* g_rbgLineRowProgram=nullptr;
static SceGxmShaderPatcherId g_rbgLineRowId{};
static bool g_rbgLineRowRegistered=false,g_rbgLineRowProgramAttempted=false;
static const SceGxmProgramParameter *g_rbgLineRowGeometry=nullptr,*g_rbgLineRowBack=nullptr,*g_rbgLineRowState=nullptr;
static bool prepareRbgLineRowProgram() {
    if(g_rbgLineRowProgram)return true;
    if(g_rbgLineRowProgramAttempted)return false;
    g_rbgLineRowProgramAttempted=true;
    const auto* fp=reinterpret_cast<const SceGxmProgram*>(_binary_lagi_rbg_line_row_composite_f_gxp_start);
    const auto* vp=reinterpret_cast<const SceGxmProgram*>(_binary_lagi_texture_v_gxp_start);
    if(sceGxmProgramCheck(fp)<0)return false;
    if(sceGxmShaderPatcherRegisterProgram(g_probeShaderPatcher,fp,&g_rbgLineRowId)<0)return false;
    g_rbgLineRowRegistered=true;
    g_rbgLineRowGeometry=sceGxmProgramFindParameterByName(fp,"geometry");
    g_rbgLineRowBack=sceGxmProgramFindParameterByName(fp,"backColor");
    g_rbgLineRowState=sceGxmProgramFindParameterByName(fp,"rbgState");
    if(!g_rbgLineRowGeometry||!g_rbgLineRowBack||!g_rbgLineRowState)return false;
    return sceGxmShaderPatcherCreateFragmentProgram(g_probeShaderPatcher,g_rbgLineRowId,
        SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,SCE_GXM_MULTISAMPLE_NONE,nullptr,vp,&g_rbgLineRowProgram)>=0
        &&g_rbgLineRowProgram;
}
static void releaseRbgLineRowProgram() {
    if(g_probeShaderPatcher&&g_rbgLineRowProgram)
        sceGxmShaderPatcherReleaseFragmentProgram(g_probeShaderPatcher,g_rbgLineRowProgram);
    if(g_probeShaderPatcher&&g_rbgLineRowRegistered)
        sceGxmShaderPatcherUnregisterProgram(g_probeShaderPatcher,g_rbgLineRowId);
    g_rbgLineRowProgram=nullptr;g_rbgLineRowRegistered=false;g_rbgLineRowProgramAttempted=false;
    g_rbgLineRowGeometry=g_rbgLineRowBack=g_rbgLineRowState=nullptr;
}
// Optional dedicated shader for the same completed-image additive operation.
static SceGxmFragmentProgram* g_rbgSimpleAddProgram=nullptr;
static const SceGxmProgramParameter *g_rbgSimpleAddGeometry=nullptr,*g_rbgSimpleAddBack=nullptr;
#if LAGI_RBG_SIMPLE_ADD_COMPOSITE
static SceGxmShaderPatcherId g_rbgSimpleAddId{};
static bool g_rbgSimpleAddRegistered=false,g_rbgSimpleAddAttempted=false;
static bool prepareRbgSimpleAddProgram() {
    if(g_rbgSimpleAddProgram)return true;
    if(g_rbgSimpleAddAttempted)return false;
    g_rbgSimpleAddAttempted=true;
    const auto* fp=reinterpret_cast<const SceGxmProgram*>(_binary_lagi_rbg_simple_add_composite_f_gxp_start);
    const auto* vp=reinterpret_cast<const SceGxmProgram*>(_binary_lagi_texture_v_gxp_start);
    if(sceGxmProgramCheck(fp)<0)return false;
    if(sceGxmShaderPatcherRegisterProgram(g_probeShaderPatcher,fp,&g_rbgSimpleAddId)<0)return false;
    g_rbgSimpleAddRegistered=true;
    g_rbgSimpleAddGeometry=sceGxmProgramFindParameterByName(fp,"geometry");
    g_rbgSimpleAddBack=sceGxmProgramFindParameterByName(fp,"backColor");
    if(!g_rbgSimpleAddGeometry||!g_rbgSimpleAddBack)return false;
    return sceGxmShaderPatcherCreateFragmentProgram(g_probeShaderPatcher,g_rbgSimpleAddId,
        SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,SCE_GXM_MULTISAMPLE_NONE,nullptr,vp,&g_rbgSimpleAddProgram)>=0
        &&g_rbgSimpleAddProgram;
}
static void releaseRbgSimpleAddProgram() {
    if(g_probeShaderPatcher&&g_rbgSimpleAddProgram)
        sceGxmShaderPatcherReleaseFragmentProgram(g_probeShaderPatcher,g_rbgSimpleAddProgram);
    if(g_probeShaderPatcher&&g_rbgSimpleAddRegistered)
        sceGxmShaderPatcherUnregisterProgram(g_probeShaderPatcher,g_rbgSimpleAddId);
    g_rbgSimpleAddProgram=nullptr;g_rbgSimpleAddRegistered=false;g_rbgSimpleAddAttempted=false;
    g_rbgSimpleAddGeometry=g_rbgSimpleAddBack=nullptr;
}
#else
static bool prepareRbgSimpleAddProgram(){return false;}
static void releaseRbgSimpleAddProgram(){}
#endif
static void releaseRbgLineColorRows() {
    freeMovieMappedBlock(g_rbgLineColorRowsUid,g_rbgLineColorRowsPixels);
    freeMovieMappedBlock(g_rbgLineColorMapUid,g_rbgLineColorMapPixels);
    freeMovieMappedBlock(g_rbgLineColorLookupUid,g_rbgLineColorLookupPixels);
    g_rbgLineColorRowsPixels=nullptr;
    g_rbgLineColorMapPixels=nullptr;
    g_rbgLineColorMapAttempted=false;g_rbgLineColorMapValid=false;
    g_rbgLineColorLookupPixels=nullptr;
    g_rbgLineColorRowsAttempted=false;
    g_rbgLineColorLookupAttempted=false;
}
// Return the shader mode only after the entire current snapshot has been
// prepared and uploaded. Never bind an old row or lookup on failure.
static int prepareRbgLineColorRows(const lagi::RbgLineColorUniforms& line) {
    if(!LAGI_RBG_COEFFICIENT_ROWS)return 0;
    const auto& fixed=(unsigned(g_sceneRbg0.ctrl[0])&3u)==1u?
        g_sceneRbg0.fixedCoefficientB:g_sceneRbg0.fixedCoefficientA;
    if(fixed.valid && fixed.dot) {
#if LAGI_RBG_LINE_COLOR_NATIVE_MAP
        // Same retired-frame upload ownership as the existing row/lookup
        // textures. Do not publish mode 4 until the current snapshot is ready.
        static lagi::RbgLineColorNativeMap map{};
        static_assert(sizeof(map)==352u*224u*4u);
        if(!(g_spriteColor.bgon&1u)&&prepareRbgLineMapProgram()) {
            if(!g_rbgLineColorMapAttempted) {
                g_rbgLineColorMapAttempted=true;
                g_rbgLineColorMapValid=false;
                g_rbgLineColorMapPixels=probeGpuAlloc(sizeof(map),SCE_GXM_MEMORY_ATTRIB_READ,&g_rbgLineColorMapUid);
                if(!g_rbgLineColorMapPixels || sceGxmTextureInitLinearStrided(&g_rbgLineColorMapTexture,
                    g_rbgLineColorMapPixels,SCE_GXM_TEXTURE_FORMAT_A8B8G8R8,
                    lagi::rbgLineMapWidth,lagi::rbgLineMapHeight,lagi::rbgLineMapWidth*sizeof(std::uint32_t))<0) {
                    freeMovieMappedBlock(g_rbgLineColorMapUid,g_rbgLineColorMapPixels);
                } else {
                    sceGxmTextureSetMinFilter(&g_rbgLineColorMapTexture,SCE_GXM_TEXTURE_FILTER_POINT);
                    sceGxmTextureSetMagFilter(&g_rbgLineColorMapTexture,SCE_GXM_TEXTURE_FILTER_POINT);
                }
            }
            lagi::RbgLineColorNativeMapPlan plan;
            if(g_rbgLineColorMapPixels) {
                const auto planStart=sceKernelGetProcessTimeWide();
                const bool ready=lagi::prepareRbgLineColorNativeMap(g_sceneVdp2Raw,g_spriteColor.lineColor,
                    fixed,line.rotation[3],plan);
                const bool reuse=ready&&g_rbgLineColorMapValid&&plan==g_rbgLineColorMapPlan;
                g_profileLineMapPlanUs=static_cast<unsigned>(sceKernelGetProcessTimeWide()-planStart);
                if(ready) {
                    if(!reuse) {
                        const auto expandStart=sceKernelGetProcessTimeWide();
                        lagi::renderRbgLineColorNativeMap(plan,map);
                        const auto uploadStart=sceKernelGetProcessTimeWide();
                        g_profileLineMapExpandUs=static_cast<unsigned>(uploadStart-expandStart);
                        std::memcpy(g_rbgLineColorMapPixels,map.data(),sizeof(map));
                        g_profileLineMapUploadUs=static_cast<unsigned>(sceKernelGetProcessTimeWide()-uploadStart);
                        g_rbgLineColorMapPlan=plan;
                        g_rbgLineColorMapValid=true;
                    }
                    g_profileLineMapReuse=unsigned(reuse);
                    return 4;
                }
            }
        }
        // Conservative rejection/allocation/program failure retains the old lookup.
#endif
        static lagi::RbgLineColorLookup lookup{};
        if(!lagi::buildRbgLineColorLookup(g_sceneVdp2Raw,g_spriteColor.lineColor,
            fixed,line.rotation[3],lookup))return 0;
        static_assert(sizeof(lookup)==16384);
        if(!g_rbgLineColorLookupAttempted) {
            g_rbgLineColorLookupAttempted=true;
            g_rbgLineColorLookupPixels=probeGpuAlloc(sizeof(lookup),SCE_GXM_MEMORY_ATTRIB_READ,&g_rbgLineColorLookupUid);
            if(!g_rbgLineColorLookupPixels || sceGxmTextureInitLinear(&g_rbgLineColorLookupTexture,
                g_rbgLineColorLookupPixels,SCE_GXM_TEXTURE_FORMAT_F32F32_GR,
                lagi::rbgCoefficientLookupWidth,2u,0)<0) {
                freeMovieMappedBlock(g_rbgLineColorLookupUid,g_rbgLineColorLookupPixels);
                return 0;
            }
            sceGxmTextureSetMinFilter(&g_rbgLineColorLookupTexture,SCE_GXM_TEXTURE_FILTER_POINT);
            sceGxmTextureSetMagFilter(&g_rbgLineColorLookupTexture,SCE_GXM_TEXTURE_FILTER_POINT);
        }
        if(!g_rbgLineColorLookupPixels)return 0;
        std::memcpy(g_rbgLineColorLookupPixels,lookup.data(),sizeof(lookup));
        return 3;
    }
    lagi::RbgLineColorRows rows{};
    const bool ok=fixed.valid?
        lagi::buildRbgFixedLineColorRows(g_sceneVdp2Raw,g_spriteColor.lineColor,fixed,unsigned(line.address[3]),rows):
        lagi::buildRbgLineColorRows(g_sceneVdp2Raw,g_spriteColor.lineColor,line,rows);
    if(!ok)return 0;
    static_assert(sizeof(rows)==1024);
    if(!g_rbgLineColorRowsAttempted) {
        g_rbgLineColorRowsAttempted=true;
        g_rbgLineColorRowsPixels=probeGpuAlloc(sizeof(rows),SCE_GXM_MEMORY_ATTRIB_READ,&g_rbgLineColorRowsUid);
        if(!g_rbgLineColorRowsPixels || sceGxmTextureInitLinear(&g_rbgLineColorRowsTexture,
            g_rbgLineColorRowsPixels,SCE_GXM_TEXTURE_FORMAT_A8B8G8R8,256u,1u,0)<0) {
            freeMovieMappedBlock(g_rbgLineColorRowsUid,g_rbgLineColorRowsPixels);
            return 0;
        }
        sceGxmTextureSetMinFilter(&g_rbgLineColorRowsTexture,SCE_GXM_TEXTURE_FILTER_POINT);
        sceGxmTextureSetMagFilter(&g_rbgLineColorRowsTexture,SCE_GXM_TEXTURE_FILTER_POINT);
    }
    if(!g_rbgLineColorRowsPixels)return 0;
    std::memcpy(g_rbgLineColorRowsPixels,rows.data(),sizeof(rows));
    return 2;
}
static SceGxmFragmentProgram* g_spriteUiPriorityProgram=nullptr;
static SceGxmShaderPatcherId g_spriteUiPriorityId{};
static bool g_spriteUiPriorityRegistered=false,g_spriteUiPriorityFrame=false;
static const SceGxmProgramParameter *g_spriteUiPriorityGeometry=nullptr,*g_spriteUiTextureSize=nullptr;
static SceGxmShaderPatcherId g_nbg1NormalId{},g_nbg1SpecialId{};
static bool g_nbg1NormalRegistered=false,g_nbg1SpecialRegistered=false;
static SceGxmFragmentProgram* g_nbg1NormalProgram=nullptr;
static SceGxmFragmentProgram* g_nbg1SpecialAddProgram=nullptr;
static SceGxmFragmentProgram* g_nbg1SpecialRatioProgram=nullptr;
static SceGxmFragmentProgram* g_nbg1SpecialLineProgram=nullptr;
static const SceGxmProgramParameter* g_nbg1NormalGeometry=nullptr;
static const SceGxmProgramParameter* g_nbg1NormalSize=nullptr;
static const SceGxmProgramParameter* g_nbg1SpecialGeometry=nullptr;
static const SceGxmProgramParameter* g_nbg1SpecialSize=nullptr;
static const SceGxmProgramParameter* g_nbg1SpecialBlendParams=nullptr;
static bool sceneRbgLineColorUniforms(lagi::RbgLineColorUniforms& line);
static bool prepareNbg1DotPrograms() {
    lagi::RbgLineColorUniforms line{};
    const bool needLine=lagi::combinedRbgNbg1LineColor(g_spriteColor.lineColor,g_spriteColor.bgon) &&
        sceneRbgLineColorUniforms(line);
    if(g_nbg1NormalProgram && g_nbg1SpecialAddProgram &&
        g_nbg1SpecialRatioProgram && (!needLine || g_nbg1SpecialLineProgram))return true;
    const auto* vp=reinterpret_cast<const SceGxmProgram*>(_binary_lagi_texture_v_gxp_start);
    const auto* normal=reinterpret_cast<const SceGxmProgram*>(_binary_lagi_vdp2_nbg1_dot_0_f_gxp_start);
    const auto* special=reinterpret_cast<const SceGxmProgram*>(_binary_lagi_vdp2_nbg1_dot_1_f_gxp_start);
    if(sceGxmProgramCheck(normal)<0 || sceGxmProgramCheck(special)<0)return false;
    if(!g_nbg1NormalRegistered) {
        if(sceGxmShaderPatcherRegisterProgram(g_probeShaderPatcher,normal,&g_nbg1NormalId)<0)return false;
        g_nbg1NormalRegistered=true;
    }
    if(!g_nbg1SpecialRegistered) {
        if(sceGxmShaderPatcherRegisterProgram(g_probeShaderPatcher,special,&g_nbg1SpecialId)<0)return false;
        g_nbg1SpecialRegistered=true;
    }
    g_nbg1NormalGeometry=sceGxmProgramFindParameterByName(normal,"priorityGeometry");
    g_nbg1NormalSize=sceGxmProgramFindParameterByName(normal,"textureSize");
    g_nbg1SpecialGeometry=sceGxmProgramFindParameterByName(special,"priorityGeometry");
    g_nbg1SpecialSize=sceGxmProgramFindParameterByName(special,"textureSize");
    g_nbg1SpecialBlendParams=sceGxmProgramFindParameterByName(special,"nbg1BlendParams");
    if(!g_nbg1NormalGeometry || !g_nbg1SpecialGeometry ||
        !g_nbg1SpecialBlendParams || (kStochastic && (!g_nbg1NormalSize || !g_nbg1SpecialSize)))return false;
    if(!g_nbg1NormalProgram && sceGxmShaderPatcherCreateFragmentProgram(
        g_probeShaderPatcher,g_nbg1NormalId,SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
        SCE_GXM_MULTISAMPLE_NONE,nullptr,vp,&g_nbg1NormalProgram)<0)return false;
    SceGxmBlendInfo blend{};
    blend.colorFunc=SCE_GXM_BLEND_FUNC_ADD;
    blend.alphaFunc=SCE_GXM_BLEND_FUNC_ADD;
    blend.colorSrc=SCE_GXM_BLEND_FACTOR_ONE;
    blend.colorDst=SCE_GXM_BLEND_FACTOR_ONE;
    blend.alphaSrc=SCE_GXM_BLEND_FACTOR_ONE;
    blend.alphaDst=SCE_GXM_BLEND_FACTOR_ONE;
    blend.colorMask=SCE_GXM_COLOR_MASK_ALL;
    if(!g_nbg1SpecialAddProgram && sceGxmShaderPatcherCreateFragmentProgram(
        g_probeShaderPatcher,g_nbg1SpecialId,SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
        SCE_GXM_MULTISAMPLE_NONE,&blend,vp,&g_nbg1SpecialAddProgram)<0)return false;
    blend.colorSrc=SCE_GXM_BLEND_FACTOR_SRC_ALPHA;
    blend.colorDst=SCE_GXM_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    if(!g_nbg1SpecialRatioProgram && sceGxmShaderPatcherCreateFragmentProgram(
        g_probeShaderPatcher,g_nbg1SpecialId,SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
        SCE_GXM_MULTISAMPLE_NONE,&blend,vp,&g_nbg1SpecialRatioProgram)<0)return false;
    // Same special-dot shader, but replacement rather than framebuffer
    // blending when LNCL is the second image. Allocate only when needed.
    if(needLine && !g_nbg1SpecialLineProgram && sceGxmShaderPatcherCreateFragmentProgram(
        g_probeShaderPatcher,g_nbg1SpecialId,SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
        SCE_GXM_MULTISAMPLE_NONE,nullptr,vp,&g_nbg1SpecialLineProgram)<0)return false;
    logging::writef("[VDP2NBG1Special] opaque/add/ratio programs ready line=%u\n",
        unsigned(g_nbg1SpecialLineProgram!=nullptr));
    return true;
}
static bool nbg1SpecialCompositeActive() {
    return g_spriteUiPriorityActive && (g_spriteColor.bgon&2u) &&
        (g_spriteColor.ccctl&2u) && g_nbg1NormalProgram &&
        g_nbg1SpecialAddProgram && g_nbg1SpecialRatioProgram;
}
static bool setNbg1DotPass(unsigned pass,unsigned width,unsigned height) {
    if(!nbg1SpecialCompositeActive() || pass>1u)return false;
    const bool add=(g_spriteColor.ccctl&0x100u)!=0u;
    lagi::RbgLineColorUniforms line{};
    std::uint16_t lineRgb=0;
    const bool diagnostic=(g_viewMode>=13 && g_viewMode<=17) && g_rbgDiagnosticProgram;
    const bool lineActive=pass && add && g_rbgRatioCompositeFrame && !diagnostic &&
        sceneRbgLineColorUniforms(line) &&
        lagi::readCombinedNbg1LineColor(g_sceneVdp2Raw,g_spriteColor.lineColor,g_spriteColor.bgon,lineRgb);
    if(lineActive && !g_nbg1SpecialLineProgram)return false;
    sceGxmSetFragmentProgram(g_probeContext,pass?
        (lineActive?g_nbg1SpecialLineProgram:(add?g_nbg1SpecialAddProgram:g_nbg1SpecialRatioProgram)):
        g_nbg1NormalProgram);
    void* ub=nullptr;
    if(sceGxmReserveFragmentDefaultUniformBuffer(g_probeContext,&ub)<0 || !ub)return false;
    const float geometry[4]={1.f/kGxmPitch,1.f/kHeight,
        float((g_spriteColor.prina>>8)&7u),0.f};
    sceGxmSetUniformDataF(ub,pass?g_nbg1SpecialGeometry:g_nbg1NormalGeometry,0,4,geometry);
    if(kStochastic) {
        const float size[4]={float(width),float(height),1.f/width,1.f/height};
        sceGxmSetUniformDataF(ub,pass?g_nbg1SpecialSize:g_nbg1NormalSize,0,4,size);
#if LAGI_DITHER_LOOKUP
        sceGxmSetFragmentTexture(g_probeContext,1,&g_ditherOffsetsTexture);
#endif
    }
    if(pass) {
        const float params[4]={lineActive?-1.f:(add?1.f:
            float(31u-(g_spriteColor.nbg1Ratio&31u))/32.f),
            lineActive?float(lineRgb&31u):0.f,lineActive?float((lineRgb>>5)&31u):0.f,
            lineActive?float((lineRgb>>10)&31u):0.f};
        static int previousLine=-1;
        if(previousLine!=int(lineActive)) {
            previousLine=int(lineActive);
            logging::writef("[NBG1LineColor] active=%u LNCLEN=%04X LCTA=%08X rgb=%04X\n",
                unsigned(lineActive),unsigned(g_spriteColor.lineColor.lnclen),
                unsigned(g_spriteColor.lineColor.lcta),unsigned(lineRgb));
        }
        sceGxmSetUniformDataF(ub,g_nbg1SpecialBlendParams,0,4,params);
    }
    sceGxmSetFragmentTexture(g_probeContext,2,&g_spriteLayerBank->texture);
    sceGxmSetFragmentTexture(g_probeContext,3,&g_spriteLookupTexture);
    return true;
}
// All consumers use the same frame-matched eligibility check. Do not
// permit the cinematic exception for unrelated VDP2 configurations.
static bool sceneRbgLineColorUniforms(lagi::RbgLineColorUniforms& line) {
    return g_sceneRbg0Enabled && g_sceneVdp2GpuRaw &&
        lagi::buildRbgLineColorUniforms(g_spriteColor.lineColor,g_spriteColor.bgon,
            unsigned(g_sceneRbg0.ctrl[0])&3u,unsigned(g_sceneRbg0.ctrl[1]),unsigned(g_sceneRbg0.ctrl[2]),
            g_sceneRbg0.coefficientA,g_sceneRbg0.coefficientB,
            lagi::rbgProjectionInverseXScale(false,kWidth,kHeight),line);
}
static bool prepareSpriteUiPriority() {
    if(!lagi::spriteUiPrioritySupported(g_spriteColor) || !g_vdp2TextValid)
        return false;
    // Camp's cinematic matte is drawn separately, after the world resolve
    // and before the subtitle plane. Its line-scroll sentinel does not
    // invalidate the supported RBG0/VDP1 color calculation or the NBG1/3
    // priority lookup. Keep the legacy restriction for other paths.
    if(readVdp2Be32(g_vdp2LineScroll,0)==0x01010000u) {
        lagi::RbgLineColorUniforms line{};
        // The separately drawn matte is also valid in the supported boss
        // arena route: world resolve -> NBG1 -> matte -> NBG3.
        const bool independentMatte=lagi::rbgLayerCompositeSupported(g_spriteColor) &&
            (g_sceneGameMode==2u || (g_sceneGameMode==4u && sceneRbgLineColorUniforms(line)));
        if(!independentMatte)return false;
    }
    if(g_spriteUiPriorityProgram)return true;
    const auto* fp=reinterpret_cast<const SceGxmProgram*>(_binary_lagi_vdp2_ui_priority_f_gxp_start);
    const auto* vp=reinterpret_cast<const SceGxmProgram*>(_binary_lagi_texture_v_gxp_start);
    if(sceGxmProgramCheck(fp)<0)return false;
    if(!g_spriteUiPriorityRegistered) {
        if(sceGxmShaderPatcherRegisterProgram(g_probeShaderPatcher,fp,&g_spriteUiPriorityId)<0)return false;
        g_spriteUiPriorityRegistered=true;
    }
    g_spriteUiPriorityGeometry=sceGxmProgramFindParameterByName(fp,"priorityGeometry");
    g_spriteUiTextureSize=sceGxmProgramFindParameterByName(fp,"textureSize");
    if(!g_spriteUiPriorityGeometry || (kStochastic && !g_spriteUiTextureSize))return false;
    // This atlas contains menu/window backing, not the Camp ground glow.
    // Preserve its established opaque/alpha-tested presentation even when
    // CCCTL enables NBG1 calculation; that register needs a per-pixel
    // VDP2 resolver, not a blanket GXM ONE+ONE UI blending state.
    return sceGxmShaderPatcherCreateFragmentProgram(g_probeShaderPatcher,g_spriteUiPriorityId,
        SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,SCE_GXM_MULTISAMPLE_NONE,nullptr,vp,
        &g_spriteUiPriorityProgram)>=0;
}
static bool setVdp2UiPriority(unsigned w,unsigned h,unsigned priority) {
    if(!g_spriteUiPriorityActive)return true;
    // Priority zero disables the native VDP2 layer.
    if(!priority || !g_spriteUiPriorityProgram)return false;
    sceGxmSetFragmentProgram(g_probeContext,g_spriteUiPriorityProgram);
    void* ub=nullptr;
    if(sceGxmReserveFragmentDefaultUniformBuffer(g_probeContext,&ub)<0 || !ub)return false;
    const float geometry[4]={1.f/kGxmPitch,1.f/kHeight,float(priority),0};
    sceGxmSetUniformDataF(ub,g_spriteUiPriorityGeometry,0,4,geometry);
    if(kStochastic) {
        const float size[4]={float(w),float(h),1.f/w,1.f/h};
        sceGxmSetUniformDataF(ub,g_spriteUiTextureSize,0,4,size);
#if LAGI_DITHER_LOOKUP
        sceGxmSetFragmentTexture(g_probeContext,1,&g_ditherOffsetsTexture);
#endif
    }
    sceGxmSetFragmentTexture(g_probeContext,2,&g_spriteLayerBank->texture);
    sceGxmSetFragmentTexture(g_probeContext,3,&g_spriteLookupTexture);
    return true;
}
static void releaseSpriteComposite() {
    releaseRbgLineColorRows();
    releaseRbgLineMapProgram();
    releaseRbgLineRowProgram();
    releaseRbgSimpleAddProgram();
    if(g_probeShaderPatcher) {
        if(g_nbg1NormalProgram)sceGxmShaderPatcherReleaseFragmentProgram(g_probeShaderPatcher,g_nbg1NormalProgram);
        if(g_nbg1SpecialAddProgram)sceGxmShaderPatcherReleaseFragmentProgram(g_probeShaderPatcher,g_nbg1SpecialAddProgram);
        if(g_nbg1SpecialRatioProgram)sceGxmShaderPatcherReleaseFragmentProgram(g_probeShaderPatcher,g_nbg1SpecialRatioProgram);
        if(g_nbg1SpecialLineProgram)sceGxmShaderPatcherReleaseFragmentProgram(g_probeShaderPatcher,g_nbg1SpecialLineProgram);
        if(g_nbg1NormalRegistered)sceGxmShaderPatcherUnregisterProgram(g_probeShaderPatcher,g_nbg1NormalId);
        if(g_nbg1SpecialRegistered)sceGxmShaderPatcherUnregisterProgram(g_probeShaderPatcher,g_nbg1SpecialId);
    }
    g_nbg1NormalProgram=g_nbg1SpecialAddProgram=g_nbg1SpecialRatioProgram=g_nbg1SpecialLineProgram=nullptr;
    g_nbg1NormalRegistered=g_nbg1SpecialRegistered=false;
    g_spriteUiPriorityActive=g_spriteUiPriorityFrame=false;
    g_rbgRatioCompositeFrame=false;
    if(g_probeShaderPatcher && g_rbgDiagnosticProgram)
        sceGxmShaderPatcherReleaseFragmentProgram(g_probeShaderPatcher,g_rbgDiagnosticProgram);
    g_rbgDiagnosticProgram=nullptr;
    if(g_probeShaderPatcher && g_rbgDiagnosticRegistered)
        sceGxmShaderPatcherUnregisterProgram(g_probeShaderPatcher,g_rbgDiagnosticId);
    g_rbgDiagnosticRegistered=false;
    if(g_probeShaderPatcher && g_rbgRatioCompositeProgram)
        sceGxmShaderPatcherReleaseFragmentProgram(g_probeShaderPatcher,g_rbgRatioCompositeProgram);
    g_rbgRatioCompositeProgram=nullptr;
    if(g_probeShaderPatcher && g_rbgRatioCompositeRegistered)
        sceGxmShaderPatcherUnregisterProgram(g_probeShaderPatcher,g_rbgRatioCompositeId);
    g_rbgRatioCompositeRegistered=false;
    if(g_probeShaderPatcher && g_spriteUiPriorityProgram)
        sceGxmShaderPatcherReleaseFragmentProgram(g_probeShaderPatcher,g_spriteUiPriorityProgram);
    g_spriteUiPriorityProgram=nullptr;
    if(g_probeShaderPatcher && g_spriteUiPriorityRegistered)
        sceGxmShaderPatcherUnregisterProgram(g_probeShaderPatcher,g_spriteUiPriorityId);
    g_spriteUiPriorityRegistered=false;
    releaseVdp1HistoryFrameResources();
    releaseVdp1Replay();
    releaseVdp1ColorBanks();
    freeMovieMappedBlock(g_spriteLookupUid,g_spriteLookupPixels);
    if(g_probeShaderPatcher && g_spriteCompositeProgram)
        sceGxmShaderPatcherReleaseFragmentProgram(g_probeShaderPatcher,g_spriteCompositeProgram);
    g_spriteCompositeProgram=nullptr;
    if(g_probeShaderPatcher && g_spriteCompositeRegistered)
        sceGxmShaderPatcherUnregisterProgram(g_probeShaderPatcher,g_spriteCompositeId);
    g_spriteCompositeRegistered=false;
}
template<class Clear>
static bool prepareSpriteComposite(bool native,bool menu,NeptuneVdp1FrameScope& frame,Clear clear) {
    g_spriteUiPriorityActive=g_spriteUiPriorityFrame=false;
    g_rbgRatioCompositeFrame=false;
    const bool rbgRatio=lagi::rbgLayerCompositeSupported(g_spriteColor) &&
        (!(g_spriteColor.bgon&1) || (g_sceneNbg0.enabled && g_sceneNbg0Pixels));
    const bool type3=
        (g_spriteColor.ccctl&0x40) && (g_spriteColor.spctl&15)==3 &&
        !g_spriteColor.colorWindow && !(g_spriteColor.ccctl&0x610) &&
        !(g_spriteColor.bgon&0x5) && (g_spriteColor.spctl&0x20);
    const bool supported=LAGI_VDP2_SPRITE_COMPOSITE && native && !menu && !g_halfResolution &&
        (type3 || rbgRatio) &&
        g_sceneVdp2Vertices && g_sceneVdp2Indices;
    static std::uint64_t last=~std::uint64_t(0);
    static unsigned budget=32;
    const std::uint64_t key=std::uint64_t(g_spriteColor.ccctl) |
        (std::uint64_t(g_spriteColor.spctl)<<16) |
        (std::uint64_t(g_spriteColor.bgon)<<32) | (std::uint64_t(supported)<<63);
    if(LAGI_VDP2_SPRITE_COMPOSITE && budget && key!=last) {
        --budget;last=key;
        logging::writef("[VDP2SpriteComposite] active=%u CCCTL=%04X SPCTL=%04X BGON=%04X colorWindow=%02X menu=%u nativeFull=%u rbgRatio=%u SFPRMD=%04X SFCCMD=%04X CCRR=%04X\n",
            supported?1u:0u,g_spriteColor.ccctl,g_spriteColor.spctl,g_spriteColor.bgon,
            g_spriteColor.colorWindow,menu?1u:0u,native?1u:0u,unsigned(rbgRatio),
            g_spriteColor.specialPriority,g_spriteColor.specialColor,g_spriteColor.rbgRatio);
    }
    // SFCCMD=0008 configures per-dot NBG1 color calculation, not RBG0.
    // Record each background's actual mode without changing the RBG0
    // second-source path based on an unrelated layer's control bits.
    static std::uint64_t lastSpecialState=~std::uint64_t(0);
    const std::uint64_t specialState=
        std::uint64_t(g_spriteColor.specialColor) |
        (std::uint64_t(g_spriteColor.sfsel)<<16) |
        (std::uint64_t(g_spriteColor.sfcode)<<32) |
        (std::uint64_t(g_spriteColor.pncn1&0x100u)<<40);
    if(native && !menu && specialState!=lastSpecialState) {
        lastSpecialState=specialState;
        logging::writef("[VDP2SpecialColorModes] SFCCMD=%04X NBG0=%u NBG1=%u NBG2=%u NBG3=%u RBG0=%u CCCTL=%04X SFSEL=%04X SFCODE=%04X NBG1Mask=%02X PNCN1=%04X NBG1SCC=%u\n",
            g_spriteColor.specialColor,
            lagi::specialColorMode(g_spriteColor,0),
            lagi::specialColorMode(g_spriteColor,1),
            lagi::specialColorMode(g_spriteColor,2),
            lagi::specialColorMode(g_spriteColor,3),
            lagi::specialColorMode(g_spriteColor,4),
            g_spriteColor.ccctl,g_spriteColor.sfsel,g_spriteColor.sfcode,
            unsigned((g_spriteColor.sfsel&2u)
                ? ((g_spriteColor.sfcode>>8)&0xffu)
                : (g_spriteColor.sfcode&0xffu)),
            g_spriteColor.pncn1,unsigned(lagi::nbg1AuxiliarySpecialColor(g_spriteColor)));
    }
    if(!supported)return false;
    if(rbgRatio && !g_rbgRatioCompositeProgram) {
        const auto* fp=reinterpret_cast<const SceGxmProgram*>(_binary_lagi_rbg_ratio_composite_f_gxp_start);
        const auto* vp=reinterpret_cast<const SceGxmProgram*>(_binary_lagi_texture_v_gxp_start);
        if(sceGxmProgramCheck(fp)<0)return false;
        if(!g_rbgRatioCompositeRegistered) {
            if(sceGxmShaderPatcherRegisterProgram(g_probeShaderPatcher,fp,&g_rbgRatioCompositeId)<0)return false;
            g_rbgRatioCompositeRegistered=true;
        }
        g_rbgRatioGeometry=sceGxmProgramFindParameterByName(fp,"geometry");
        g_rbgRatioBack=sceGxmProgramFindParameterByName(fp,"backColor");
        g_rbgRatioState=sceGxmProgramFindParameterByName(fp,"rbgState");
        g_rbgLineAddress=sceGxmProgramFindParameterByName(fp,"lineAddress");
        g_rbgLineRotation=sceGxmProgramFindParameterByName(fp,"lineRotation");
        if(!g_rbgRatioGeometry || !g_rbgRatioBack || !g_rbgRatioState || !g_rbgLineAddress || !g_rbgLineRotation)return false;
        if(sceGxmShaderPatcherCreateFragmentProgram(g_probeShaderPatcher,g_rbgRatioCompositeId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,SCE_GXM_MULTISAMPLE_NONE,nullptr,vp,
            &g_rbgRatioCompositeProgram)<0)return false;
    }
    // Diagnostic shader stays separate from the production composition path.
    if(rbgRatio && (g_viewMode==13 || g_viewMode==14 || g_viewMode==15 || g_viewMode==16 || g_viewMode==17) && !g_rbgDiagnosticProgram) {
        const auto* fp=reinterpret_cast<const SceGxmProgram*>(_binary_lagi_rbg_diagnostic_f_gxp_start);
        const auto* vp=reinterpret_cast<const SceGxmProgram*>(_binary_lagi_texture_v_gxp_start);
        if(sceGxmProgramCheck(fp)>=0) {
            if(!g_rbgDiagnosticRegistered &&
               sceGxmShaderPatcherRegisterProgram(g_probeShaderPatcher,fp,&g_rbgDiagnosticId)>=0)
                g_rbgDiagnosticRegistered=true;
            if(g_rbgDiagnosticRegistered) {
                g_diagGeometry=sceGxmProgramFindParameterByName(fp,"geometry");
                g_diagBack=sceGxmProgramFindParameterByName(fp,"backColor");
                g_diagState=sceGxmProgramFindParameterByName(fp,"rbgState");
                g_diagInfo=sceGxmProgramFindParameterByName(fp,"debugInfo");
                if(g_diagGeometry && g_diagBack && g_diagState && g_diagInfo)
                    sceGxmShaderPatcherCreateFragmentProgram(g_probeShaderPatcher,g_rbgDiagnosticId,
                        SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,SCE_GXM_MULTISAMPLE_NONE,nullptr,vp,
                        &g_rbgDiagnosticProgram);
            }
        }
        if(!g_rbgDiagnosticProgram) {
            static unsigned failureBudget=2;
            if(failureBudget) {
                --failureBudget;
                logging::writef("[VDP1Diagnostic] shader unavailable; FULL compositor retained\n");
            }
        }
    }
    // Keep the flight shader separate: no extra WORLD branches/samplers in
    // the accepted type3 fragment path.
    if(!g_spriteCompositeProgram) {
        const auto* fp=reinterpret_cast<const SceGxmProgram*>(_binary_lagi_sprite_composite_f_gxp_start);
        const auto* vp=reinterpret_cast<const SceGxmProgram*>(_binary_lagi_texture_v_gxp_start);
        if(sceGxmProgramCheck(fp)<0)return false;
        if(!g_spriteCompositeRegistered) {
            if(sceGxmShaderPatcherRegisterProgram(g_probeShaderPatcher,fp,&g_spriteCompositeId)<0)return false;
            g_spriteCompositeRegistered=true;
        }
        if(sceGxmShaderPatcherCreateFragmentProgram(g_probeShaderPatcher,g_spriteCompositeId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,SCE_GXM_MULTISAMPLE_NONE,nullptr,vp,
            &g_spriteCompositeProgram)<0)return false;
        g_spriteGeometry=sceGxmProgramFindParameterByName(fp,"geometry");
        g_spriteBackColor=sceGxmProgramFindParameterByName(fp,"backColor");
        if(!g_spriteGeometry||!g_spriteBackColor) {
            releaseSpriteComposite();return false;
        }
    }
    if(!g_spriteLayerBank->pixels) {
        if(!ensureVdp1ColorBank(0))return false;
        logging::writef("[VDP2SpriteComposite] experimental type3 RBG0/BACK world pass ready; NBG1/3 UI retained separately\n");
    }
    if(!g_spriteLookupPixels) {
        g_spriteLookupPixels=probeGpuAlloc(256*4,
            static_cast<SceGxmMemoryAttribFlags>(SCE_GXM_MEMORY_ATTRIB_READ|SCE_GXM_MEMORY_ATTRIB_WRITE),
            &g_spriteLookupUid);
        if(!g_spriteLookupPixels)return false;
        if(sceGxmTextureInitLinear(&g_spriteLookupTexture,g_spriteLookupPixels,
            SCE_GXM_TEXTURE_FORMAT_A8B8G8R8,256,1,0)<0) {
            freeMovieMappedBlock(g_spriteLookupUid,g_spriteLookupPixels);return false;
        }
        sceGxmTextureSetMinFilter(&g_spriteLookupTexture,SCE_GXM_TEXTURE_FILTER_POINT);
        sceGxmTextureSetMagFilter(&g_spriteLookupTexture,SCE_GXM_TEXTURE_FILTER_POINT);
        logging::writef("[VDP2SpriteComposite] register decision lookup ready (256 entries)\n");
    }
    // Previous frame completes before this preparation; no in-flight texture
    // is mutated. This table contains only published register decisions.
    auto* lookup=static_cast<std::uint32_t*>(g_spriteLookupPixels);
    for(unsigned i=0;i<256;++i)lookup[i]=lagi::spriteCompositeLookup(g_spriteColor,i);
    g_spriteUiPriorityFrame=prepareSpriteUiPriority();
    if(g_spriteUiPriorityFrame && (g_spriteColor.bgon&2u) &&
        (g_spriteColor.ccctl&2u) && !prepareNbg1DotPrograms()) {
        static unsigned errorBudget=4;
        if(errorBudget) {--errorBudget;logging::writef(
            "[VDP2NBG1Special] shader unavailable; using original NBG1 path\n");}
    }
    if(rbgRatio && (g_spriteColor.bgon&0xAu) && !g_spriteUiPriorityFrame) {
        // Preserve NBG1/3 versus completed VDP1 sprite priorities,
        // including Camp's NBG1 additive calculation.
        static unsigned uiFailures=0;
        if(uiFailures++<4)logging::writef("[VDP2SpriteComposite] RBG ratio resolve unavailable: native UI priority mask not ready textValid=%u matte=%u mode=%u LNCLEN=%04X\n",
            unsigned(g_vdp2TextValid),unsigned(readVdp2Be32(g_vdp2LineScroll,0)==0x01010000u),
            unsigned(g_sceneGameMode),unsigned(g_spriteColor.lineColor.lnclen));
        return false;
    }
    static int previousPriorityUi=-1;
    if(previousPriorityUi!=int(g_spriteUiPriorityFrame)) {
        previousPriorityUi=int(g_spriteUiPriorityFrame);
        logging::writef("[VDP2UiPriority] active=%u PRINA=%04X PRINB=%04X PRISA=%04X PRISB=%04X\n",
            unsigned(g_spriteUiPriorityFrame),g_spriteColor.prina,g_spriteColor.prinb,
            g_spriteColor.priority[0],g_spriteColor.priority[1]);
    }
    // Raw +4/+5 observations do not authorize replay. Only a scoped
    // authored request enables retain-with-swap on this publication.
    const bool retain=g_sceneVdp1Control.control.request!=0;
#if LAGI_VDP1_REPLAY_SKIP_CLEAR
    // First allocation still receives the original pitched clear. A later
    // scratch descriptor comes from a previously initialized retired bank.
    const bool scratchAlreadyAllocated=g_vdp1ReplayScratch.pixels!=nullptr;
#endif
    if(g_viewMode==7 && g_sceneVdp1Control.control.epoch) {
        const unsigned layout=(g_spriteColor.spctl&15u) |
            (unsigned(rbgRatio)<<4) | (unsigned(g_spriteUiPriorityFrame)<<5);
#if LAGI_BATTLE_VFX_TRACE
        const auto historyStart=g_battleVfxMeasure?sceKernelGetProcessTimeWide():0u;
#endif
        // No scene, encounter, cutscene or dragon-form identity here. The
        // authored request and valid history select retention; the surface
        // contract alone selects the experimental implementation.
        const bool allowDirect=
#if LAGI_VDP1_DIRECT_RETAIN_COLOR
            !g_halfResolution && viewerRenderWidth()==kWidth &&
            viewerRenderHeight()==kHeight && viewerRenderPitch()==kGxmPitch &&
            kMultisampleMode==SCE_GXM_MULTISAMPLE_NONE && !g_gpuPassSample
#if LAGI_VDP1_RETAIN_COLOR_PROBE
            && g_vdp1RetainColorProbePassed
#endif
            ;
#else
            false;
#endif
        const bool historyReady=frame.begin(g_sceneVdp1Control,layout,retain,allowDirect);
#if LAGI_BATTLE_VFX_TRACE
        if(g_battleVfxMeasure)g_battleVfxHistoryBeginUs=static_cast<unsigned>(sceKernelGetProcessTimeWide()-historyStart);
#endif
        if(!historyReady && retain)return false;
    } else if(retain)return false;
    // Experimental, opt-in: replay is the first draw, overwriting the
    // entire visible scratch color/metadata surface with an unblended
    // point-sampled quad. Existing depth initialization, failure handling,
    // descriptor exchange, final GPU finish and receipt wait are unchanged.
    // Restrict to the known native battle FULL RBG-ratio path; diagnostic
    // views, initial allocations, ordinary frames and other paths still clear.
    bool skipClear=frame.preservesInPlace();
#if LAGI_VDP1_REPLAY_SKIP_CLEAR
    skipClear=skipClear || (retain && scratchAlreadyAllocated && frame.willReplay() &&
        g_spriteLayerBank==&g_vdp1ReplayScratch && g_sceneGameMode==4u &&
        g_viewMode==7 && rbgRatio && !g_halfResolution &&
        viewerRenderWidth()==kWidth && viewerRenderHeight()==kHeight &&
        viewerRenderPitch()==kGxmPitch && !g_gpuPassSample);
#endif
#if LAGI_BATTLE_VFX_TRACE
    const auto clearStart=g_battleVfxMeasure && !skipClear?sceKernelGetProcessTimeWide():0u;
    if(g_battleVfxMeasure)g_battleVfxClearSkipped=skipClear;
#endif
    const bool cleared=skipClear || clear(
        static_cast<std::uint32_t*>(g_spriteLayerBank->pixels),kWidth,kHeight,kGxmPitch);
#if LAGI_BATTLE_VFX_TRACE
    if(g_battleVfxMeasure && !skipClear)g_battleVfxClearUs=static_cast<unsigned>(sceKernelGetProcessTimeWide()-clearStart);
#endif
    if(!cleared) {
        frame.cancel();return false;
    }
    g_rbgRatioCompositeFrame=rbgRatio;
    return true;
}
static bool finishSpriteComposite(SceGxmRenderTarget* target,SceGxmColorSurface* destination,
    SceGxmSyncObject* sync) {
    const int worldEndResult=sceGxmEndScene(g_probeContext,nullptr,nullptr);
#if NEPTUNE_RESIDENT_MODEL_GEOMETRY
    if (worldEndResult<0) faultGeometryEpoch();
#endif
    // EndScene is attempted exactly once for the world layer. Do not
    // sample an unsuccessful store or open a final scene after failure.
    if(worldEndResult<0)return false;
    // Camp circle depth A/B: the ONLY state changed between two adjacent
    // frames is the depth policy of polygons 626..637. Compare the completed
    // VDP1 world surface, before RBG0 composition, within their projected
    // screen-space rectangle. This is a diagnostic *difference mask*, not
    // proof that any individual pixel belongs exclusively to the circle.
    // Results can be contaminated by scene/camera motion between frames.
    // No additional render target, shader, or persistent output modification.
    if(g_viewMode==24 && g_circleDepthCompareActive &&
       g_circleDepthCompareScene==g_sceneGameMode &&
       g_circleDepthCompareFrame<=8u && g_spriteLayerBank->pixels) {
        static std::vector<std::uint32_t> baseline;
        static int baselineX=0,baselineY=0,baselineW=0,baselineH=0;
        static unsigned baselineFrame=0;
        const int left=std::max(0,int(std::floor(g_circleDepthCompareRect[0])));
        const int top=std::max(0,int(std::floor(g_circleDepthCompareRect[1])));
        const int right=std::min(kWidth,int(std::ceil(g_circleDepthCompareRect[2])));
        const int bottom=std::min(kHeight,int(std::ceil(g_circleDepthCompareRect[3])));
        const int width=std::max(0,right-left),height=std::max(0,bottom-top);
        if(width && height) {
            const auto start=sceKernelGetProcessTimeWide();
            sceGxmFinish(g_probeContext);
            const auto* pixels=static_cast<const std::uint32_t*>(g_spriteLayerBank->pixels);
            if(g_circleDepthComparePhase==0u) {
                baseline.resize(std::size_t(width)*height);
                for(int y=0;y<height;++y)
                    std::memcpy(baseline.data()+std::size_t(y)*width,
                        pixels+std::size_t(top+y)*kGxmPitch+left,
                        std::size_t(width)*sizeof(std::uint32_t));
                baselineX=left;baselineY=top;
                baselineW=width;baselineH=height;
                baselineFrame=g_circleDepthCompareFrame;
                logging::writef("[CampCircleDepthCoverage] phase=A frame=%u rect=(%d,%d)-(%d,%d) pixels=%u gpuReadUs=%u\n",
                    baselineFrame,left,top,right,bottom,unsigned(baseline.size()),
                    unsigned(sceKernelGetProcessTimeWide()-start));
            } else {
                const bool paired=baselineFrame+1u==g_circleDepthCompareFrame &&
                    left==baselineX && top==baselineY &&
                    width==baselineW && height==baselineH &&
                    baseline.size()==std::size_t(width)*height;
                if(!paired) {
                    logging::writef("[CampCircleDepthCoverage] phase=B frame=%u comparable=0 reason=region-or-frame-changed A=%u (%d,%d %dx%d) B=(%d,%d %dx%d)\n",
                        g_circleDepthCompareFrame,baselineFrame,baselineX,baselineY,
                        baselineW,baselineH,left,top,width,height);
                } else {
                    unsigned changed=0,appeared=0,disappeared=0,
                        replaced=0,aPresent=0,bPresent=0;
                    int minX=right,minY=bottom,maxX=left,maxY=top;
                    for(int y=0;y<height;++y) {
                        const auto* row=pixels+std::size_t(top+y)*kGxmPitch+left;
                        for(int x=0;x<width;++x) {
                            const auto a=baseline[std::size_t(y)*width+x];
                            const auto b=row[x];
                            const bool aVisible=(a>>24u)>=128u;
                            const bool bVisible=(b>>24u)>=128u;
                            aPresent+=unsigned(aVisible);
                            bPresent+=unsigned(bVisible);
                            if(a==b)continue;
                            ++changed;
                            appeared+=unsigned(!aVisible && bVisible);
                            disappeared+=unsigned(aVisible && !bVisible);
                            replaced+=unsigned(aVisible && bVisible);
                            minX=std::min(minX,left+x);
                            minY=std::min(minY,top+y);
                            maxX=std::max(maxX,left+x);
                            maxY=std::max(maxY,top+y);
                        }
                    }
                    logging::writef("[CampCircleDepthCoverage] phase=B frame=%u comparable=1 rect=(%d,%d)-(%d,%d) testedPixels=%u Avisible=%u Bvisible=%u rawChanged=%u appeared=%u disappeared=%u replaced=%u diffBbox=(%d,%d)-(%d,%d) gpuReadUs=%u caution=adjacent-frame-motion\n",
                        g_circleDepthCompareFrame,left,top,right,bottom,
                        unsigned(std::size_t(width)*height),aPresent,bPresent,
                        changed,appeared,disappeared,replaced,
                        changed?minX:-1,changed?minY:-1,
                        changed?maxX:-1,changed?maxY:-1,
                        unsigned(sceKernelGetProcessTimeWide()-start));
                }
                baselineFrame=0u;
            }
        }
    }
    // Diagnostic-only sparse readback. The GPU must finish the world pass
    // before the CPU inspects the native selector bytes. Sample twice, well
    // after Camp has settled, then never force this stall again.
    if(g_rbgRatioCompositeFrame && g_spriteLayerBank->pixels) {
        // The first eligible frames may precede late native object
        // submissions. A fixed 60/180-frame audit can therefore sample a
        // partial VDP1 image and incorrectly report that no lower-priority
        // sprite pixels exist. Wait until the published polygon set has
        // remained unchanged for 60 eligible frames, then sample that set.
        // Reset the finite budget if a later scene/visible-set growth occurs.
        static unsigned lastPolygonCount=0u,stableFrames=0u,readbacks=0u;
        const unsigned polygonCount=static_cast<unsigned>(
            g_sceneCpuMesh.polygonRecords.size());
        if(polygonCount!=lastPolygonCount) {
            lastPolygonCount=polygonCount;
            stableFrames=0u;
            readbacks=0u;
        } else if(stableFrames<240u) {
            ++stableFrames;
        }
        if(polygonCount && readbacks<2 &&
            (stableFrames==60u || stableFrames==180u)) {
            const auto start=sceKernelGetProcessTimeWide();
            sceGxmFinish(g_probeContext);
            const auto a=lagi::auditVdp1SurfacePriorities(
                static_cast<const std::uint32_t*>(g_spriteLayerBank->pixels),
                kWidth,kHeight,kGxmPitch,16u,g_spriteColor);
            logging::writef("[VDP1SurfacePriority] sample=%u frames=%u pixels=%u empty=%u half=%u indexed=%u direct=%u unknown=%u belowRbg=%u equalRbg=%u aboveRbg=%u noPriority=%u PRIR=%04X PRISA=%04X PRISB=%04X waitAndScanUs=%u\n",
                ++readbacks,stableFrames,a.samples,a.empty,a.half,a.indexed,
                a.direct,a.unknown,a.below,a.equal,a.above,
                a.nonzeroWithoutPriority,g_spriteColor.prir,g_spriteColor.priority[0],
                g_spriteColor.priority[1],
                unsigned(sceKernelGetProcessTimeWide()-start));
            logging::writef("[VDP1SurfaceAuditContext] polygons=%u stableFrames=%u decodedIndexed=%u direct=%u belowRbg=%u\n",
                polygonCount,stableFrames,a.indexed,a.direct,a.below);
            // Reuse this existing finite GPU wait: no extra readbacks,
            // render passes, or per-frame CPU/GPU synchronization.
            if(g_vdp1CircleAuditCount &&
                g_vdp1CircleAuditScene==g_sceneGameMode) {
                const auto* pixels=static_cast<const std::uint32_t*>(g_spriteLayerBank->pixels);
                logging::writef("[VDP1CirclePixelAudit] sample=%u count=%u scene=%u PRIR=%04X SPCTL=%04X\n",
                    readbacks,g_vdp1CircleAuditCount,g_sceneGameMode,
                    g_spriteColor.prir,g_spriteColor.spctl);
                for(unsigned probe=0;probe<g_vdp1CircleAuditCount;++probe) {
                    const auto& at=g_vdp1CircleAuditPoints[probe];
                    if(at.x<0||at.y<0||at.x>=kWidth||at.y>=kHeight)continue;
                    const auto pixel=pixels[std::size_t(at.y)*kGxmPitch+unsigned(at.x)];
                    const unsigned code=pixel>>24u;
                    const unsigned decision=lagi::spriteCompositeLookup(g_spriteColor,code);
                    logging::writef("[VDP1CirclePixel] probe=%u at=%d,%d circle=%u overlap=%u raw=%08X code=%u priority=%u operation=%u belowRbg=%u\n",
                        probe,at.x,at.y,at.circle,at.other,pixel,code,
                        (decision>>24u)&255u,(decision>>8u)&255u,
                        unsigned(((decision>>24u)&255u)<(g_spriteColor.prir&7u)));
                }
            }
            logging::writef("[VDP1SurfaceRegions] below=%u,%u,%u/%u,%u,%u/%u,%u,%u above=%u,%u,%u/%u,%u,%u/%u,%u,%u\n",
                a.regionsBelow[0],a.regionsBelow[1],a.regionsBelow[2],
                a.regionsBelow[3],a.regionsBelow[4],a.regionsBelow[5],
                a.regionsBelow[6],a.regionsBelow[7],a.regionsBelow[8],
                a.regionsAbove[0],a.regionsAbove[1],a.regionsAbove[2],
                a.regionsAbove[3],a.regionsAbove[4],a.regionsAbove[5],
                a.regionsAbove[6],a.regionsAbove[7],a.regionsAbove[8]);
        }
    }
    if(g_gpuPassSample) {
        const auto start=sceKernelGetProcessTimeWide();
        sceGxmFinish(g_probeContext);
        g_gpuPassWorldWaitUs=static_cast<unsigned>(sceKernelGetProcessTimeWide()-start);
#if LAGI_NATIVE_SHADOW_TRACE
        // This is the existing timed world-pass drain, not another GPU wait.
        // Read only the completed full-resolution native surface.
        if(g_nativeShadowProbeCount && g_spriteLayerBank->pixels &&
            viewerRenderWidth()==kWidth && viewerRenderHeight()==kHeight &&
            viewerRenderPitch()==kGxmPitch &&
            g_nativeShadowPublication==azel_bridge::published_frame_number()) {
            const auto* pixels=static_cast<const std::uint32_t*>(g_spriteLayerBank->pixels);
            for(unsigned j=0;j<g_nativeShadowProbeCount;++j) {
                const auto& p=g_nativeShadowProbes[j];
                if(p.x>=kWidth||p.y>=kHeight)continue;
                const auto raw=pixels[std::size_t(p.y)*kGxmPitch+p.x];
                const unsigned code=raw>>24u;
                const unsigned decision=lagi::spriteCompositeLookup(g_spriteColor,code);
                logging::writef("[NativeShadowPixel] publication=%llu at=%u,%u shadow=%u ground=%u raw=%08X code=%u priority=%u operation=%u rbgPriority=%u boundsOnly=1\n",
                    static_cast<unsigned long long>(g_nativeShadowPublication),
                    p.x,p.y,p.shadow,p.ground,raw,code,(decision>>24u)&255u,
                    (decision>>8u)&255u,unsigned(g_spriteColor.prir&7u));
            }
        }
#endif
        g_gpuPassFinalStartUs=sceKernelGetProcessTimeWide();
    }
    if(sceGxmBeginScene(g_probeContext,0,target,nullptr,nullptr,sync,destination,nullptr)<0)return false;
    // A false return after BeginScene owns cleanup of this final scene.
    // The caller only retires GPU work, never ends an unknown scene.
    const auto abortFinalScene=[]() {
        sceGxmEndScene(g_probeContext,nullptr,nullptr);
        return false;
    };
    sceGxmSetVertexProgram(g_probeContext,g_textureVertexProgram);
    const bool diagnostic=g_rbgRatioCompositeFrame &&
        (g_viewMode==13 || g_viewMode==14 || g_viewMode==15 || g_viewMode==16 || g_viewMode==17) && g_rbgDiagnosticProgram;
    lagi::RbgLineColorUniforms line{};
    const bool lineActive=g_rbgRatioCompositeFrame&&!diagnostic&&sceneRbgLineColorUniforms(line);
    const int preparedLineMode=lineActive?prepareRbgLineColorRows(line):0;
    const int lineMode=preparedLineMode?preparedLineMode:(lineActive?1:0);
    g_profileLineMode=static_cast<unsigned>(lineMode);
    if(lineActive) {
        const auto& fixed=(unsigned(g_sceneRbg0.ctrl[0])&3u)==1u?
            g_sceneRbg0.fixedCoefficientB:g_sceneRbg0.fixedCoefficientA;
        g_profileLineDot=line.rotation[2];
        g_profileLineFixedValid=unsigned(fixed.valid);
        g_profileLineFixedDot=fixed.dot;
    }
    const bool nativeMap=lineMode==4;
    // Mode 2 already owns a successfully uploaded frame-matched row texture.
    // A failed program registration/patch keeps the legacy mode-2 shader.
    const bool nativeRows=LAGI_RBG_LINE_ROW_COMPOSITE && lineMode==2 &&
        !(g_spriteColor.bgon&1u) && prepareRbgLineRowProgram();
    g_profileLineRowSpecial=unsigned(nativeRows);
    const bool simpleAdd=LAGI_RBG_SIMPLE_ADD_COMPOSITE && g_rbgRatioCompositeFrame &&
        !diagnostic && lineMode==0 && lagi::rbgSimpleAddRegisterSubset(g_spriteColor) &&
        prepareRbgSimpleAddProgram();
    static int previousSimpleAdd=-1;
    if(previousSimpleAdd!=int(simpleAdd)) {
        previousSimpleAdd=int(simpleAdd);
        logging::writef("[RBG0SimpleAdd] active=%u BGON=%04X CCCTL=%04X lineMode=%d\n",
            unsigned(simpleAdd),unsigned(g_spriteColor.bgon),unsigned(g_spriteColor.ccctl),lineMode);
    }
    sceGxmSetFragmentProgram(g_probeContext,diagnostic?g_rbgDiagnosticProgram:
        (simpleAdd?g_rbgSimpleAddProgram:(nativeMap?g_rbgLineMapProgram:(nativeRows?g_rbgLineRowProgram:
            (g_rbgRatioCompositeFrame?g_rbgRatioCompositeProgram:g_spriteCompositeProgram)))));
    sceGxmSetCullMode(g_probeContext,SCE_GXM_CULL_NONE);
    sceGxmSetFrontDepthFunc(g_probeContext,SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetBackDepthFunc(g_probeContext,SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetFrontDepthWriteEnable(g_probeContext,SCE_GXM_DEPTH_WRITE_DISABLED);
    sceGxmSetBackDepthWriteEnable(g_probeContext,SCE_GXM_DEPTH_WRITE_DISABLED);
    sceGxmSetFrontPolygonMode(g_probeContext,SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
    sceGxmSetBackPolygonMode(g_probeContext,SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
    sceGxmSetDefaultRegionClipAndViewport(g_probeContext,kWidth-1,kHeight-1);
    void *v=nullptr,*f=nullptr;
    if(sceGxmReserveVertexDefaultUniformBuffer(g_probeContext,&v)<0 || !v ||
        sceGxmReserveFragmentDefaultUniformBuffer(g_probeContext,&f)<0 || !f)return abortFinalScene();
    const auto identity=viewerIdentity();
    sceGxmSetUniformDataF(v,g_textureWvpParam,0,16,identity.m);
    const float geometry[4]={float(kWidth)/kGxmPitch,1,g_sceneRbg0Enabled?1.f:0.f,float(g_spriteColor.prir&7)};
    const unsigned nativeBack=g_sceneRbg0.backColor;
    const float back[4]={float(nativeBack&31)/31,float((nativeBack>>5)&31)/31,float((nativeBack>>10)&31)/31,1};
    const float black[4]={0,0,0,1}; // Preserve accepted type3 back-screen behavior.
    sceGxmSetUniformDataF(f,diagnostic?g_diagGeometry:(simpleAdd?g_rbgSimpleAddGeometry:(nativeMap?g_rbgLineMapGeometry:(nativeRows?g_rbgLineRowGeometry:(g_rbgRatioCompositeFrame?g_rbgRatioGeometry:g_spriteGeometry)))),0,4,geometry);
    sceGxmSetUniformDataF(f,diagnostic?g_diagBack:(simpleAdd?g_rbgSimpleAddBack:(nativeMap?g_rbgLineMapBack:(nativeRows?g_rbgLineRowBack:(g_rbgRatioCompositeFrame?g_rbgRatioBack:g_spriteBackColor)))),0,4,
        g_rbgRatioCompositeFrame?back:black);
    if(g_rbgRatioCompositeFrame && !simpleAdd) {
        const bool lineRows=lineMode==2;
        const float state[4]={float((g_spriteColor.bgon&1)?g_spriteColor.prina&7:0),
            float(lagi::rbgColorRatio(g_spriteColor)),(g_spriteColor.ccctl&0x100)?1.f:0.f,float(lineMode)};
        if(!diagnostic&&!nativeMap&&!nativeRows) {
            sceGxmSetUniformDataF(f,g_rbgLineAddress,0,4,line.address);
            sceGxmSetUniformDataF(f,g_rbgLineRotation,0,4,line.rotation);
        }
        static int previousLine=-1;
        if(previousLine!=lineMode) {
            previousLine=lineMode;
            logging::writef("[RBG0LineColor] active=%u LNCLEN=%04X KTCTL=%04X RPMD=%u rowDecode=%u lineRows=%u lineLookup=%u lineMap=%u\n",
                unsigned(lineActive),unsigned(g_spriteColor.lineColor.lnclen),
                unsigned(g_sceneRbg0.ctrl[1]),unsigned(g_sceneRbg0.ctrl[0]),unsigned(g_rbgCoefficientRowsReady),unsigned(lineRows),unsigned(lineMode==3),unsigned(lineMode==4));
        }
        sceGxmSetUniformDataF(f,diagnostic?g_diagState:(nativeMap?g_rbgLineMapState:(nativeRows?g_rbgLineRowState:g_rbgRatioState)),0,4,state);
        if(diagnostic) {
            const float info[4]={g_viewMode==17?4.f:(g_viewMode==16?3.f:(g_viewMode==15?2.f:(g_viewMode==14?1.f:0.f))),0.f,0.f,0.f};
            sceGxmSetUniformDataF(f,g_diagInfo,0,4,info);
        }
        sceGxmSetFragmentTexture(g_probeContext,3,lineMode==4?&g_rbgLineColorMapTexture:lineMode==3?&g_rbgLineColorLookupTexture:lineRows?&g_rbgLineColorRowsTexture:
            lineActive?&g_sceneVdp2Texture:(g_spriteColor.bgon&1)?&g_sceneNbg0Texture:&g_spriteLayerBank->texture);
    }
    sceGxmSetFragmentTexture(g_probeContext,0,&g_spriteLayerBank->texture);
    sceGxmSetFragmentTexture(g_probeContext,1,g_sceneRbg0Enabled?&g_sceneRbg0ResolvedTexture:&g_spriteLayerBank->texture);
    sceGxmSetFragmentTexture(g_probeContext,2,&g_spriteLookupTexture);
    sceGxmSetVertexStream(g_probeContext,0,g_sceneVdp2Vertices);
    if(sceGxmDraw(g_probeContext,SCE_GXM_PRIMITIVE_TRIANGLES,SCE_GXM_INDEX_FORMAT_U16,g_sceneVdp2Indices,6)<0)
        return abortFinalScene();
    return true; // caller owns the open final scene
}
