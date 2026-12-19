// Scratch-only primary point lookup, keyed by the current physical
// submission. No pointers or lighting results survive into another replay.
struct IndexedLightingReplay {
    enum Mode : unsigned { Reference, Direct, Batch };
    struct Point {
        lagi::AdditionalModelLight value{};
        bool accepted=false,present=false;
    };
    std::vector<Point> points;
    std::vector<const SceneSubmissionRange*> owner;
    lagi::IndexedPointBatch batch;
    Mode mode=Reference;
    bool verify=false;
    unsigned groups=0,indexed=0,unique=0,errors=0,invalid=0;
    std::size_t end=0;

    void start(Mode m,bool check,std::size_t n) {
        mode=m;verify=check;
        groups=indexed=unique=errors=invalid=0;
        end=0;batch.clear();
        if(check && m==Reference)points.assign(4*n,{});
        if(m==Reference)return;
        owner.assign(n,nullptr);
        for(const auto& r:g_sceneSubmissionRanges) {
            if(!r.count || r.first>n || r.count>n-r.first){++invalid;continue;}
            std::fill_n(owner.begin()+r.first,r.count,&r);
        }
    }
    // Enter on the first actual primary request. The first occurrence
    // of the native position might belong to an invisible polygon.
    void enter(std::size_t p,unsigned slot) {
        batch.clear();
        end=p+1;
        const auto* r=owner[p];
        if(!r)return; // Edge and synthesized polygons use the scalar cache.
        end=r->first+r->count;
        const auto& sources=azel_bridge::published_submissions();
        if(r->azelOrder>=sources.size()){++invalid;return;}
        const auto& sub=sources[r->azelOrder];
        if(!sub.modelGeneration || sub.adaptedModelIndex<0)return;
        const auto resource=azel_bridge::published_geometry_resource(
            std::uint32_t(sub.adaptedModelIndex),sub.modelGeneration);
        const auto* model=resource.model;
        if(!model || model->polygons.size()!=r->count ||
            model->vertices.size()!=r->count*6)return;
        // A submission normally owns one light. Never alias separate slots.
        for(auto j=p;j<end;++j)if(g_liveTownPolygonLightIndices[j]!=slot)return;
        const auto& l=g_liveTownLightStates[slot];
        if(!batch.begin(r->first,r->count,model->positionSources,slot,
            l.additionalPointParams,l.additionalPointView,l.modelBasis,l.additionalLight.color))return;
        ++groups;
        if(mode==Direct)return;
        for(auto j=p;j<end;++j) {
            if(!g_liveTownGouraudPrep[j].visible)continue;
            const auto& record=g_sceneCpuMesh.polygonRecords[j];
            const unsigned kind=(record.lightingControl>>8)&3u;
            if(!kind || !record.lightingCount)continue;
            for(unsigned c=0;c<4;++c) {
                if((kind==1?0u:c)>=record.lightingCount)continue;
                const auto& v=g_sceneCpuMesh.vertices[6*j+(c==3?5:c)];
                const float xyz[3]={v.x,v.y,v.z};
                if(!batch.queue(j,c,xyz)){batch.clear();++invalid;return;}
            }
        }
        batch.evaluateQueued();
    }
    bool lookup(std::size_t p,unsigned corner,unsigned slot,const float xyz[3],
        lagi::AdditionalModelLight& light,bool& accepted,bool& reused) {
        if(mode==Reference)return false;
        if(p>=end)enter(p,slot);
        if(!batch.matches(p,slot))return false;
        if(!batch.lookup(p,corner,slot,xyz,light,accepted,reused)){++invalid;return false;}
        ++indexed;
        unique+=unsigned(!reused);
        return true;
    }
    void observe(std::size_t p,unsigned c,const lagi::AdditionalModelLight& light,bool accepted) {
        auto& q=points[p*4+c];
        if(mode==Reference){q={light,accepted,true};return;}
        bool same=q.present && q.accepted==accepted && q.value.active==light.active;
        for(unsigned k=0;k<3;++k)
            same=same && q.value.vector[k]==light.vector[k] && q.value.color[k]==light.color[k];
        errors+=unsigned(!same);
    }
    void finish(){batch.clear();owner.clear();}
};
static IndexedLightingReplay g_indexedLighting;
