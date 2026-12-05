#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cstdio>
using SceUID=int;
struct SceGxmFragmentProgram{};
struct SceGxmProgram{};
struct SceGxmTexture{void* pixels;};
struct NeptuneVdp1ColorBank{void* pixels;SceGxmTexture texture;};
namespace azel {struct DebugTextureVertex{float x,y,z,u,v;};}
constexpr int kWidth=960,kGxmPitch=1024,kHeight=544;
constexpr int SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4=1,SCE_GXM_MULTISAMPLE_NONE=0,
    SCE_GXM_MEMORY_ATTRIB_READ=1,SCE_GXM_CULL_NONE=0,SCE_GXM_POLYGON_MODE_TRIANGLE_FILL=0,
    SCE_GXM_DEPTH_FUNC_ALWAYS=1,SCE_GXM_DEPTH_WRITE_DISABLED=0,
    SCE_GXM_PRIMITIVE_TRIANGLES=0,SCE_GXM_INDEX_FORMAT_U16=0;
static int ctx,patcher,vertex,wp,infoParam;
static auto* g_probeContext=&ctx;static auto* g_probeShaderPatcher=&patcher;
static auto* g_textureVertexProgram=&vertex;static auto* g_textureWvpParam=&wp;
static auto* g_rgbaPresentInfo=&infoParam;
static bool g_rgbaPresentRegistered=true;static int g_rgbaPresentId=1;
static const unsigned char _binary_lagi_texture_v_gxp_start[1]={0};
static SceGxmFragmentProgram fp;
static int failAllocation=0,allocations=0,frees=0,creates=0,releases=0,draws=0;
static bool failProgram=false,failVertexUniform=false,failFragmentUniform=false,failStream=false,failDraw=false,failUniformWrite=false,failTextureBind=false;
static int sceGxmShaderPatcherCreateFragmentProgram(int*,int id,int fmt,int ms,const void* blend,const SceGxmProgram*,SceGxmFragmentProgram** out){
    assert(id==1&&fmt==1&&ms==0&&!blend);++creates;if(failProgram)return -1;*out=&fp;return 0;
}
static void sceGxmShaderPatcherReleaseFragmentProgram(int*,SceGxmFragmentProgram* p){assert(p==&fp);++releases;}
static void* probeGpuAlloc(unsigned n,unsigned flags,SceUID* id){assert(flags==1);if(failAllocation>0&&--failAllocation==0){*id=-1;return nullptr;}*id=++allocations;return std::malloc(n);}
static void freeMovieMappedBlock(SceUID& id,void*& p){if(p){assert(id>=0);std::free(p);++frees;}id=-1;p=nullptr;}
struct Matrix{float m[16];};static Matrix viewerIdentity(){return {{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1}};}
static float vbuf[16],fbuf[4];static const SceGxmTexture* boundTexture=nullptr;static void* boundStream=nullptr;
static void sceGxmSetVertexProgram(int*,int* p){assert(p==&vertex);}
static void sceGxmSetFragmentProgram(int*,SceGxmFragmentProgram* p){assert(p==&fp);}
static void sceGxmSetCullMode(int*,int m){assert(m==0);}
static void sceGxmSetFrontPolygonMode(int*,int m){assert(m==0);}
static void sceGxmSetBackPolygonMode(int*,int m){assert(m==0);}
static void sceGxmSetFrontDepthFunc(int*,int m){assert(m==1);}
static void sceGxmSetBackDepthFunc(int*,int m){assert(m==1);}
static void sceGxmSetFrontDepthWriteEnable(int*,int m){assert(m==0);}
static void sceGxmSetBackDepthWriteEnable(int*,int m){assert(m==0);}
static void sceGxmSetDefaultRegionClipAndViewport(int*,int x,int y){assert(x==959&&y==543);}
static int sceGxmReserveVertexDefaultUniformBuffer(int*,void** p){*p=failVertexUniform?nullptr:vbuf;return failVertexUniform?-1:0;}
static int sceGxmReserveFragmentDefaultUniformBuffer(int*,void** p){*p=failFragmentUniform?nullptr:fbuf;return failFragmentUniform?-1:0;}
static int sceGxmSetUniformDataF(void* dst,int* param,unsigned offset,unsigned count,const float* data){assert(!offset);assert((param==&wp&&count==16)||(param==&infoParam&&count==4));if(failUniformWrite)return -1;std::memcpy(dst,data,count*sizeof(float));return 0;}
static int sceGxmSetFragmentTexture(int*,unsigned i,const SceGxmTexture* p){assert(i==0);if(failTextureBind)return -1;boundTexture=p;return 0;}
static int sceGxmSetVertexStream(int*,unsigned i,void* p){assert(i==0);boundStream=p;return failStream?-1:0;}
static int sceGxmDraw(int*,int,int,const void* indices,unsigned n){
    assert(n==6&&boundTexture&&boundStream&&fbuf[0]==1&&vbuf[0]==1&&vbuf[15]==1);
    const auto* v=static_cast<const azel::DebugTextureVertex*>(boundStream);
    assert(v[0].u==0&&v[1].u==960.f/1024.f&&v[2].v==1&&v[3].u==960.f/1024.f);
    const std::uint16_t expected[]={0,1,2,2,1,3};assert(std::memcmp(indices,expected,sizeof(expected))==0);
    ++draws;return failDraw?-1:0;
}
#include "../src/platform/vita/neptune_vdp1_replay.inc"
int main(){
    int a=1,b=2;NeptuneVdp1ColorBank source{&a,{&a}},destination{&b,{&b}};
    assert(!drawVdp1Replay(source,destination));
    failProgram=true;assert(!prepareVdp1Replay());failProgram=false;
    failAllocation=2;assert(!prepareVdp1Replay());assert(!g_vdp1ReplayProgram&&!g_vdp1ReplayVertices&&!g_vdp1ReplayIndices);
    assert(prepareVdp1Replay());const auto allocated=allocations;assert(prepareVdp1Replay()&&allocations==allocated);
    assert(!drawVdp1Replay(source,source));assert(!drawVdp1Replay(source,{nullptr,{nullptr}}));
    failVertexUniform=true;assert(!drawVdp1Replay(source,destination));failVertexUniform=false;
    failFragmentUniform=true;assert(!drawVdp1Replay(source,destination));failFragmentUniform=false;
    failUniformWrite=true;assert(!drawVdp1Replay(source,destination));failUniformWrite=false;
    failTextureBind=true;assert(!drawVdp1Replay(source,destination));failTextureBind=false;
    failStream=true;assert(!drawVdp1Replay(source,destination));failStream=false;assert(draws==0);
    failDraw=true;assert(!drawVdp1Replay(source,destination));failDraw=false;
    assert(drawVdp1Replay(source,destination)&&boundTexture==&source.texture&&draws==2);
    releaseVdp1Replay();releaseVdp1Replay();assert(frees==allocations&&releases==creates-1);
    std::puts("PASS unblended replay setup, cropped native viewport, no source/destination alias, failure cleanup and retirement");
}
