// Exercise the production replay coordinator with a tiny physical scene.
// The host loop substitutes fixed RGB555 for the Vita final shade stage.
#include <algorithm>
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <optional>
#include <string>
#include "lagi/native_indexed_lighting.h"
#include "lagi/native_frame_corner_cache.h"

namespace azel { struct SaturnGouraud555Quad {short corner[4][3]{};}; }
struct Vertex {float x=0,y=0,z=0;};
struct Record {unsigned lightingControl=256,lightingCount=1;};
struct Mesh {
    std::vector<Record> polygonRecords{8};
    std::vector<Vertex> vertices{48};
    std::vector<azel::SaturnGouraud555Quad> gouraud555{8};
} g_sceneCpuMesh;
struct Light {
    std::int32_t additionalPointParams[5]{},additionalPointView[12]{},modelBasis[9]{};
    lagi::AdditionalModelLight additionalLight{};
};
struct Prep {bool visible=true;};
std::vector<Light> g_liveTownLightStates(2);
std::vector<unsigned> g_liveTownPolygonLightIndices{0,0,0,0,1,0,1,1};
std::vector<Prep> g_liveTownGouraudPrep(8);
bool g_liveTownGouraudPrepValid=true;
auto g_liveTownGouraudPrepVertices=g_sceneCpuMesh.vertices.data();
std::size_t g_liveTownGouraudPrepPolygonCount=8;
std::optional<std::size_t> g_sceneSubmissionPolygonPrefix=1;
unsigned g_sceneGameMode=2,g_profilePrimaryCornerTests=28,g_profilePrimaryCornerReuses=26;
struct SceneSubmissionRange {unsigned first,count,azelOrder;};
std::vector<SceneSubmissionRange> g_sceneSubmissionRanges{{6,2,0},{4,2,1},{1,3,2}};
namespace azel_bridge {
struct Model {
    std::vector<int> polygons;
    std::vector<Vertex> vertices;
    std::vector<std::uint16_t> positionSources;
} model;
struct Resource {Model* model;};
struct Submission {int modelGeneration=1,adaptedModelIndex=0;};
std::vector<Submission> subs(3);
const auto& published_submissions(){return subs;}
Resource published_geometry_resource(unsigned,unsigned){return {&model};}
unsigned published_frame_number(){return 120;}
}
namespace logging {
std::string line;
void writef(const char* fmt,...) {
    char buf[1024];va_list ap;va_start(ap,fmt);
    int n=vsnprintf(buf,sizeof(buf),fmt,ap);va_end(ap);
    assert(n>0 && n<sizeof(buf));line=buf;
}
}
unsigned sceKernelGetProcessTimeWide(){static unsigned tick=0;return ++tick;}
#include "../src/platform/vita/neptune_indexed_lighting.inc"
struct TownLightingMetrics {unsigned tests=0,hits=0;};
bool corrupt=false;
template<bool replay>
void traverseTownLighting(azel::SaturnGouraud555Quad* colors,const std::uint8_t* omit,
    TownLightingMetrics& m) {
    static lagi::NativeFrameCornerCache cache;
    cache.beginFrame(2);
    auto& a=g_indexedLighting;
    for(unsigned p=0;p<8;++p)if(g_liveTownGouraudPrep[p].visible && !omit[p]){
        colors[p]={};
        unsigned slot=g_liveTownPolygonLightIndices[p];
        const auto& l=g_liveTownLightStates[slot];
        for(unsigned c=0;c<4;++c) {
            ++m.tests;
            float pos[3]={};
            lagi::AdditionalModelLight light{};
            bool accepted=false,reused=false;
            if(!a.lookup(p,c,slot,pos,light,accepted,reused))
                accepted=cache.evaluate(slot,pos,l.additionalPointParams,l.additionalPointView,
                    l.modelBasis,l.additionalLight.color,light);
            if(corrupt && p==2 && c==0 && a.mode==a.Batch){
                light.active=!light.active;
                colors[p].corner[0][0]=1;
            }
            if(a.verify)a.observe(p,c,light,accepted);
        }
    }
    m.hits=cache.hits;
}
#include "../src/platform/vita/neptune_lighting_audit.inc"
int main(){
    using namespace azel_bridge;
    g_liveTownGouraudPrep[1].visible=false;
    model.polygons.resize(3);model.vertices.resize(18);model.positionSources.resize(18);
    subs[0].modelGeneration=0;
    auto expect=[](const char* token){assert(logging::line.find(token)!=std::string::npos);};
    for(unsigned i=0;i<5;++i){
        measureIndexedLighting();
        expect(i==4?"valid=1 control=1":"valid=1 control=0");
        expect("indexed=8 unique=1 groups=1 fallback=20");
        expect("directNetUs=0 batchNetUs=0");
    }
    corrupt=true;
    measureIndexedLighting();expect("valid=0");expect("pointErrors=1 colorErrors=3");
    corrupt=false;
    model.positionSources[6]=7;
    measureIndexedLighting();expect("valid=0");
    g_liveTownPolygonLightIndices[4]=2;
    measureIndexedLighting();expect("reason=slot");
    g_liveTownGouraudPrepValid=false;
    measureIndexedLighting();expect("reason=layout");
    std::puts("Lighting replay PASS");
}
