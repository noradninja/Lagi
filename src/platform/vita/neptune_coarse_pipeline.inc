// O.6D.4. CPU-only replay. Never bind, submit, or write a mapped stream.
// Use the same captured inputs for each stage even when an earlier stage
// omits a range. Stage outputs go to scratch and are checked after timing.
static void measureCoarsePipeline(const CoarseSample& a) {
    using Color=azel::SaturnGouraud555Quad;
    struct Placement {
        const azel_bridge::LiveVdp1Model* model;
        const std::int32_t* matrix;
        std::size_t first,count;
    };
    struct Payload {float axis[6][9];};
    struct Run {unsigned first,count,texture,flags;};
    struct Result {
        unsigned transform=0,light=0,payload=0,plan=0,total=0;
        unsigned errors=0,tests=0,hits=0,runs=0,vertices=0,grids=0;
    };
    const auto count=a.mask.size();
    if(count!=g_sceneCpuMesh.polygonRecords.size() || a.writes.size()!=count ||
       g_sceneCpuMesh.gouraud555.size()!=count || g_liveTownGouraudPrep.size()!=count)return;
    static std::vector<Placement> placements;
    static std::vector<azel::DebugColorVertex> positions;
    static std::vector<Color> colors;
    static std::vector<Payload> payload;
    static std::vector<Run> runs;
    static std::vector<std::uint8_t> zero;
    positions.resize(count*6);
    colors.resize(count);
    payload.resize(count);
    zero.assign(count,0);
    runs.reserve(a.commands.size());
    placements.clear();
    const auto& sources=azel_bridge::published_submissions();
    for(const auto& r:g_sceneSubmissionRanges) {
        if(r.azelOrder>=sources.size())return;
        const auto& sub=sources[r.azelOrder];
        const auto& s=sub.state;
        if(!s.dynamic || !s.hasModelMatrix || s.billboard || sub.nativeTownShadow ||
           s.localCoordinatesX!=176 || s.localCoordinatesY!=112 || r.count==6)continue;
        const auto resource=azel_bridge::published_geometry_resource(
            std::uint32_t(sub.adaptedModelIndex),sub.modelGeneration);
        if(resource.model && resource.model->vertices.size()==6*r.count)
            placements.push_back({resource.model,s.modelMatrix,r.first,r.count});
    }
    for(const auto& cmd:a.commands)if(cmd.p>=count)return;
    const auto replay=[&](bool reduced) {
        Result r;
        const auto& omit=reduced?a.mask:zero;
        const auto start=sceKernelGetProcessTimeWide();
        for(const auto& b:placements) {
            if(omit[b.first])continue;
            float m[12];
            for(unsigned j=0;j<12;++j)m[j]=float(b.matrix[j])*(1.f/65536.f);
            const auto& src=b.model->vertices;
            const auto& indices=b.model->positionSources;
            auto* dst=positions.data()+6*b.first;
            for(std::size_t j=0;j<src.size();j+=6) {
                for(unsigned k:{0u,1u,2u,5u}) {
                    const auto& v=src[j+k];
                    auto& out=dst[j+k];
                    const auto prior=indices.size()==src.size()?std::size_t(indices[j+k]):j;
                    if(prior<j)out=dst[prior];
                    else {
                        out.x=v.x*m[0]+v.y*m[1]+v.z*m[2]+m[3];
                        out.y=v.x*m[4]+v.y*m[5]+v.z*m[6]+m[7];
                        out.z=v.x*m[8]+v.y*m[9]+v.z*m[10]+m[11];
                    }
                }
                dst[j+3]=dst[j];dst[j+4]=dst[j+2];
            }
            r.vertices+=unsigned(src.size());
        }
        const auto transformed=sceKernelGetProcessTimeWide();
        TownLightingMetrics metrics;
        traverseTownLighting<true>(colors.data(),omit.data(),metrics);
        const auto lit=sceKernelGetProcessTimeWide();
        for(std::size_t p=0;p<count;++p) {
            const unsigned writes=a.writes[p];
            if(!writes || omit[p])continue;
            auto& dst=payload[p].axis;
            if(writes&1u) {
                const auto* v=&g_sceneCpuMesh.vertices[6*p];
                fillMidpointGrid3x3(v[0].x,v[1].x,v[2].x,v[5].x,dst[0]);
                fillMidpointGrid3x3(v[0].y,v[1].y,v[2].y,v[5].y,dst[1]);
                fillMidpointGrid3x3(v[0].z,v[1].z,v[2].z,v[5].z,dst[2]);
                ++r.grids;
            }
            if(writes&2u) {
                const auto& c=colors[p].corner;
                for(int j=0;j<3;++j)fillMidpointGrid3x3(c[0][j],c[1][j],c[2][j],c[3][j],dst[j+3]);
                ++r.grids;
            }
        }
        const auto filled=sceKernelGetProcessTimeWide();
        runs.clear();
        for(const auto& cmd:a.commands) {
            if(omit[cmd.p])continue;
            if(!runs.empty() && runs.back().first+runs.back().count==cmd.p &&
               runs.back().texture==cmd.texture && runs.back().flags==cmd.flags)
                ++runs.back().count;
            else runs.push_back({cmd.p,1,cmd.texture,cmd.flags});
        }
        const auto done=sceKernelGetProcessTimeWide();
        r.transform=unsigned(transformed-start);r.light=unsigned(lit-transformed);
        r.payload=unsigned(filled-lit);r.plan=unsigned(done-filled);r.total=unsigned(done-start);
        r.tests=metrics.tests;r.hits=metrics.hits;r.runs=unsigned(runs.size());
        // Outside the stage timings. Verify each included placement and color
        // against live results and consume the entire scratch grid output.
        for(const auto& b:placements)if(!omit[b.first])
            for(auto i=6*b.first;i<6*(b.first+b.count);++i) {
                const auto& v=positions[i];const auto& w=g_sceneCpuMesh.vertices[i];
                r.errors+=unsigned(v.x!=w.x || v.y!=w.y || v.z!=w.z);
            }
        for(std::size_t p=0;p<count;++p)if(!omit[p] && g_liveTownGouraudPrep[p].visible) {
            r.errors+=unsigned(std::memcmp(colors[p].corner,g_sceneCpuMesh.gouraud555[p].corner,
                sizeof(colors[p].corner))!=0);
            for(int j=0;j<6;++j)if(a.writes[p]&(j<3?1:2))
                for(float v:payload[p].axis[j])r.errors+=unsigned(!std::isfinite(v));
        }
        return r;
    };
    static unsigned sequence=0;
    const bool reverse=(sequence++&1u)!=0;
    const auto start=sceKernelGetProcessTimeWide();
    coarseBalanced(reverse,replay,[&](Result f,Result g,Result c,Result d,Result wf,Result wc) {
        const auto same=[](Result x,Result y) {
            return !x.errors && !y.errors && x.tests==y.tests && x.hits==y.hits &&
                x.runs==y.runs && x.vertices==y.vertices && x.grids==y.grids;
        };
        const bool valid=same(f,g) && same(c,d) && same(f,wf) && same(c,wc) &&
            f.tests==g_profilePrimaryCornerTests && f.hits==g_profilePrimaryCornerReuses &&
            f.runs==a.expectedRuns && c.tests+a.removed==f.tests &&
            (!a.hidden || c.runs<=f.runs) && (a.hidden || same(f,c));
        const auto avg=[](unsigned x,unsigned y){return int((x+y+1)/2);};
        const int gross=avg(f.total,g.total)-avg(c.total,d.total);
        logging::writef("[NativeCoarsePipeline] publication=%llu valid=%u reducedFirst=%u errors=%u tests=%u,%u runs=%u,%u expected=%u vertices=%u,%u grids=%u,%u fullPair=%u,%u cutPair=%u,%u transformDelta=%d lightDelta=%d payloadDelta=%d planDelta=%d grossUs=%d netUs=%d control=%u benchUs=%u applied=0\n",
            static_cast<unsigned long long>(a.publication),unsigned(valid),unsigned(reverse),
            f.errors+g.errors+c.errors+d.errors+wf.errors+wc.errors,f.tests,c.tests,f.runs,c.runs,
            a.expectedRuns,f.vertices,c.vertices,f.grids,c.grids,f.total,g.total,c.total,d.total,
            avg(f.transform,g.transform)-avg(c.transform,d.transform),
            avg(f.light,g.light)-avg(c.light,d.light),avg(f.payload,g.payload)-avg(c.payload,d.payload),
            avg(f.plan,g.plan)-avg(c.plan,d.plan),gross,gross-int(a.buildUs)-int(a.queryUs),
            unsigned(!a.hidden),unsigned(sceKernelGetProcessTimeWide()-start));
    });
}
