#include "neptune/raster_probe_cases.h"

// Reuse only the private, retired startup surfaces. No history/scanout
// ownership and no visibility decisions flow out of this diagnostic.
static void runNativeRasterProbe(SceGxmRenderTarget* rt,NeptuneVdp1ColorBank& bank,
    SceGxmDepthStencilSurface& depth) {
    namespace rp=raster_probe;
    static_assert(kWidth==rp::width && kHeight==rp::height);
    constexpr unsigned vertices=neptune::kSubdivisionVerticesPerQuad;
    constexpr unsigned indices=neptune::kSubdivisionIndicesPerQuad;
    static_assert(vertices==9 && indices==24);
    SceUID vu=-1,iu=-1;
    void* vertexMemory=probeGpuAlloc(
        rp::drawCount*vertices*sizeof(azel::DebugColorVertex),SCE_GXM_MEMORY_ATTRIB_READ,&vu);
    void* indexMemory=probeGpuAlloc(
        indices*sizeof(std::uint16_t),SCE_GXM_MEMORY_ATTRIB_READ,&iu);
    auto* v=static_cast<azel::DebugColorVertex*>(vertexMemory);
    auto* ix=static_cast<std::uint16_t*>(indexMemory);
    auto* ctx=g_probeContext;
    const char* stage="allocation";
    int rc=0;
    rp::Result result{};
    do {
        if(!v || !ix || !neptune::writeSubdivisionTopology(ix,indices,1))break;
        for(unsigned n=0;n<rp::drawCount;++n) {
            const auto& d=rp::draws[n];
            const auto c=d.color;
            for(unsigned i=0;i<vertices;++i)
                v[n*vertices+i]={2.f*rp::x(d,i)/kWidth-1.f,1.f-2.f*rp::y(d,i)/kHeight,d.z,
                    std::uint8_t(c),std::uint8_t(c>>8),std::uint8_t(c>>16),std::uint8_t(c>>24)};
        }
        sceGxmDepthStencilSurfaceSetForceLoadMode(&depth,SCE_GXM_DEPTH_STENCIL_FORCE_LOAD_DISABLED);
        sceGxmDepthStencilSurfaceSetForceStoreMode(&depth,SCE_GXM_DEPTH_STENCIL_FORCE_STORE_DISABLED);
        sceGxmDepthStencilSurfaceSetBackgroundDepth(&depth,1.f);
        stage="begin";
        rc=sceGxmBeginScene(ctx,0,rt,nullptr,nullptr,nullptr,&bank.surface,&depth);
        if(rc<0)break;
        sceGxmSetDefaultRegionClipAndViewport(ctx,kWidth-1,kHeight-1);
        sceGxmSetFrontPolygonMode(ctx,SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
        sceGxmSetBackPolygonMode(ctx,SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
        sceGxmSetVertexProgram(ctx,g_probeVertexProgram);
        sceGxmSetFragmentProgram(ctx,g_probeFragmentProgram);
        void* u=nullptr;
        const auto identity=viewerIdentity();
        stage="uniform";
        rc=sceGxmReserveVertexDefaultUniformBuffer(ctx,&u);
        if(rc>=0 && u)rc=sceGxmSetUniformDataF(u,g_probeWvpParam,0,16,identity.m);
        for(unsigned n=0;u && rc>=0 && n<rp::drawCount;++n) {
            const auto& d=rp::draws[n];
            sceGxmSetCullMode(ctx,d.cull==rp::Cull::None?SCE_GXM_CULL_NONE:
                d.cull==rp::Cull::CW?SCE_GXM_CULL_CW:SCE_GXM_CULL_CCW);
            const auto func=d.test==rp::Test::LT?SCE_GXM_DEPTH_FUNC_LESS:SCE_GXM_DEPTH_FUNC_LESS_EQUAL;
            const auto write=d.write?SCE_GXM_DEPTH_WRITE_ENABLED:SCE_GXM_DEPTH_WRITE_DISABLED;
            sceGxmSetFrontDepthFunc(ctx,func);
            sceGxmSetBackDepthFunc(ctx,func);
            sceGxmSetFrontDepthWriteEnable(ctx,write);
            sceGxmSetBackDepthWriteEnable(ctx,write);
            stage="stream";
            rc=sceGxmSetVertexStream(ctx,0,v+n*vertices);
            if(rc<0)break;
            stage="draw";
            rc=sceGxmDraw(ctx,SCE_GXM_PRIMITIVE_TRIANGLES,SCE_GXM_INDEX_FORMAT_U16,ix,indices);
        }
        const int end=sceGxmEndScene(ctx,nullptr,nullptr);
        sceGxmFinish(ctx);
        if(!u || rc<0)break;
        if(end<0){stage="end";rc=end;break;}
        stage="readback";
        const auto* pixels=static_cast<const volatile std::uint32_t*>(bank.pixels);
        result=rp::inspect([&](int x,int y){return pixels[y*kGxmPitch+x];});
    }while(false);
    sceGxmSetCullMode(ctx,SCE_GXM_CULL_NONE);
    sceGxmSetFrontDepthWriteEnable(ctx,SCE_GXM_DEPTH_WRITE_ENABLED);
    sceGxmSetBackDepthWriteEnable(ctx,SCE_GXM_DEPTH_WRITE_ENABLED);
    sceGxmSetFrontDepthFunc(ctx,SCE_GXM_DEPTH_FUNC_LESS_EQUAL);
    sceGxmSetBackDepthFunc(ctx,SCE_GXM_DEPTH_FUNC_LESS_EQUAL);
    freeMovieMappedBlock(iu,indexMemory);
    freeMovieMappedBlock(vu,vertexMemory);
#if LAGI_NATIVE_COARSE_AUDIT
    g_coarsePositiveProbe=result.ok() && result.survivor(4)==1 && unsigned(kMultisampleMode)==0;
#endif
    const auto* p=result.plus;
    logging::writef("[NativeRasterProbe] result=%s stage=%s rc=%08x none=%u,%u cw=%u,%u ccw=%u,%u cwSign=%d ccwSign=%d depthErrors=%u edgeErrors=%u guardErrors=%u badColor=%u msaa=%u certified=0 applied=0\n",
        result.ok()?"PASS":"FAIL",stage,unsigned(rc),p[0],p[1],p[2],p[3],p[4],p[5],
        result.ok()?result.survivor(2):0,result.ok()?result.survivor(4):0,
        result.depthErrors,result.edgeErrors,result.guardErrors,result.badColor,unsigned(kMultisampleMode));
}
