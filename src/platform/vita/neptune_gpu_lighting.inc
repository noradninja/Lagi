// Included in the renderer namespace. A private lighting scene can overlap
// CPU preparation. Retire before readback, mutation or a subsequent scene.
// Never borrow display, history, sprite or RBG storage.
namespace glight=lagi::gpu_light;
struct GpuCornerAudit {
    SceGxmRenderTarget* target=nullptr;
    SceGxmColorSurface surface{};
    SceGxmShaderPatcherId id{};
    SceGxmVertexProgram* vp=nullptr;
    SceGxmFragmentProgram* fp=nullptr;
    bool registered=false,attempted=false,ready=false,triangle=false,pending=false;
    SceUID vuid=-1,iuid=-1,cuid=-1;
    void *vertices=nullptr,*indices=nullptr,*color=nullptr;
    unsigned pointSize=1;
    glight::Batch batch;
    const SceGxmProgramParameter* uniform=nullptr;
    SceUID clipUid=-1;
    void* targets=nullptr;
    unsigned uploadUs=0;
#if LAGI_NATIVE_GPU_LIGHTING_AB
    struct Request {
        std::size_t polygon;
        unsigned mode;
        std::int16_t row[3];
    };
    std::vector<Request> requests;
    glight::DeltaCache<> cache;
    unsigned gatherUs=0,emitUs=0;
#endif
    unsigned eligible=0,unsupported=0,overflow=0,packUs=0,submitUs=0,waitUs=0;
    unsigned long long publication=0;
    std::vector<std::size_t> polygons;
    std::vector<std::uint8_t> changed;
    int rc=0;
    const char* stage="init";

