// A retained VDP1 image contains RGB and priority/coverage in its alpha byte.
// Replay must be a point-sampled overwrite, not alpha-over or a depth load.
// The source must be a retired bank distinct from the open draw destination.
// Preparation happens before BeginScene; release after all queued GPU use.
static SceGxmFragmentProgram* g_vdp1ReplayProgram=nullptr;
static SceUID g_vdp1ReplayVertexUid=-1,g_vdp1ReplayIndexUid=-1;
static void* g_vdp1ReplayVertices=nullptr;
static void* g_vdp1ReplayIndices=nullptr;

static void releaseVdp1Replay() {
    freeMovieMappedBlock(g_vdp1ReplayVertexUid,g_vdp1ReplayVertices);
    freeMovieMappedBlock(g_vdp1ReplayIndexUid,g_vdp1ReplayIndices);
    if(g_probeShaderPatcher && g_vdp1ReplayProgram)
        sceGxmShaderPatcherReleaseFragmentProgram(g_probeShaderPatcher,g_vdp1ReplayProgram);
    g_vdp1ReplayProgram=nullptr;
}
[[maybe_unused]] static bool prepareVdp1Replay() {
    if(!g_probeShaderPatcher || !g_rgbaPresentRegistered || !g_rgbaPresentInfo ||
        !g_textureVertexProgram || !g_textureWvpParam)return false;
    if(!g_vdp1ReplayProgram) {
        const auto* vp=reinterpret_cast<const SceGxmProgram*>(_binary_lagi_texture_v_gxp_start);
        // The registered RGBA shader returns tex2D * presentInfo.x. Use an
        // independent unblended variant, not the NBG0 alpha-over program.
        if(sceGxmShaderPatcherCreateFragmentProgram(g_probeShaderPatcher,g_rgbaPresentId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,SCE_GXM_MULTISAMPLE_NONE,nullptr,vp,
            &g_vdp1ReplayProgram)<0 || !g_vdp1ReplayProgram) {
            releaseVdp1Replay();return false;
        }
    }
    if(!g_vdp1ReplayVertices || !g_vdp1ReplayIndices) {
        constexpr float u=float(kWidth)/float(kGxmPitch);
        const azel::DebugTextureVertex vertices[4]={
            {-1,1,0.5f,0,0},{1,1,0.5f,u,0},
            {-1,-1,0.5f,0,1},{1,-1,0.5f,u,1}};
        const std::uint16_t indices[6]={0,1,2,2,1,3};
        g_vdp1ReplayVertices=probeGpuAlloc(sizeof(vertices),SCE_GXM_MEMORY_ATTRIB_READ,&g_vdp1ReplayVertexUid);
        g_vdp1ReplayIndices=probeGpuAlloc(sizeof(indices),SCE_GXM_MEMORY_ATTRIB_READ,&g_vdp1ReplayIndexUid);
        if(!g_vdp1ReplayVertices || !g_vdp1ReplayIndices) {
            releaseVdp1Replay();return false;
        }
        std::memcpy(g_vdp1ReplayVertices,vertices,sizeof(vertices));
        std::memcpy(g_vdp1ReplayIndices,indices,sizeof(indices));
    }
    return true;
}
[[maybe_unused]] static bool drawVdp1Replay(const NeptuneVdp1ColorBank& source,const NeptuneVdp1ColorBank& destination) {
    if(!source.pixels || !destination.pixels || source.pixels==destination.pixels ||
       !g_vdp1ReplayProgram || !g_vdp1ReplayVertices || !g_vdp1ReplayIndices || !g_probeContext)return false;
    sceGxmSetVertexProgram(g_probeContext,g_textureVertexProgram);
    sceGxmSetFragmentProgram(g_probeContext,g_vdp1ReplayProgram);
    sceGxmSetCullMode(g_probeContext,SCE_GXM_CULL_NONE);
    sceGxmSetFrontPolygonMode(g_probeContext,SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
    sceGxmSetBackPolygonMode(g_probeContext,SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
    sceGxmSetFrontDepthFunc(g_probeContext,SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetBackDepthFunc(g_probeContext,SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetFrontDepthWriteEnable(g_probeContext,SCE_GXM_DEPTH_WRITE_DISABLED);
    sceGxmSetBackDepthWriteEnable(g_probeContext,SCE_GXM_DEPTH_WRITE_DISABLED);
    sceGxmSetDefaultRegionClipAndViewport(g_probeContext,kWidth-1,kHeight-1);
    void *v=nullptr,*f=nullptr;
    if(sceGxmReserveVertexDefaultUniformBuffer(g_probeContext,&v)<0 || !v ||
       sceGxmReserveFragmentDefaultUniformBuffer(g_probeContext,&f)<0 || !f)return false;
    const auto identity=viewerIdentity();
    const float info[4]={1.f,0.f,0.f,0.f};
    if(sceGxmSetUniformDataF(v,g_textureWvpParam,0,16,identity.m)<0 ||
       sceGxmSetUniformDataF(f,g_rgbaPresentInfo,0,4,info)<0 ||
       sceGxmSetFragmentTexture(g_probeContext,0,&source.texture)<0)return false;
    if(sceGxmSetVertexStream(g_probeContext,0,g_vdp1ReplayVertices)<0)return false;
    return sceGxmDraw(g_probeContext,SCE_GXM_PRIMITIVE_TRIANGLES,SCE_GXM_INDEX_FORMAT_U16,
        g_vdp1ReplayIndices,6)>=0;
}
