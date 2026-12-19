// Sampled before Gouraud visibility. All indices are physical quad slots.
// Final opaque coverage is a diagnostic upper bound, never a draw predicate.
struct CoarseSample {
    struct Command {unsigned p,texture,flags;};
    std::vector<Command> commands;
    std::vector<std::uint8_t> writes;
    bool capture=false,pending=false;
    unsigned expectedRuns=0,removed=0;
    bool ready=false,hit=false,sourceHit=false;
    std::uint64_t publication=0;
    std::vector<std::uint8_t> mask;
    unsigned localHits=0,localBuilds=0,fallback=0,boundsErrors=0,verifyUs=0;
    unsigned sources=0,selected=0,written=0,cells=0,models=0,mixed=0,
        clipped=0,queries=0,hidden=0,buildUs=0,queryUs=0;
};
static CoarseSample g_coarse;
static bool g_coarsePositiveProbe=false;

static void sampleCoarseModels(const ViewerMat4& wvp) {
    using namespace neptune::coarse;
    const auto start=sceKernelGetProcessTimeWide();
    auto& a=g_coarse;
    a.ready=a.capture=a.pending=false;
    const auto count=g_sceneCpuMesh.polygonRecords.size();
    if(!g_coarsePositiveProbe || viewerRenderWidth()!=960 || viewerRenderHeight()!=544 ||
       !g_sceneSubmissionPolygonPrefix || *g_sceneSubmissionPolygonPrefix>count ||
       !count || count>neptune::kSubdivisionMaxQuads ||
       g_sceneCpuMesh.vertices.size()!=6*count ||
       g_sceneCpuMesh.polygonTextureIndices.size()!=count ||
       g_residentVdp1Model!=ResidentVdp1Model::LiveTown || !g_vdp1TexturedReady ||
       !lagi::native_scene_depth_mode(g_sceneGameMode))return;
    a.publication=azel_bridge::published_frame_number();
    a.mask.assign(count,0);
    a.models=a.mixed=a.clipped=a.queries=a.hidden=a.sources=0;
    const auto& subs=azel_bridge::published_submissions();
    static std::vector<std::uint8_t> blocked;
    blocked.assign(count,0);
    for(const auto& r:g_liveTownMeshRanges) {
        if(r.first>count || r.count>count-r.first)return;
        std::fill_n(blocked.begin()+r.first,r.count,1);
    }
    const auto opaque=[](std::size_t p) {
        if(blocked[p])return false;
#if LAGI_GROUND_EFFECT_DEPTH_BIAS
        if(p<g_groundEffectBiasPolygons.size() && g_groundEffectBiasPolygons[p])return false;
#endif
        const auto pm=g_sceneCpuMesh.polygonRecords[p].cmdPmod;
        const auto ti=g_sceneCpuMesh.polygonTextureIndices[p];
        if((pm&0x100u)||lagi::vdp1_half_transparent(pm)||((pm&7u)!=0 && (pm&7u)!=4)||
            ti>=g_vdp1GpuTextures.size())return false;
        const auto& t=g_vdp1GpuTextures[ti];
        return t.opaque && !t.mesh && t.data && t.width && t.height && t.cmdPmod==pm;
    };
    static std::vector<std::size_t> dynamicRanges,statics;
    // The static prefix is retained by buildNativeSceneFrame. A rebuild
    // changes its epoch even if a later sample sees the same camera again.
    // Revalidate the exact membership mask because binding and opacity may
    // change independently of the positions. Never cache producer indices.
    static std::vector<std::uint8_t> members,previous;
    static std::uint64_t epoch=0;
    static unsigned scene=0;
    static std::array<float,16> camera{};
    if(g_liveTownStaticPolygonCount>*g_sceneSubmissionPolygonPrefix)return;
    members.assign(g_liveTownStaticPolygonCount,0);
    dynamicRanges.clear();
    const auto prefix=*g_sceneSubmissionPolygonPrefix;
    for(std::size_t i=0;i<g_sceneSubmissionRanges.size();++i) {
        const auto& r=g_sceneSubmissionRanges[i];
        if(r.azelOrder>=subs.size() || r.first>prefix || !r.count || r.count>prefix-r.first)return;
        const auto& sub=subs[r.azelOrder];
        const auto& state=sub.state;
        if(!state.hasModelMatrix || state.billboard || sub.nativeTownShadow ||
           state.localCoordinatesX!=176 || state.localCoordinatesY!=112 || state.animatedColorCount)continue;
        if(state.dynamic && r.first>=g_liveTownStaticPolygonCount) {
            ++a.models;
            bool complete=true;
            for(auto p=r.first;p<r.first+r.count;++p)if(!opaque(p)){complete=false;break;}
            if(complete)dynamicRanges.push_back(i);
            else ++a.mixed;
        } else if(!state.dynamic && r.first+r.count<=g_liveTownStaticPolygonCount) {
            for(auto p=r.first;p<r.first+r.count;++p)members[p]=opaque(p);
        }
    }
    static Grid grid;
    static bool valid=false;
    a.sourceHit=valid && epoch==g_coarseStaticEpoch && scene==unsigned(g_sceneGameMode) &&
        members==previous;
    if(!a.sourceHit) {
        statics.clear();
        for(std::size_t p=0;p<members.size();++p)if(members[p])statics.push_back(p);
    }
    a.sources=unsigned(statics.size());
    a.hit=a.sourceHit && std::memcmp(camera.data(),wvp.m,16*sizeof(float))==0;
    if(a.hit)grid.restartQueries();
    else {
        valid=false;
        grid.clear();
        Selection best;
        // Rank by projected area capped by the clipped bounding rectangle.
        // Only the shortlist pays for the exact nine-point raster test.
        for(auto p:statics) {
            const auto* v=g_sceneCpuMesh.vertices.data()+6*p;
            double x[4],y[4],lx=Grid::width,ly=Grid::height,hx=0,hy=0;
            bool ok=true;
            for(int j=0;j<4;++j) {
                const auto& b=v[j==3?5:j];
                const auto dot=[&](int k){return b.x*wvp.m[k]+b.y*wvp.m[k+4]+b.z*wvp.m[k+8]+wvp.m[k+12];};
                const float w=dot(3),z=dot(2);
                if(!(w>1.e-5f && z>=0 && z<=w)){ok=false;break;}
                x[j]=(.5+.5*dot(0)/w)*Grid::width;
                y[j]=(.5-.5*dot(1)/w)*Grid::height;
                lx=std::min(lx,x[j]);hx=std::max(hx,x[j]);
                ly=std::min(ly,y[j]);hy=std::max(hy,y[j]);
            }
            if(!ok)continue;
            const double dx=std::min(hx,double(Grid::width))-std::max(lx,0.);
            const double dy=std::min(hy,double(Grid::height))-std::max(ly,0.);
            if(dx<=1 || dy<=1)continue;
            const double area=.5*((x[2]-x[0])*(y[3]-y[1])-(y[2]-y[0])*(x[3]-x[1]));
            best.offer(std::min(area,dx*dy),p);
        }
        a.selected=best.size;a.written=0;
        for(unsigned j=0;j<best.size;++j) {
            neptune::OcclusionQuad q{};
            if(projectNativeAuditQuad(wvp,best.items[j].polygon,q) &&
                Grid::winding(q)==1 && grid.rasterize(q,1,true))++a.written;
        }
        if(grid.exhausted())return;
        grid.buildHierarchy();
        a.cells=grid.coveredCells();
        if(!a.sourceHit)previous=members;
        epoch=g_coarseStaticEpoch;scene=unsigned(g_sceneGameMode);
        std::memcpy(camera.data(),wvp.m,16*sizeof(float));
        valid=true;
    }
    const auto built=sceKernelGetProcessTimeWide();
    // Generations identify immutable adapted snapshots, never actor IDs.
    // Direct mapping bounds memory. A collision only rebuilds a local box.
    struct Entry {std::uint64_t generation=0;Box local;};
    static std::array<Entry,512> cache;
    static std::vector<std::pair<std::size_t,Box>> checks;
    checks.clear();
    a.localHits=a.localBuilds=a.fallback=a.boundsErrors=0;
    for(auto i:dynamicRanges) {
        const auto& r=g_sceneSubmissionRanges[i];
        Box box;
        const auto& sub=subs[r.azelOrder];
        const auto generation=sub.modelGeneration;
        const auto resource=azel_bridge::published_geometry_resource(
            std::uint32_t(sub.adaptedModelIndex),generation);
        const auto* model=resource.model;
        // Six-quad ground patches can receive a separate height correction.
        // Keep them on the actual assembled vertices, as with unversioned data.
        if(generation && model && r.count!=6 && model->vertices.size()==6*r.count) {
            auto& e=cache[generation%cache.size()];
            if(e.generation!=generation) {
                e={};e.generation=generation;
                for(const auto& v:model->vertices)e.local.add(v.x,v.y,v.z);
                ++a.localBuilds;
            } else ++a.localHits;
            box=e.local.world(sub.state.modelMatrix);
            checks.emplace_back(i,box);
        } else {
            ++a.fallback;
            for(auto p=r.first;p<r.first+r.count;++p) {
                const auto* v=g_sceneCpuMesh.vertices.data()+6*p;
                for(unsigned k:{0u,1u,2u,5u})box.add(v[k].x,v[k].y,v[k].z);
            }
        }
        neptune::OcclusionQuad bounds{};
        if(!box.project(wvp.m,bounds)){++a.clipped;continue;}
        ++a.queries;
        if(!grid.hidden(bounds))continue;
        ++a.hidden;
        std::fill_n(a.mask.begin()+r.first,r.count,1);
    }
    a.buildUs=unsigned(built-start);
    a.queryUs=unsigned(sceKernelGetProcessTimeWide()-built);
    // Diagnostic cross-check only. Exclude this second walk from queryUs.
    const auto verify=sceKernelGetProcessTimeWide();
    for(const auto& check:checks) {
        const auto& range=g_sceneSubmissionRanges[check.first];
        for(auto j=6*range.first;j<6*(range.first+range.count);++j) {
            const auto& v=g_sceneCpuMesh.vertices[j];
            if(!check.second.contains(v.x,v.y,v.z)){++a.boundsErrors;break;}
        }
    }
    a.verifyUs=unsigned(sceKernelGetProcessTimeWide()-verify);
    a.ready=!grid.exhausted();
    // Alternate the two warmed benchmarks to limit sample hitches.
    static unsigned samples=0;
    a.capture=a.ready && !a.boundsErrors && (samples++&1u);
    if(a.capture) {
        a.writes.assign(count,0);
        a.commands.clear();a.commands.reserve(count);
    }
    if(a.boundsErrors)std::fill(a.mask.begin(),a.mask.end(),0);
}
// First and last measured passes are the same variant. Both variants
// occupy the same mean slot. Each gets a warm-up outside the timed pairs.
template<class Replay,class Consume>
static void coarseBalanced(bool reducedFirst,Replay replay,Consume consume) {
    const auto warmA=replay(reducedFirst);
    const auto warmB=replay(!reducedFirst);
    const auto a=replay(reducedFirst);
    const auto b=replay(!reducedFirst);
    const auto c=replay(!reducedFirst);
    const auto d=replay(reducedFirst);
    if(reducedFirst)consume(b,c,a,d,warmB,warmA);
    else consume(a,d,b,c,warmA,warmB);
}

