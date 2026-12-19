// After live rendering. All passes use the same publication and visibility.
static void measureIndexedLighting()
{
    const auto begin=sceKernelGetProcessTimeWide();
    const auto publication=static_cast<unsigned long long>(azel_bridge::published_frame_number());
    const auto n=g_sceneCpuMesh.polygonRecords.size();
    if(!n || !g_sceneSubmissionPolygonPrefix || *g_sceneSubmissionPolygonPrefix>n ||
        g_sceneCpuMesh.vertices.size()!=6*n || g_sceneCpuMesh.gouraud555.size()!=n ||
        !g_liveTownGouraudPrepValid || g_liveTownGouraudPrepPolygonCount!=n ||
        g_liveTownGouraudPrepVertices!=g_sceneCpuMesh.vertices.data() ||
        g_liveTownGouraudPrep.size()!=n || g_liveTownPolygonLightIndices.size()!=n) {
        logging::writef("[NativeIndexedSkip] publication=%llu reason=layout\n",publication);
        return;
    }
    unsigned visible=0;
    for(std::size_t p=0;p<n;++p)if(g_liveTownGouraudPrep[p].visible) {
        if(g_liveTownPolygonLightIndices[p]>=g_liveTownLightStates.size()) {
            logging::writef("[NativeIndexedSkip] publication=%llu reason=slot\n",publication);
            return;
        }
        ++visible;
    }
    using Replay=IndexedLightingReplay;
    using Color=azel::SaturnGouraud555Quad;
    static std::vector<Color> colors;
    static std::vector<std::uint8_t> omitted;
    colors.resize(n);
    omitted.assign(n,0);
    auto& a=g_indexedLighting;
    unsigned pointErrors=0,colorErrors=0,invalid=0,indexed=0,unique=0,groups=0;
    const auto run=[&](Replay::Mode mode,bool check) {
        for(auto& color:colors)std::memset(color.corner,0xa5,sizeof(color.corner));
        TownLightingMetrics metrics;
        const auto start=sceKernelGetProcessTimeWide();
        a.start(mode,check,n);
        traverseTownLighting<true>(colors.data(),omitted.data(),metrics);
        a.finish();
        const auto us=unsigned(sceKernelGetProcessTimeWide()-start);
        pointErrors+=a.errors;
        invalid+=a.invalid+unsigned(metrics.tests!=g_profilePrimaryCornerTests);
        if(mode==Replay::Reference)invalid+=unsigned(metrics.hits!=g_profilePrimaryCornerReuses);
        else if(check && mode==Replay::Direct) {
            indexed=a.indexed;unique=a.unique;groups=a.groups;
        } else invalid+=unsigned(indexed!=a.indexed || unique!=a.unique || groups!=a.groups);
        for(std::size_t p=0;p<n;++p)if(g_liveTownGouraudPrep[p].visible)
            colorErrors+=unsigned(std::memcmp(colors[p].corner,g_sceneCpuMesh.gouraud555[p].corner,
                sizeof(colors[p].corner))!=0);
        return us;
    };

    // Capture each point once. Verify both candidates before measuring.
    run(Replay::Reference,true);
    run(Replay::Direct,true);
    run(Replay::Batch,true);
    static unsigned sequence=0;
    const unsigned sample=sequence++,rotation=sample%3;
    const bool control=sample%5==4;
    unsigned pair[3][2]{};
    for(unsigned step=0;step<6;++step) {
        const unsigned slot=(rotation+(step<3?step:5-step))%3;
        pair[slot][step/3]=run(control?Replay::Reference:Replay::Mode(slot),false);
    }
    const auto mean=[&](unsigned i){return int((pair[i][0]+pair[i][1]+1)/2);};
    const unsigned tests=g_profilePrimaryCornerTests;
    invalid+=unsigned(unique>indexed || indexed>tests || publication!=azel_bridge::published_frame_number());
    const auto scratch=colors.capacity()*sizeof(Color)+omitted.capacity()+
        a.points.capacity()*sizeof(Replay::Point)+a.owner.capacity()*sizeof(SceneSubmissionRange*)+
        a.batch.capacityBytes();
    logging::writef("[NativeIndexedLighting] publication=%llu scene=%u valid=%u control=%u rotation=%u "
        "visible=%u tests=%u baseHits=%u indexed=%u unique=%u groups=%u fallback=%u "
        "pointErrors=%u colorErrors=%u invalid=%u refPair=%u,%u directPair=%u,%u batchPair=%u,%u "
        "refUs=%d directUs=%d batchUs=%d directNetUs=%d batchNetUs=%d scratchBytes=%u benchUs=%u applied=0\n",
        publication,unsigned(g_sceneGameMode),unsigned(!invalid && !pointErrors && !colorErrors),
        unsigned(control),rotation,visible,tests,g_profilePrimaryCornerReuses,indexed,unique,groups,
        tests>=indexed?tests-indexed:0,pointErrors,colorErrors,invalid,
        pair[0][0],pair[0][1],pair[1][0],pair[1][1],pair[2][0],pair[2][1],
        mean(0),mean(1),mean(2),mean(0)-mean(1),mean(0)-mean(2),unsigned(scratch),
        unsigned(sceKernelGetProcessTimeWide()-begin));
}
