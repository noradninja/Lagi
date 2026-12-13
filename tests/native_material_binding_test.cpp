#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <unordered_map>
#include <utility>
#include <vector>
struct sProcessed3dModel {};
namespace azel {
struct SaturnPolygonRecord {
    std::uint16_t cmdCtrl{},cmdPmod{},cmdColr{},cmdSrca{},cmdSize{};
};
}
namespace azel_bridge {
struct LiveVdp1Model { std::vector<azel::SaturnPolygonRecord> polygons; };
}
namespace lagi {
static bool vdp1_half_transparent(unsigned pmod) { return (pmod&7u)==3u; }
}
static std::uint64_t g_nativeTextureGeneration=1;
static unsigned g_profileObjectMaterialResolveUs=0,g_profileObjectMaterialCacheMisses=0;
static unsigned calls=0;
static bool decodeFails=false;
static std::uint64_t sceKernelGetProcessTimeWide() { return 1; }
static std::uint16_t liveTownTextureIndex(const azel::SaturnPolygonRecord& r) {
    ++calls; return decodeFails?0xffffu:r.cmdSrca;
}
#include "production.inc"
int main() {
    sProcessed3dModel identity;
    azel_bridge::LiveVdp1Model model{{{2,0,0x200,10,0x108},{2,0,0x201,11,0x108}}};
    bool ordinary=false;
    auto run=[&](std::uint64_t generation) {
        return resolvedLiveTownMaterialIndices(&identity,generation,model,&ordinary);
    };
    assert((*run(1))[1]==11 && calls==2 && ordinary);
    ++g_nativeTextureGeneration;
    assert((*run(1))[1]==11 && calls==2);
    assert((*run(2))[1]==11 && calls==2); // geometry-only version
    model.polygons[1].cmdSrca=12;
    assert((*run(3))[1]==12 && calls==4); // real descriptor change
    model.polygons[1].cmdCtrl=4;
    assert((*run(4))[1]==12 && calls==6);
    model.polygons[1].cmdPmod=3;
    assert((*run(5))[1]==12 && calls==8 && !ordinary);
    std::swap(model.polygons[0],model.polygons[1]);
    assert((*run(6))[0]==12 && calls==10);
    decodeFails=true;
    assert((*run(7))[0]==12 && calls==10); // exact valid binding, no new decode
    model.polygons[0].cmdSrca=13;
    assert((*run(8))[0]==0xffffu && calls==12);
    assert((*run(8))[0]==0xffffu && calls==12);
    ++g_nativeTextureGeneration; decodeFails=false;
    assert((*run(8))[0]==13 && calls==14); // retry failed binding
    assert((*run(0))[0]==13 && calls==16 && !ordinary);
    assert((*run(0))[0]==13 && calls==18 && !ordinary);
    g_liveTownMaterialCache.clear(); // atlas replacement/rollback boundary
    assert((*run(8))[0]==13 && calls==20);
    std::array<sProcessed3dModel,4096> identities{};
    for(auto& other:identities)
        assert(resolvedLiveTownMaterialIndices(&other,1,model)->size()==2);
    assert(g_liveTownMaterialCache.size()<=4096);
    puts("PASS material identity, content epochs, ordered descriptor changes, failed decode retry, unversioned and bounded cache");
}