    void release() {
        if(fp)sceGxmShaderPatcherReleaseFragmentProgram(g_probeShaderPatcher,fp);
        if(vp)sceGxmShaderPatcherReleaseVertexProgram(g_probeShaderPatcher,vp);
        if(registered)sceGxmShaderPatcherUnregisterProgram(g_probeShaderPatcher,id);
        if(target)sceGxmDestroyRenderTarget(target);
        freeMovieMappedBlock(vuid,vertices);
        freeMovieMappedBlock(clipUid,targets);
        freeMovieMappedBlock(iuid,indices);
        freeMovieMappedBlock(cuid,color);
        *this={};
    }
    void reset() {
        polygons.clear();
#if LAGI_NATIVE_GPU_LIGHTING_AB
        requests.clear();cache.begin();
#endif
        eligible=unsupported=overflow=0;
        batch.reset(triangle);
    }
    bool allocateStream() {
        const unsigned copies=triangle?3:1;
        const unsigned length=glight::capacity*copies;
        vertices=probeGpuAlloc(length*sizeof(glight::Corner),SCE_GXM_MEMORY_ATTRIB_READ,&vuid);
        targets=probeGpuAlloc(length*sizeof(glight::Clip),SCE_GXM_MEMORY_ATTRIB_READ,&clipUid);
        if(!vertices || !targets)return false;
        auto* clip=static_cast<glight::Clip*>(targets);
        for(unsigned n=0;n<glight::capacity;++n)
            for(unsigned k=0;k<copies;++k)clip[n*copies+k]=glight::clip(n,pointSize,k);
        return true;
    }
    bool draw(bool defer=false) {
        const auto upload=sceKernelGetProcessTimeWide();
        std::memcpy(vertices,batch.records.data(),batch.bytes());
        const auto begin=sceKernelGetProcessTimeWide();
        uploadUs=unsigned(begin-upload);
        // Alpha zero marks unwritten cells, including stale data after an
        // incomplete draw. Device retirement precedes every CPU read/write.
        std::memset(color,0,glight::width*glight::height*4);
        auto* ctx=g_probeContext;
        stage="begin";
        rc=sceGxmBeginScene(ctx,0,target,nullptr,nullptr,nullptr,&surface,nullptr);
        if(rc<0)return false;
        sceGxmSetDefaultRegionClipAndViewport(ctx,glight::width-1,glight::height-1);
        sceGxmSetCullMode(ctx,SCE_GXM_CULL_NONE);
        const auto mode=triangle?SCE_GXM_POLYGON_MODE_TRIANGLE_FILL:SCE_GXM_POLYGON_MODE_POINT;
        sceGxmSetFrontPolygonMode(ctx,mode);
        sceGxmSetBackPolygonMode(ctx,mode);
        sceGxmSetFrontPointLineWidth(ctx,triangle?1:pointSize);
        sceGxmSetBackPointLineWidth(ctx,triangle?1:pointSize);
        sceGxmSetFrontDepthFunc(ctx,SCE_GXM_DEPTH_FUNC_ALWAYS);
        sceGxmSetBackDepthFunc(ctx,SCE_GXM_DEPTH_FUNC_ALWAYS);
        sceGxmSetFrontDepthWriteEnable(ctx,SCE_GXM_DEPTH_WRITE_DISABLED);
        sceGxmSetBackDepthWriteEnable(ctx,SCE_GXM_DEPTH_WRITE_DISABLED);
        sceGxmSetVertexProgram(ctx,vp);
        sceGxmSetFragmentProgram(ctx,fp);
        stage="stream";
        rc=sceGxmSetVertexStream(ctx,0,vertices);
        if(rc>=0)rc=sceGxmSetVertexStream(ctx,1,targets);
        const auto* ix=static_cast<const std::uint16_t*>(indices);
        for(const auto& span:batch.spans) {
            if(rc<0)break;
            stage="uniform";
            void* data=nullptr;
            rc=sceGxmReserveVertexDefaultUniformBuffer(ctx,&data);
            if(rc<0 || !data){if(!data && rc>=0)rc=-1;break;}
            rc=sceGxmSetUniformDataF(data,uniform,0,20,span.light.words);
            if(rc<0)break;
            stage="draw";
            const unsigned offset=span.first<glight::controls
                ? glight::capacity*3+span.first*4 : span.first*batch.copies;
            rc=sceGxmDraw(ctx,triangle?SCE_GXM_PRIMITIVE_TRIANGLES:SCE_GXM_PRIMITIVE_POINTS,
                SCE_GXM_INDEX_FORMAT_U16,ix+offset,span.count*batch.copies);
        }
        sceGxmSetFrontPolygonMode(ctx,SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
        sceGxmSetBackPolygonMode(ctx,SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
        sceGxmSetFrontDepthFunc(ctx,SCE_GXM_DEPTH_FUNC_LESS_EQUAL);
        sceGxmSetBackDepthFunc(ctx,SCE_GXM_DEPTH_FUNC_LESS_EQUAL);
        sceGxmSetFrontDepthWriteEnable(ctx,SCE_GXM_DEPTH_WRITE_ENABLED);
        sceGxmSetBackDepthWriteEnable(ctx,SCE_GXM_DEPTH_WRITE_ENABLED);
        sceGxmSetFrontPointLineWidth(ctx,1);
        sceGxmSetBackPointLineWidth(ctx,1);
        const int end=sceGxmEndScene(ctx,nullptr,nullptr);
        const auto wait=sceKernelGetProcessTimeWide();
        submitUs=unsigned(wait-begin);
        if(end<0 || rc<0) {
            sceGxmFinish(ctx);
            if(end<0){stage="end";rc=end;}
            return false;
        }
        return defer || retire();
    }
    bool retire(){
        const auto wait=sceKernelGetProcessTimeWide();
        sceGxmFinish(g_probeContext);
        waitUs=unsigned(sceKernelGetProcessTimeWide()-wait);
        stage="controls";
        const auto* data=static_cast<const volatile std::uint32_t*>(color);
        for(unsigned i=0;i<glight::controls;++i) {
            const auto pixel=data[glight::offset(i)];
            for(unsigned k=0;k<3;++k)
                if(!glight::covered(pixel) || glight::unpack(pixel,k)!=glight::expected(i)[k]){
                    logging::writef("[GpuLightControl] triangle=%u case=%u pixel=%08x channel=%u expected=%d\n",
                        unsigned(triangle),i,unsigned(pixel),k,glight::expected(i)[k]);
                    return false;
                }
        }
        stage="ready";
        return true;
    }
    bool init() {
        for(const unsigned size:{1u,2u,0u}){
            pointSize=size;
            triangle=!size;
            const bool ok=tryCoverage();
            logging::writef("[GpuLightCoverage] size=%u result=%s stage=%s rc=%08x\n",
                size,ok?"PASS":"FAIL",stage,unsigned(rc));
            if(ok)return true;
            if(!size || !std::strcmp(stage,"end") || !std::strcmp(stage,"begin"))return false;
            release();
        }
        return false;
    }
    bool tryCoverage() {
        auto* patch=g_probeShaderPatcher;
        const auto* program=reinterpret_cast<const SceGxmProgram*>(
            triangle?_binary_lagi_native_corner_0_v_gxp_start:
            pointSize==1?_binary_lagi_native_corner_1_v_gxp_start:_binary_lagi_native_corner_2_v_gxp_start);
        stage="check";
        if((rc=sceGxmProgramCheck(program))<0)return false;
        stage="register";
        if((rc=sceGxmShaderPatcherRegisterProgram(patch,program,&id))<0)return false;
        registered=true;
        stage="lightData";
        uniform=sceGxmProgramFindParameterByName(program,"lightData");
        if(!uniform)return false;
        static const char* names[]={"aTarget","aDelta","aBase","aNormal"};
        const unsigned offsets[]={0,offsetof(glight::Corner,delta),
            offsetof(glight::Corner,base),offsetof(glight::Corner,normal)};
        SceGxmVertexAttribute attributes[4]{};
        for(unsigned i=0;i<4;++i) {
            stage=names[i];
            const auto* param=sceGxmProgramFindParameterByName(program,names[i]);
            if(!param)return false;
            auto& a=attributes[i];
            a.streamIndex=i==0?1:0;
            a.offset=offsets[i];
            a.format=i==3?SCE_GXM_ATTRIBUTE_FORMAT_S16:SCE_GXM_ATTRIBUTE_FORMAT_F32;
            a.componentCount=i==0?2:3;
            a.regIndex=sceGxmProgramParameterGetResourceIndex(param);
        }
        SceGxmVertexStream streams[2]{};
        streams[0].stride=sizeof(glight::Corner);
        streams[1].stride=sizeof(glight::Clip);
        for(auto& stream:streams)stream.indexSource=SCE_GXM_INDEX_SOURCE_INDEX_16BIT;
        stage="vp";
        if((rc=sceGxmShaderPatcherCreateVertexProgram(patch,id,attributes,4,streams,2,&vp))<0)return false;
        stage="fp";
        if((rc=sceGxmShaderPatcherCreateFragmentProgram(patch,g_probeFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,SCE_GXM_MULTISAMPLE_NONE,nullptr,program,&fp))<0)return false;
        stage="allocate";
        color=probeGpuAlloc(glight::width*glight::height*4,SCE_GXM_MEMORY_ATTRIB_RW,&cuid);
        indices=probeGpuAlloc((glight::capacity*3+4*glight::controls)*sizeof(std::uint16_t),SCE_GXM_MEMORY_ATTRIB_READ,&iuid);
        if(!color || !indices || !allocateStream())return false;
        for(unsigned i=0;i<glight::capacity*3;++i)static_cast<std::uint16_t*>(indices)[i]=std::uint16_t(i);
        // One draw per control. Keep each index address aligned even
        // for a single point. Live spans start on quad boundaries.
        auto* ix=static_cast<std::uint16_t*>(indices)+glight::capacity*3;
        const unsigned copies=triangle?3:1;
        for(unsigned q=0;q<glight::controls;++q)
            for(unsigned k=0;k<copies;++k)ix[q*4+k]=std::uint16_t(q*copies+k);
        stage="surface";
        if((rc=sceGxmColorSurfaceInit(&surface,SCE_GXM_COLOR_FORMAT_A8B8G8R8,
            SCE_GXM_COLOR_SURFACE_LINEAR,SCE_GXM_COLOR_SURFACE_SCALE_NONE,
            SCE_GXM_OUTPUT_REGISTER_SIZE_32BIT,glight::width,glight::height,glight::width,color))<0)return false;
        SceGxmRenderTargetParams rp{};
        rp.width=glight::width;rp.height=glight::height;rp.scenesPerFrame=1;
        rp.multisampleMode=SCE_GXM_MULTISAMPLE_NONE;rp.driverMemBlock=-1;
        stage="target";
        if((rc=sceGxmCreateRenderTarget(&rp,&target))<0)return false;
        reset();
        batch.fillGrid();
        const bool passed=draw();
        if(!passed && std::strcmp(stage,"controls"))return false;
        const auto* pixels=static_cast<const volatile std::uint32_t*>(color);
        unsigned missing=0,wrong=0,covered=0;
        for(unsigned n=0;n<glight::width*glight::height;++n)
            covered+=unsigned(glight::covered(pixels[n]));
        for(unsigned n=0;n<glight::capacity;++n){
            const auto pixel=pixels[glight::offset(n)];
            if(!glight::covered(pixel)){++missing;continue;}
            for(unsigned k=0;k<3;++k){
                const int code=n<glight::controls?glight::expected(n)[k]:int((n>>(5*k))&31);
                if(glight::unpack(pixel,k)!=code){++wrong;break;}
            }
        }
        logging::writef("[GpuLightGrid] size=%u cells=%u missing=%u wrong=%u coveredPixels=%u first=%08x,%08x,%08x,%08x\n",
            pointSize,glight::capacity,missing,wrong,covered,unsigned(pixels[0]),unsigned(pixels[1]),
            unsigned(pixels[glight::width]),unsigned(pixels[glight::width+1]));
        if(!passed)return false;
        if(missing || wrong){stage="grid";return false;}
        return true;
    }
    void collect(std::size_t p,unsigned mode,const LivePolygonLightState& l,const std::int16_t* row) {
        const auto& r=g_sceneCpuMesh.polygonRecords[p];
        if(!l.additionalLight.active || !l.additionalPointPerCorner)return;
        ++eligible;
        if(l.transientLaserLightCount || (mode!=1 && r.lightingCount<4)){++unsupported;return;}
#if LAGI_NATIVE_GPU_LIGHTING_AB
        requests.push_back({p,mode,{row[0],row[1],row[2]}});
    }
    void emit(const Request& req) {
        const auto p=req.polygon;
        const auto mode=req.mode;
        const auto* row=req.row;
        const auto& l=g_liveTownLightStates[g_liveTownPolygonLightIndices[p]];
        const auto& r=g_sceneCpuMesh.polygonRecords[p];
#endif
        if(batch.count()+4>glight::capacity){++overflow;return;}
        const unsigned slot=g_liveTownPolygonLightIndices[p];
        glight::LightBlock block{};
        if(!batch.same(slot)){
            const auto basis=lagi::prepare_point_corner_basis(l.modelBasis,l.additionalPointView);
            if(!glight::prepareBlock(block,l,basis)){++unsupported;return;}
        }
        glight::Corner inputs[4];
        for(unsigned c=0;c<4;++c) {
            const auto& v=g_sceneCpuMesh.vertices[6*p+(c==3?5:c)];
            const float xyz[3]={v.x,v.y,v.z};
#if LAGI_NATIVE_GPU_LIGHTING_AB
            if(!cache.prepare(inputs[c],slot,l,r.lighting[mode==1?0:c],mode,row,xyz)){
#else
            if(!glight::prepareCorner(inputs[c],l,r.lighting[mode==1?0:c],mode,row,xyz)){
#endif
                ++unsupported;return;
            }
        }
#if LAGI_NATIVE_GPU_LIGHTING_AB
        batch.quad(slot,block,inputs,true);
#else
        batch.quad(slot,block,inputs);
#endif
        polygons.push_back(p);
    }
};
static GpuCornerAudit g_gpuCorners;
static void releaseGpuCorners(){g_gpuCorners.release();}