// Isolate the actual primary-corner evaluator, including collisions in its
// frame-local cache. Do not call the stateful lighting traversal twice.
static void measureCoarsePrimary(const CoarseSample& a,unsigned removed) {
    struct Result { unsigned us=0,tests=0,hits=0,checksum=0; };
    struct Request { std::size_t p; unsigned light,corner; };
    static std::vector<Request> trace;
    static lagi::NativeFrameCornerCache scratch;
    trace.clear();
    unsigned hits=0;
    for(std::size_t p=0;p<a.mask.size();++p) {
        const auto& slot=g_nativeModelWorkSlots[p];
        if(!slot.requests)continue;
        const auto begin=trace.size();
        const auto li=g_liveTownPolygonLightIndices[p];
        if(li>=g_liveTownLightStates.size())return;
        const auto& record=g_sceneCpuMesh.polygonRecords[p];
        const unsigned mode=(record.lightingControl>>8)&3u;
        for(unsigned j=0;j<4;++j)if((mode==1?0u:j)<record.lightingCount)
            trace.push_back({p,li,j==3?5u:j});
        if(trace.size()-begin!=slot.requests)return;
        hits+=slot.hits;
    }
    static std::vector<std::uint8_t> zero;
    zero.assign(a.mask.size(),0);
    const auto replay=[&](bool reduced) {
        Result r;
        const auto& omit=reduced?a.mask:zero;
        const auto start=sceKernelGetProcessTimeWide();
        scratch.beginFrame(g_liveTownLightStates.size());
        for(const auto& req:trace) {
            if(omit[req.p])continue;
            const auto& v=g_sceneCpuMesh.vertices[6*req.p+req.corner];
            const float world[]={v.x,v.y,v.z};
            const auto& l=g_liveTownLightStates[req.light];
            lagi::AdditionalModelLight result{};
            if(scratch.evaluate(req.light,world,l.additionalPointParams,l.additionalPointView,
                        l.modelBasis,l.additionalLight.color,result))
                r.checksum+=1u+unsigned(result.vector[0])+unsigned(result.vector[1])+unsigned(result.vector[2]);
        }
        r.us=unsigned(sceKernelGetProcessTimeWide()-start);
        r.hits=scratch.hits;r.tests=r.hits+scratch.misses;
        return r;
    };
    static unsigned sequence=0;
    const bool reducedFirst=(sequence++&1u)!=0;
    const auto started=sceKernelGetProcessTimeWide();
    coarseBalanced(reducedFirst,replay,[&](Result full,Result full2,Result cut,Result cut2,
                                           Result warmFull,Result warmCut) {
        const auto same=[](Result l,Result r) {
            return l.tests==r.tests && l.hits==r.hits && l.checksum==r.checksum;
        };
        const bool valid=same(full,full2) && same(full,warmFull) && same(cut,cut2) &&
            same(cut,warmCut) && full.tests==trace.size() && full.hits==hits &&
            full.tests==g_profilePrimaryCornerTests && hits==g_profilePrimaryCornerReuses &&
            cut.tests+removed==full.tests && (removed || same(full,cut));
        const unsigned f=(full.us+full2.us+1)/2,c=(cut.us+cut2.us+1)/2;
        logging::writef("[NativeCoarsePrimary] publication=%llu valid=%u reducedFirst=%u fullTests=%u cutTests=%u fullHits=%u cutHits=%u fullUs=%u cutUs=%u primaryNetUs=%d fullPair=%u,%u cutPair=%u,%u control=%u benchUs=%u applied=0\n",
            static_cast<unsigned long long>(a.publication),unsigned(valid),unsigned(reducedFirst),
            full.tests,cut.tests,full.hits,cut.hits,f,c,int(f)-int(c)-int(a.buildUs)-int(a.queryUs),
            full.us,full2.us,cut.us,cut2.us,unsigned(!removed),unsigned(sceKernelGetProcessTimeWide()-started));
    });
}

