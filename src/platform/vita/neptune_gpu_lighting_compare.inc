// Sample before the first scene of the publication. A failed gate leaves
// all original CPU data and draw commands authoritative.
static void prepareGpuCorners() {
    auto& a=g_gpuCorners;
    const auto publication=static_cast<unsigned long long>(azel_bridge::published_frame_number());
    const auto n=g_sceneCpuMesh.polygonRecords.size();
    if(!n || g_sceneCpuMesh.vertices.size()!=6*n || g_sceneCpuMesh.gouraud555.size()!=n ||
        g_liveTownPolygonLightIndices.size()!=n || !g_liveTownGouraudPrepValid ||
        g_liveTownGouraudPrepVertices!=g_sceneCpuMesh.vertices.data() ||
        g_liveTownGouraudPrepPolygonCount!=n || g_liveTownGouraudPrep.size()!=n){
        logging::writef("[GpuLightSkip] publication=%llu reason=layout\n",publication);
        return;
    }
    if(!a.attempted) {
        a.ready=a.init();
        logging::writef("[GpuLightProbe] result=%s stage=%s rc=%08x triangle=%u pointSize=%u controls=%u stride=%u capacity=%u\n",
            a.ready?"PASS":"FAIL",a.stage,unsigned(a.rc),unsigned(a.triangle),a.pointSize,glight::controls,
            unsigned(sizeof(glight::Corner)),glight::capacity);
        if(!a.ready)a.release();
        a.attempted=true;
    }
    if(!a.ready)return;
    const auto t=sceKernelGetProcessTimeWide();
    a.reset();
    a.changed.assign(n,0);
    a.publication=publication;
    TownLightingMetrics metrics;
    traverseTownLighting<true,true>(nullptr,nullptr,metrics);
#if LAGI_NATIVE_GPU_LIGHTING_AB
    const auto gathered=sceKernelGetProcessTimeWide();
    a.gatherUs=unsigned(gathered-t);
    for(const auto& req:a.requests)a.emit(req);
    a.emitUs=unsigned(sceKernelGetProcessTimeWide()-gathered);
#endif
    a.packUs=unsigned(sceKernelGetProcessTimeWide()-t);
    if(a.polygons.empty()){
        logging::writef("[GpuLightIdle] publication=%llu eligible=%u unsupported=%u overflow=%u\n",
            publication,a.eligible,a.unsupported,a.overflow);
        return;
    }
#if LAGI_NATIVE_GPU_LIGHTING_AB
    if(!a.draw(true)) {
#else
    if(!a.draw()) {
#endif
        logging::writef("[GpuLightSkip] publication=%llu reason=%s rc=%08x\n",publication,a.stage,unsigned(a.rc));
        a.ready=false;
        return;
    }
    a.pending=true;
}

static void compareGpuCorners() {
    auto& a=g_gpuCorners;
    if(!a.pending)return;
    a.pending=false;
    if(a.publication!=azel_bridge::published_frame_number()){
        logging::writef("[GpuLightSkip] publication=%llu reason=publication\n",a.publication);
        return;
    }
    const auto t=sceKernelGetProcessTimeWide();
    const auto* data=static_cast<const volatile std::uint32_t*>(a.color);
    unsigned applied=0,missing=0,corners=0,channels=0,peak=0,first=0;
    unsigned index=glight::controls,lit=0,litApplied=0;
    for(const auto p:a.polygons) {
        auto& live=g_sceneCpuMesh.gouraud555[p];
        azel::SaturnGouraud555Quad output{};
        const auto result=glight::compareQuad(data,index,live,output);
        lit+=a.changed[p];
        if(result.exact()){
            litApplied+=a.changed[p];
            live=output;
            ++applied;
        } else {
            if(!corners && !missing)first=index;
            missing+=result.missing;
            corners+=result.corners;
            channels+=result.channels;
            peak=std::max(peak,result.peak);
        }
        index+=4;
    }
    const unsigned verifyUs=unsigned(sceKernelGetProcessTimeWide()-t);
    const unsigned tested=unsigned(a.polygons.size());
#if LAGI_NATIVE_GPU_LIGHTING_AB
    logging::writef("[GpuLightPack] publication=%llu gatherUs=%u emitUs=%u requests=%u hits=%u misses=%u merged=%u\n",
        a.publication,a.gatherUs,a.emitUs,unsigned(a.requests.size()),a.cache.hits,a.cache.misses,a.batch.merged);
#endif
    logging::writef("[GpuLight] publication=%llu scene=%u triangle=%u tests=%u eligible=%u tested=%u "
        "applied=%u fallback=%u unsupported=%u overflow=%u missing=%u corners=%u channels=%u peak=%u "
        "lit=%u litApplied=%u cpuUs=%u packUs=%u submitUs=%u waitUs=%u verifyUs=%u bytes=%u uploadUs=%u draws=%u uniformBytes=%u\n",
        a.publication,unsigned(g_sceneGameMode),unsigned(a.triangle),g_profilePrimaryCornerTests,
        a.eligible,tested,applied,tested-applied,a.unsupported,a.overflow,missing,corners,channels,peak,
        lit,litApplied,g_profileLightingUs,a.packUs,a.submitUs,a.waitUs,verifyUs,
        a.batch.bytes(),a.uploadUs,unsigned(a.batch.spans.size()),a.batch.uniformBytes());
    // A single failing input per sample is enough to reproduce the shader
    // arithmetic without the disc, including near/range and signed basis.
    if(first){
        const auto p=a.polygons[(first-glight::controls)/4];
        const auto& cpu=g_sceneCpuMesh.gouraud555[p];
        for(unsigned c=0;c<4;++c){
            const auto pixel=data[glight::offset(first+c)];
            auto* rgb=cpu.corner[c];
            if(glight::covered(pixel) && glight::code(rgb[0])==glight::unpack(pixel,0) &&
                glight::code(rgb[1])==glight::unpack(pixel,1) && glight::code(rgb[2])==glight::unpack(pixel,2))continue;
            const auto v=a.batch.inspect(first+c);
            logging::writef("[GpuLightDelta] publication=%llu polygon=%u c=%u cpu=%d,%d,%d pixel=%08x "
                "range=%d near=%d delta=%d,%d,%d normal=%d,%d,%d dir=%d,%d,%d rgb=%d,%d,%d "
                "base=%d,%d,%d point=%d,%d,%d basis=%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
                a.publication,unsigned(p),c,glight::code(rgb[0]),glight::code(rgb[1]),glight::code(rgb[2]),
                unsigned(pixel),int(v.target[2]),int(v.target[3]),int(v.delta[0]),int(v.delta[1]),int(v.delta[2]),
                int(v.normal[0]),int(v.normal[1]),int(v.normal[2]),int(v.direction[0]),int(v.direction[1]),
                int(v.direction[2]),int(v.delta[3]),int(v.normal[3]),int(v.direction[3]),
                int(v.base[0]),int(v.base[1]),int(v.base[2]),int(v.column[0][3]),int(v.column[1][3]),
                int(v.column[2][3]),int(v.column[0][0]),int(v.column[0][1]),int(v.column[0][2]),
                int(v.column[1][0]),int(v.column[1][1]),int(v.column[1][2]),
                int(v.column[2][0]),int(v.column[2][1]),int(v.column[2][2]));
            break;
        }
    }
}
