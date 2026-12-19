// Included in the renderer namespace. One private, synchronous scene.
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
    unsigned count=0,eligible=0,unsupported=0,overflow=0,packUs=0,submitUs=0,waitUs=0;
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
        freeMovieMappedBlock(iuid,indices);
        freeMovieMappedBlock(cuid,color);
        *this={};
    }
    void put(const glight::Vertex& v) {
        glight::place(static_cast<glight::Vertex*>(vertices),count++,v,triangle,pointSize);
    }
    void reset() {
        polygons.clear();
        count=eligible=unsupported=overflow=0;
        for(unsigned i=0;i<glight::controls;++i)put(glight::control(i));
    }
    bool allocateStream() {
        freeMovieMappedBlock(vuid,vertices);
        const unsigned length=glight::capacity*(triangle?3:1);
        vertices=probeGpuAlloc(length*sizeof(glight::Vertex),SCE_GXM_MEMORY_ATTRIB_READ,&vuid);
        return vertices!=nullptr;
    }
    bool draw() {
        const auto begin=sceKernelGetProcessTimeWide();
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
        if(rc>=0){
            stage="draw";
            rc=sceGxmDraw(ctx,triangle?SCE_GXM_PRIMITIVE_TRIANGLES:SCE_GXM_PRIMITIVE_POINTS,
                SCE_GXM_INDEX_FORMAT_U16,indices,count*(triangle?3:1));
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
        sceGxmFinish(ctx);
        submitUs=unsigned(wait-begin);
        waitUs=unsigned(sceKernelGetProcessTimeWide()-wait);
        if(end<0){stage="end";rc=end;return false;}
        if(rc<0)return false;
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
        static const char* names[]={"aTarget","aDelta","aNormal","aDirection",
            "aBase","aColumn0","aColumn1","aColumn2"};
        SceGxmVertexAttribute attributes[8]{};
        for(unsigned i=0;i<8;++i) {
            stage=names[i];
            const auto* param=sceGxmProgramFindParameterByName(program,names[i]);
            if(!param)return false;
            auto& a=attributes[i];
            a.offset=16*i;
            a.format=SCE_GXM_ATTRIBUTE_FORMAT_F32;
            a.componentCount=i==4?3:4;
            a.regIndex=sceGxmProgramParameterGetResourceIndex(param);
        }
        SceGxmVertexStream stream{};
        stream.stride=sizeof(glight::Vertex);
        stream.indexSource=SCE_GXM_INDEX_SOURCE_INDEX_16BIT;
        stage="vp";
        if((rc=sceGxmShaderPatcherCreateVertexProgram(patch,id,attributes,8,&stream,1,&vp))<0)return false;
        stage="fp";
        if((rc=sceGxmShaderPatcherCreateFragmentProgram(patch,g_probeFragmentProgramId,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,SCE_GXM_MULTISAMPLE_NONE,nullptr,program,&fp))<0)return false;
        stage="allocate";
        color=probeGpuAlloc(glight::width*glight::height*4,SCE_GXM_MEMORY_ATTRIB_RW,&cuid);
        indices=probeGpuAlloc(glight::capacity*3*sizeof(std::uint16_t),SCE_GXM_MEMORY_ATTRIB_READ,&iuid);
        if(!color || !indices || !allocateStream())return false;
        for(unsigned i=0;i<glight::capacity*3;++i)static_cast<std::uint16_t*>(indices)[i]=std::uint16_t(i);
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
        return draw();
    }
    void collect(std::size_t p,unsigned mode,const LivePolygonLightState& l,const std::int16_t* row) {
        const auto& r=g_sceneCpuMesh.polygonRecords[p];
        if(!l.additionalLight.active || !l.additionalPointPerCorner)return;
        ++eligible;
        if(l.transientLaserLightCount || (mode!=1 && r.lightingCount<4)){++unsupported;return;}
        if(count+4>glight::capacity){++overflow;return;}
        const auto basis=lagi::prepare_point_corner_basis(l.modelBasis,l.additionalPointView);
        glight::Vertex inputs[4];
        for(unsigned c=0;c<4;++c) {
            const auto& v=g_sceneCpuMesh.vertices[6*p+(c==3?5:c)];
            const float xyz[3]={v.x,v.y,v.z};
            if(!glight::make(inputs[c],l,r.lighting[mode==1?0:c],mode,row,xyz,basis)){
                ++unsupported;return;
            }
        }
        for(const auto& v:inputs)put(v);
        polygons.push_back(p);
    }
};
static GpuCornerAudit g_gpuCorners;
static void releaseGpuCorners(){g_gpuCorners.release();}