static void reportCoarseModels(bool stateMatches,unsigned runs) {
    const auto& a=g_coarse;
    if(!stateMatches || !a.ready || a.publication!=g_nativeOcclusionPublication ||
       a.mask.size()!=g_nativeOcclusionMask.size()) {
        logging::writef("[NativeCoarseSkip] publication=%llu probe=%u state=%u applied=0\n",
            static_cast<unsigned long long>(g_nativeOcclusionPublication),
            unsigned(g_coarsePositiveProbe),unsigned(stateMatches));
        return;
    }
    unsigned quads=0,requests=0,misses=0,extra=0;
    for(std::size_t p=0;p<a.mask.size();++p)if(a.mask[p] && g_liveTownGouraudPrep[p].visible) {
        ++quads;
        extra+=unsigned(!(g_nativeOcclusionMask[p]&2u));
        const auto& s=g_nativeModelWorkSlots[p];
        requests+=s.requests;misses+=s.requests-s.hits;
    }
    logging::writef("[NativeCoarse] publication=%llu cacheHit=%u localHits=%u localBuilds=%u fallback=%u boundsErrors=%u verifyUs=%u sourceHit=%u sources=%u selected=%u written=%u cells=%u models=%u mixed=%u clipped=%u tests=%u hiddenModels=%u quads=%u requests=%u misses=%u fullRuns=%u coarseOnly=%u buildUs=%u queryUs=%u applied=0\n",
        static_cast<unsigned long long>(a.publication),unsigned(a.hit),a.localHits,a.localBuilds,a.fallback,a.boundsErrors,a.verifyUs,unsigned(a.sourceHit),a.sources,a.selected,a.written,
        a.cells,a.models,a.mixed,a.clipped,a.queries,a.hidden,quads,requests,misses,runs,extra,a.buildUs,a.queryUs);
    if(!extra && !a.boundsErrors) {
        g_coarse.removed=requests;
        g_coarse.pending=true;
    }
}
