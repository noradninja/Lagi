// The runtime controller is separate from disposable GXM probe resources.
#if LAGI_NATIVE_GPU_LIGHTING_AB
struct LightingTrial {
    using Plan=glight::Schedule;
    Plan plan;
    glight::Decoder decoder;
    std::vector<std::uint8_t> omitted;
    bool checked=false,used=false;
    unsigned residualUs=0,readUs=0,visible=0,work=0;
    struct Sample {
        unsigned tests,visible,render,tasks,lighting;
        unsigned gather,emit,upload,submit,wait,residual,read,hits,misses,draws,merged;
    } pair[4]{};

    void begin(bool eligible){
        checked=used=false;
        residualUs=readUs=work=0;
        visible=g_profileGouraudVisibleQuads;
        plan.begin(azel_bridge::published_frame_number(),g_sceneGameMode,eligible);
    }
    bool gpu()const{return plan.path==Plan::GPU;}
    bool checking()const{return plan.path==Plan::Check;}
    void stop(const char* reason){
        if(!plan.locked)logging::writef("[GpuLightStop] publication=%llu reason=%s cpu=1\n",
            static_cast<unsigned long long>(plan.publication),reason);
        plan.locked=true;
    }
    void record(){
        const auto& a=g_gpuCorners;
        if(plan.path==Plan::Off || plan.locked)return;
        if(checking()){plan.end(checked);return;}
        if(gpu()!=used || plan.publication!=azel_bridge::published_frame_number()){
            plan.end(false);return;
        }
        auto& s=pair[plan.step()];
        s={};
        s.tests=work;
        s.visible=visible;s.render=g_profileRenderUs;s.tasks=g_profileTasksUs;s.lighting=g_profileLightingUs;
        if(used){
            s.tests+=unsigned(a.polygons.size())*4;
            s.gather=a.gatherUs;s.emit=a.emitUs;s.upload=a.uploadUs;s.submit=a.submitUs;
            s.wait=a.waitUs;s.residual=residualUs;s.read=readUs;
            s.hits=a.cache.hits;s.misses=a.cache.misses;
            s.draws=unsigned(a.batch.spans.size());s.merged=a.batch.merged;
        }
        // Publish complete quartets only. Poll every fifth group so both
        // orders are represented equally, after closing the render timer.
        if(plan.step()==3 && plan.group()%5==0){
            const auto& x=pair[plan.reversed()?0:1];
            const auto& y=pair[plan.reversed()?3:2];
            logging::writef("[GpuLightAB] first=%llu scene=%u reverse=%u "
                "work=%u,%u,%u,%u visible=%u,%u,%u,%u render=%u,%u,%u,%u "
                "tasks=%u,%u,%u,%u light=%u,%u,%u,%u "
                "gather=%u,%u emit=%u,%u upload=%u,%u submit=%u,%u wait=%u,%u "
                "residual=%u,%u read=%u,%u hits=%u,%u misses=%u,%u draws=%u,%u merged=%u,%u\n",
                static_cast<unsigned long long>(plan.publication-3),plan.scene,unsigned(plan.reversed()),
                pair[0].tests,pair[1].tests,pair[2].tests,pair[3].tests,
                pair[0].visible,pair[1].visible,pair[2].visible,pair[3].visible,
                pair[0].render,pair[1].render,pair[2].render,pair[3].render,
                pair[0].tasks,pair[1].tasks,pair[2].tasks,pair[3].tasks,
                pair[0].lighting,pair[1].lighting,pair[2].lighting,pair[3].lighting,
                x.gather,y.gather,x.emit,y.emit,x.upload,y.upload,x.submit,y.submit,x.wait,y.wait,
                x.residual,y.residual,x.read,y.read,x.hits,y.hits,x.misses,y.misses,
                x.draws,y.draws,x.merged,y.merged);
        }
        plan.end(true);
    }
};
static LightingTrial g_lightingTrial;
#endif
