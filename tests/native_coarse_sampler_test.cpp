// CPU harness for the actual pre-visibility sampler. Fake only the platform
// boundary and identity projection. No assertions about SGX timing.
#include "neptune/coarse_occlusion.h"
#include <cassert>
#include <cstring>
#include <optional>
#include <cstdio>
#include <string>
#define LAGI_GROUND_EFFECT_DEPTH_BIAS 1
namespace lagi {
bool native_scene_depth_mode(int){return true;}
bool vdp1_half_transparent(int pm){return pm==3;}
struct AdditionalModelLight {int vector[3]{},color[3]{};};
struct NativeFrameCornerCache {
    unsigned hits=0,misses=0;
    void beginFrame(unsigned){hits=misses=0;}
    bool evaluate(unsigned,const float*,int,int,int,const int*,AdditionalModelLight&){++misses;return true;}
};
}
namespace logging {
std::string log;
template<class... T> void writef(const char* f,T... t) {
    char line[1024];std::snprintf(line,sizeof(line),f,t...);log+=line;
}
}
struct ViewerMat4 {float m[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};};
unsigned sceKernelGetProcessTimeWide(){static unsigned t;return ++t;}
int viewerRenderWidth(){return 960;}
int viewerRenderHeight(){return 544;}
struct Range {unsigned first,count,azelOrder;};
struct Vertex {float x,y,z;};
struct Local {std::vector<Vertex> vertices;std::vector<std::uint16_t> positionSources;};
namespace azel {using DebugColorVertex=Vertex;struct SaturnGouraud555Quad {float corner[4][3]{};};}
struct Source {
    std::uint64_t modelGeneration=0;
    int adaptedModelIndex=0;
    struct State {
        bool hasModelMatrix=true,billboard=false;
        int localCoordinatesX=176,localCoordinatesY=112,animatedColorCount=0;
        std::int32_t modelMatrix[12]={65536,0,0,0,0,65536,0,0,0,0,65536,0};
        bool dynamic=false;
    } state;
    bool nativeTownShadow=false;
};
namespace azel_bridge {
using LiveVdp1Model=Local;

auto& published_submissions(){static std::vector<Source> s(2);return s;}
Local local;
struct Published {const Local* model;};
Published published_geometry_resource(unsigned,std::uint64_t g){return {g?&local:nullptr};}
unsigned published_frame_number(){return 120;}
}
struct Record {unsigned cmdPmod=0,lightingControl=256,lightingCount=1;};
struct Mesh {
    std::vector<azel::SaturnGouraud555Quad> gouraud555{3};
    std::vector<Record> polygonRecords=std::vector<Record>(3);
    std::vector<unsigned> polygonTextureIndices={0,0,0};
    std::vector<Vertex> vertices=std::vector<Vertex>(18);
} g_sceneCpuMesh;
struct Texture {bool opaque=true,mesh=false,data=true;unsigned width=1,height=1,cmdPmod=0;};
std::vector<Texture> g_vdp1GpuTextures(1);
std::vector<Range> g_liveTownMeshRanges,g_sceneSubmissionRanges={{1,2,1},{0,1,0}};
std::optional<unsigned> g_sceneSubmissionPolygonPrefix=3;
unsigned g_liveTownStaticPolygonCount=1,g_sceneGameMode=2,g_nativeOcclusionPublication=120;
enum class ResidentVdp1Model {LiveTown};
auto g_residentVdp1Model=ResidentVdp1Model::LiveTown;
bool g_vdp1TexturedReady=true;
std::uint64_t g_coarseStaticEpoch=1;
std::vector<unsigned> g_groundEffectBiasPolygons(3),g_nativeOcclusionMask={0,2,2};
struct Light {int additionalPointParams=0,additionalPointView=0,modelBasis=0;lagi::AdditionalModelLight additionalLight;};
std::vector<Light> g_liveTownLightStates(1);
unsigned g_liveTownPolygonLightIndices[3]{};
struct Slot {unsigned requests=4,hits=0;bool visible=true;};
std::vector<Slot> g_liveTownGouraudPrep(3),g_nativeModelWorkSlots(3);
unsigned g_profilePrimaryCornerTests=12,g_profilePrimaryCornerReuses=0;
bool projectNativeAuditQuad(const ViewerMat4&,std::size_t p,neptune::OcclusionQuad& q) {
    const auto& b=g_sceneCpuMesh.vertices[6*p];
    for(int i=0;i<9;++i)q[i]={60.+60*b.x*(1-i%3),34.-34*b.y*(1-i/3),b.z};
    return true;
}
#include "../src/platform/vita/neptune_coarse_audit.inc"
struct TownLightingMetrics {unsigned tests=0,hits=0;};
template<bool replay> void traverseTownLighting(azel::SaturnGouraud555Quad* colors,
    const std::uint8_t* omit,TownLightingMetrics& r) {
    static_assert(replay);
    for(int i=0;i<3;++i)if(!omit[i]){colors[i]={};r.tests+=4;}
}
void fillMidpointGrid3x3(float a,float b,float c,float d,float* out){
    std::fill_n(out,9,(a+b+c+d)*.25f);
}
#include "../src/platform/vita/neptune_coarse_pipeline.inc"
int main(){
    for(bool reverse:{false,true}) {
        std::string order;
        coarseBalanced(reverse,[&](bool cut){order+=cut?'B':'A';return cut;},
            [](bool f,bool f2,bool c,bool c2,bool wf,bool wc){assert(!f && !f2 && c && c2 && !wf && wc);});
        assert(order==(reverse?"BABAAB":"ABABBA"));
    }
    auto rect=[](int p,float s,float z){
        auto* v=g_sceneCpuMesh.vertices.data()+p*6;
        v[0]={-s,s,z};v[1]={s,s,z};v[2]={s,-s,z};v[5]={-s,-s,z};
        v[3]=v[0];v[4]=v[2];
    };
    rect(0,.8f,.2f);rect(1,.1f,.7f);rect(2,.2f,.8f);
    azel_bridge::published_submissions()[1].state.dynamic=true;
    ViewerMat4 m;
    sampleCoarseModels(m);assert(!g_coarse.ready);
    g_coarsePositiveProbe=true;
    sampleCoarseModels(m);assert(g_coarse.ready && !g_coarse.hit && g_coarse.hidden==1);
    assert(!g_coarse.mask[0] && g_coarse.mask[1] && g_coarse.mask[2]);
    reportCoarseModels(true,1);assert(g_coarse.pending);measureCoarsePrimary(g_coarse,g_coarse.removed);
    assert(logging::log.find("valid=1 reducedFirst=0 fullTests=12 cutTests=4")!=std::string::npos);
    rect(2,.1f,.1f);sampleCoarseModels(m);
    assert(g_coarse.hit && !g_coarse.hidden && !g_coarse.mask[1]);
    reportCoarseModels(true,0);assert(g_coarse.pending);measureCoarsePrimary(g_coarse,g_coarse.removed);
    assert(logging::log.find("valid=1 reducedFirst=1 fullTests=12 cutTests=12")!=std::string::npos);
    assert(logging::log.find("control=1")!=std::string::npos);
    rect(2,.2f,.8f);g_groundEffectBiasPolygons[2]=1;
    sampleCoarseModels(m);assert(g_coarse.mixed==1 && !g_coarse.hidden);
    g_groundEffectBiasPolygons[2]=0;
    m.m[0]=.99f;sampleCoarseModels(m);assert(g_coarse.sourceHit && !g_coarse.hit);
    g_vdp1GpuTextures[0].opaque=false;sampleCoarseModels(m);
    assert(!g_coarse.hit && !g_coarse.sources && !g_coarse.hidden);
    g_vdp1GpuTextures[0].opaque=true;sampleCoarseModels(m);assert(!g_coarse.hit && g_coarse.hidden);
    g_coarseStaticEpoch+=2; // Rebuilds between samples.
    rect(0,.8f,.9f);sampleCoarseModels(m);assert(!g_coarse.hit && !g_coarse.hidden);
    auto& sub=azel_bridge::published_submissions()[1];
    sub.modelGeneration=7;
    auto& local=azel_bridge::local.vertices;
    local.assign(g_sceneCpuMesh.vertices.begin()+6,g_sceneCpuMesh.vertices.end());
    sampleCoarseModels(m);assert(g_coarse.localBuilds==1 && !g_coarse.boundsErrors);
    sampleCoarseModels(m);assert(g_coarse.localHits==1 && !g_coarse.boundsErrors);
    g_sceneCpuMesh.vertices[6].x=1;
    sampleCoarseModels(m);assert(g_coarse.boundsErrors==1 && !g_coarse.mask[1]);
    sub.modelGeneration+=512;local[0].x=1;
    sampleCoarseModels(m);assert(g_coarse.localBuilds==1 && !g_coarse.boundsErrors);
    rect(1,.1f,.7f);rect(2,.2f,.8f);
    local.assign(g_sceneCpuMesh.vertices.begin()+6,g_sceneCpuMesh.vertices.end());
    g_coarse.mask={0,1,1};g_coarse.hidden=1;g_coarse.removed=8;
    g_coarse.commands={{1,1,0},{2,1,0},{0,0,0}};
    g_coarse.expectedRuns=2;g_coarse.writes={2,3,3};
    logging::log.clear();measureCoarsePipeline(g_coarse);
    assert(logging::log.find("valid=1 reducedFirst=0 errors=0 tests=12,4 runs=2,1")!=std::string::npos);
    g_sceneCpuMesh.gouraud555[0].corner[0][0]=1.f;
    logging::log.clear();measureCoarsePipeline(g_coarse);
    assert(logging::log.find("valid=0 reducedFirst=1 errors=6")!=std::string::npos);
    assert(g_sceneCpuMesh.gouraud555[0].corner[0][0]==1.f);
    g_sceneSubmissionPolygonPrefix=2;sampleCoarseModels(m);assert(!g_coarse.ready);
}
