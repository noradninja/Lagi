#if LAGI_NATIVE_OCCLUSION_FAST_AUDIT
#include "neptune_raster_probe.inc"
#endif

// One-shot startup experiment. No live VDP1 banks, texture feedback,
// scanout, history state, or gameplay. Same format/pitch as history banks.

static void runVdp1RetainedColorProbe(){
    using namespace lagi::retain_probe;
    static_assert(kWidth==960 && kHeight==544,"update probe rectangles for new native surface");
    constexpr unsigned attrs=SCE_GXM_MEMORY_ATTRIB_READ|SCE_GXM_MEMORY_ATTRIB_WRITE;
    constexpr unsigned aw=(kWidth+SCE_GXM_TILE_SIZEX-1)&~(SCE_GXM_TILE_SIZEX-1);
    constexpr unsigned ah=(kHeight+SCE_GXM_TILE_SIZEY-1)&~(SCE_GXM_TILE_SIZEY-1);
    NeptuneVdp1ColorBank bank{};
    SceGxmRenderTarget* rt=nullptr;
    SceGxmDepthStencilSurface depth{};
    SceUID duid=-1,suid=-1,vuid=-1,iuid=-1;
    void *d=nullptr,*s=nullptr,*v=nullptr,*idx=nullptr;
    bool passed=false;
    const char* failure="allocation";
    int result=0;
    logging::writef("[VDP1RetainProbe] begin width=%u height=%u pitch=%u msaa=%u\n",
        unsigned(kWidth),unsigned(kHeight),unsigned(kGxmPitch),unsigned(kMultisampleMode));
    do {
        if(!ensureVdp1ColorStorage(bank,3))break;
        d=probeGpuAlloc(4u*aw*ah,attrs,&duid);
        s=probeGpuAlloc(4u*aw*ah,attrs,&suid);
        // Each rect has its own stream; never overwrite submitted vertices.
        v=probeGpuAlloc(12u*4u*sizeof(azel::DebugColorVertex),SCE_GXM_MEMORY_ATTRIB_READ,&vuid);
        idx=probeGpuAlloc(6u*sizeof(std::uint16_t),SCE_GXM_MEMORY_ATTRIB_READ,&iuid);
        if(!d||!s||!v||!idx)break;
        const std::uint16_t indices[6]={0,1,2,0,2,3};
        std::memcpy(idx,indices,sizeof(indices));
        std::memset(bank.pixels,0x5a,kGxmPitch*kHeight*4u);
        std::memset(d,0,4u*aw*ah);std::memset(s,0,4u*aw*ah);
        SceGxmRenderTargetParams rp{};
        rp.width=kWidth;rp.height=kHeight;rp.scenesPerFrame=1;
        rp.multisampleMode=kMultisampleMode;rp.driverMemBlock=-1;
        failure="renderTarget";
        result=sceGxmCreateRenderTarget(&rp,&rt);if(result<0)break;
        failure="depthSurface";
        result=sceGxmDepthStencilSurfaceInit(&depth,SCE_GXM_DEPTH_STENCIL_FORMAT_S8D24,
            SCE_GXM_DEPTH_STENCIL_SURFACE_TILED,aw,d,s);if(result<0)break;
        sceGxmDepthStencilSurfaceSetBackgroundDepth(&depth,1.f);
        sceGxmDepthStencilSurfaceSetBackgroundStencil(&depth,0);
        auto* verts=static_cast<azel::DebugColorVertex*>(v);
        unsigned slot=0;
        auto rect=[&](const Rect& r,float z){
            auto* out=verts+4u*slot++;
            const float l=2.f*float(r.x0)/float(kWidth)-1.f;
            const float right=2.f*float(r.x1)/float(kWidth)-1.f;
            const float top=1.f-2.f*float(r.y0)/float(kHeight);
            const float bottom=1.f-2.f*float(r.y1)/float(kHeight);
            const auto red=std::uint8_t(r.rgba),green=std::uint8_t(r.rgba>>8),
                blue=std::uint8_t(r.rgba>>16),alpha=std::uint8_t(r.rgba>>24);
            out[0]={l,top,z,red,green,blue,alpha};
            out[1]={right,top,z,red,green,blue,alpha};
            out[2]={right,bottom,z,red,green,blue,alpha};
            out[3]={l,bottom,z,red,green,blue,alpha};
            if(sceGxmSetVertexStream(g_probeContext,0,out)<0)return false;
            return sceGxmDraw(g_probeContext,SCE_GXM_PRIMITIVE_TRIANGLES,
                SCE_GXM_INDEX_FORMAT_U16,idx,6)>=0;
        };
        bool all=true;
        for(unsigned phase=0;phase<4;++phase){
            // 0: seed near depth & store; 1: negative control reload old depth,
            // farther patch must be rejected; 2/3: fresh depth, no color clear.
            sceGxmDepthStencilSurfaceSetForceLoadMode(&depth,phase==1?
                SCE_GXM_DEPTH_STENCIL_FORCE_LOAD_ENABLED:SCE_GXM_DEPTH_STENCIL_FORCE_LOAD_DISABLED);
            sceGxmDepthStencilSurfaceSetForceStoreMode(&depth,phase==0?
                SCE_GXM_DEPTH_STENCIL_FORCE_STORE_ENABLED:SCE_GXM_DEPTH_STENCIL_FORCE_STORE_DISABLED);
            failure="begin";
            result=sceGxmBeginScene(g_probeContext,0,rt,nullptr,nullptr,nullptr,&bank.surface,&depth);
            if(result<0){all=false;break;}
            sceGxmSetVertexProgram(g_probeContext,g_probeVertexProgram);
            sceGxmSetFragmentProgram(g_probeContext,g_probeFragmentProgram);
            sceGxmSetCullMode(g_probeContext,SCE_GXM_CULL_NONE);
            sceGxmSetFrontPolygonMode(g_probeContext,SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
            sceGxmSetBackPolygonMode(g_probeContext,SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
            sceGxmSetDefaultRegionClipAndViewport(g_probeContext,kWidth-1,kHeight-1);
            sceGxmSetFrontDepthFunc(g_probeContext,SCE_GXM_DEPTH_FUNC_LESS);
            sceGxmSetBackDepthFunc(g_probeContext,SCE_GXM_DEPTH_FUNC_LESS);
            sceGxmSetFrontDepthWriteEnable(g_probeContext,SCE_GXM_DEPTH_WRITE_ENABLED);
            sceGxmSetBackDepthWriteEnable(g_probeContext,SCE_GXM_DEPTH_WRITE_ENABLED);
            void* uniform=nullptr;
            const auto identity=viewerIdentity();
            bool drawn=sceGxmReserveVertexDefaultUniformBuffer(g_probeContext,&uniform)>=0 &&
                uniform && sceGxmSetUniformDataF(uniform,g_probeWvpParam,0,16,identity.m)>=0;
            if(drawn && phase==0){
                for(unsigned y=0;y<2 && drawn;++y)for(unsigned x=0;x<2 && drawn;++x){
                    const unsigned x0=x*kWidth/2,y0=y*kHeight/2;
                    drawn=rect({x0,y0,(x+1)*kWidth/2,(y+1)*kHeight/2,
                        seedColor(x0,y0,kWidth,kHeight)},0.2f);
                }
            }else if(drawn && phase==3)drawn=rect(overlap,0.9f);
            else if(drawn)for(const auto& patch:patches){if(!rect(patch,0.7f)){drawn=false;break;}}
            result=sceGxmEndScene(g_probeContext,nullptr,nullptr);
            sceGxmFinish(g_probeContext);
            if(!drawn || result<0){failure="draw/end";all=false;break;}
            Result check{};
            const auto* pixels=static_cast<const volatile std::uint32_t*>(bank.pixels);
            for(unsigned y=0;y<kHeight;++y)for(unsigned x=0;x<kWidth;++x)
                check.observe(x,y,pixels[y*kGxmPitch+x],
                    expected(x,y,kWidth,kHeight,phase),drawnInPhase(x,y,phase));
            logging::writef("[VDP1RetainProbe] phase=%u pixels=%u mismatch=%u rgb=%u alpha=%u untouched=%u drawn=%u first=%u,%u actual=%08x expected=%08x forceLoad=%u\n",
                phase,unsigned(kWidth*kHeight),check.mismatch,check.rgb,check.alpha,check.untouched,check.drawn,
                check.firstX,check.firstY,unsigned(check.firstActual),unsigned(check.firstExpected),unsigned(phase==1));
            if(check.mismatch){all=false;failure="pixelMismatch";break;}
        }
        passed=all;
#if LAGI_NATIVE_OCCLUSION_FAST_AUDIT
        if(passed)runNativeRasterProbe(rt,bank,depth);
#endif
    }while(false);
#if LAGI_NATIVE_OCCLUSION_FAST_AUDIT
    if(!passed)logging::writef("[NativeRasterProbe] result=SKIP reason=retainProbe certified=0 applied=0\n");
#endif
    // Retire before releasing diagnostic allocations. Main context keeps its
    // original surfaces and ordinary renderer setup; no probe state persists.
    sceGxmFinish(g_probeContext);
    if(rt)sceGxmDestroyRenderTarget(rt);
    freeMovieMappedBlock(iuid,idx);freeMovieMappedBlock(vuid,v);
    freeMovieMappedBlock(suid,s);freeMovieMappedBlock(duid,d);
    releaseVdp1ColorBank(bank);
    sceGxmSetFrontDepthFunc(g_probeContext,SCE_GXM_DEPTH_FUNC_LESS_EQUAL);
    sceGxmSetBackDepthFunc(g_probeContext,SCE_GXM_DEPTH_FUNC_LESS_EQUAL);
    g_vdp1RetainColorProbePassed=passed;
    logging::writef("[VDP1RetainProbe] result=%s reason=%s code=0x%08x directEligible=%u\n",
        passed?"PASS":"FAIL",passed?"none":failure,unsigned(result),unsigned(passed && LAGI_VDP1_DIRECT_RETAIN_COLOR));
}
