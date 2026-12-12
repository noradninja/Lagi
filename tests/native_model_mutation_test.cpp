#include "lagi/model_snapshot_cache.h"
#include <cassert>
#include <cstdio>
#include <vector>

// Only test the producer hook and actual snapshot cache. Fixed-point blend
// math and the real Azel/Neptune model adapters have separate validation.
using u8=unsigned char;
using u32=unsigned;
using s32=int;
using fixedPoint=int;
static int morphDragonAccumulator[3]{0,1,0};
static int MTH_Mul(int w,int v){return w*v;}
struct sProcessed3dModel {
    struct Quad { unsigned m8_lightingControl=0x100; std::vector<int> m14_extraData; };
    unsigned m4_numVertices=1;
    bool m_vertexBuffersDirty=false;
    int m0_radius=0;
    std::vector<int> m8_vertices;
    std::vector<Quad> mC_Quads;
};
struct sModelHierarchy {
    sProcessed3dModel* m0_3dModel{};
    sModelHierarchy* m4_subNode{};
    sModelHierarchy* m8_nextNode{};
};
static void morphDragonNormals(std::vector<int>& dst,const std::vector<int>&,
    const std::vector<int>& b,const std::vector<int>&,int){dst=b;}
struct SnapshotData { int radius,vertex,normal; };
using Cache=lagi::ModelSnapshotCache<sProcessed3dModel*,SnapshotData>;
static Cache cache;
static unsigned retireCalls=0;
namespace lagi::azel_bridge {
void retire_native_model(sProcessed3dModel* model) {
    assert(model->m_vertexBuffersDirty);
    // Observe the completed mutation, not the dirty bit set at entry.
    assert(model->m8_vertices[0]==model->m0_radius+1);
    assert(model->mC_Quads[0].m14_extraData[0]==model->m0_radius+2);
    ++retireCalls;
    cache.retire(model);
}
}
#include "production.inc"
static sProcessed3dModel model(int n) {
    sProcessed3dModel out;
    out.m0_radius=n;out.m8_vertices={n+1};out.mC_Quads={{0x100,{n+2}}};
    return out;
}
static Cache::Handle submit(sProcessed3dModel* m,bool canAdapt=true) {
    if(auto prior=cache.find(m))return prior;
    if(!canAdapt)return {};
    return cache.insert(m,{m->m0_radius,m->m8_vertices[0],m->mC_Quads[0].m14_extraData[0]});
}
int main() {
    auto body=model(1),child=model(10),shadow=model(20),unchanged=model(30),empty=model(40);
    empty.m4_numVertices=0;
    auto targetBody=model(100),targetChild=model(110),targetShadow=model(120);
    sModelHierarchy dstChild{&child},dst{&body,&dstChild},dstShadow{&shadow};
    sModelHierarchy srcChild{&targetChild},src{&targetBody,&srcChild},srcShadow{&targetShadow};
    auto oldBody=submit(&body),oldChild=submit(&child),oldShadow=submit(&shadow),staticModel=submit(&unchanged);
    auto oldEmpty=submit(&empty);
    morphDragonProcessNode(&empty,&targetBody,&targetBody,&targetBody);
    assert(retireCalls==0 && cache.find(&empty)==oldEmpty);
    morphDragonTraverseHierarchy(&dst,&src,&src,&src);
    morphDragonTraverseHierarchy(&dstShadow,&srcShadow,&srcShadow,&srcShadow);
    assert(retireCalls==3 && !cache.find(&body) && !cache.find(&child) && !cache.find(&shadow));
    assert(!submit(&body,false)); // never fall back to stale geometry on failure
    auto newBody=submit(&body),newChild=submit(&child),newShadow=submit(&shadow);
    assert(newBody->generation>oldBody->generation && newBody->value.vertex==101 && newBody->value.normal==102);
    assert(newChild->generation>oldChild->generation && newChild->value.vertex==111);
    assert(newShadow->generation>oldShadow->generation && newShadow->value.vertex==121);
    assert(oldBody->value.vertex==2 && oldChild->value.vertex==11 && oldShadow->value.vertex==21);
    assert(submit(&body)==newBody && submit(&unchanged)==staticModel);
    targetBody=model(200);
    morphDragonProcessNode(&body,&targetBody,&targetBody,&targetBody);
    assert(retireCalls==4 && submit(&body)->value.vertex==201 && newBody->value.vertex==101);
    puts("PASS adapted mutation hook: body, child, shadow, prior-frame lifetime, failure and static reuse");
}
