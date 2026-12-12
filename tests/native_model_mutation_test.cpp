#include "lagi/model_snapshot_cache.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <vector>

// Exercise the actual adapted integer blend, node and traversal code with
// portable stand-ins for native model storage and fixed-point radius math.
using u8=unsigned char;
using u16=std::uint16_t;
using s16=std::int16_t;
using u32=unsigned;
using s32=int;
using fixedPoint=int;
using sVec3_S16_12_4=std::array<s16,3>;
static int morphDragonAccumulator[3]{0,1,0};
static s16 morphDragonWeightS16[3]{0,16384,0};
static int MTH_Mul(int w,int v){return w*v;}
struct sProcessed3dModel {
    struct sQuadExtra { sVec3_S16_12_4 m0_normals{}; std::array<u16,3> m6_colors{}; };
    struct Quad { unsigned m8_lightingControl=0x300; std::vector<sQuadExtra> m14_extraData; };
    unsigned m4_numVertices=1;
    bool m_vertexBuffersDirty=false;
    int m0_radius=0;
    std::vector<sVec3_S16_12_4> m8_vertices;
    std::vector<Quad> mC_Quads;
};
struct sModelHierarchy {
    sProcessed3dModel* m0_3dModel{};
    sModelHierarchy* m4_subNode{};
    sModelHierarchy* m8_nextNode{};
};
struct SnapshotData { int radius,vertex,normal,color; };
using Cache=lagi::ModelSnapshotCache<sProcessed3dModel*,SnapshotData>;
static Cache cache;
static unsigned retireCalls=0;
static sProcessed3dModel* expectedModel=nullptr;
static SnapshotData expectedValues{};
namespace lagi::azel_bridge {
void retire_native_model(sProcessed3dModel* model) {
    assert(model->m_vertexBuffersDirty);
    if(model==expectedModel) {
        assert(model->m0_radius==expectedValues.radius);
        assert(model->m8_vertices[0][0]==expectedValues.vertex);
        assert(model->mC_Quads[0].m14_extraData[0].m0_normals[0]==expectedValues.normal);
        assert(model->mC_Quads[0].m14_extraData[0].m6_colors[0]==expectedValues.color);
    }
    ++retireCalls;
    cache.retire(model);
}
}
#include "production.inc"
static sProcessed3dModel model(int n) {
    sProcessed3dModel out;
    out.m0_radius=n;out.m8_vertices={{{s16(n+1),s16(n+2),s16(n+3)}}};
    sProcessed3dModel::sQuadExtra extra{{s16(n+2),s16(n+3),s16(n+4)},{}};
    out.mC_Quads={{0x300,std::vector<sProcessed3dModel::sQuadExtra>(4,extra)}};
    return out;
}
static Cache::Handle submit(sProcessed3dModel* m,bool canAdapt=true) {
    if(auto prior=cache.find(m))return prior;
    if(!canAdapt)return {};
    return cache.insert(m,{m->m0_radius,m->m8_vertices[0][0],m->mC_Quads[0].m14_extraData[0].m0_normals[0],m->mC_Quads[0].m14_extraData[0].m6_colors[0]});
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
    expectedModel=&body;expectedValues={100,101,102,0};
    morphDragonTraverseHierarchy(&dst,&src,&src,&src);
    morphDragonTraverseHierarchy(&dstShadow,&srcShadow,&srcShadow,&srcShadow);
    assert(retireCalls==3 && !cache.find(&body) && !cache.find(&child) && !cache.find(&shadow));
    assert(!submit(&body,false));
    auto newBody=submit(&body),newChild=submit(&child),newShadow=submit(&shadow);
    assert(newBody->generation>oldBody->generation && newBody->value.vertex==101 && newBody->value.normal==102);
    assert(newChild->generation>oldChild->generation && newChild->value.vertex==111);
    assert(newShadow->generation>oldShadow->generation && newShadow->value.vertex==121);
    assert(oldBody->value.vertex==2 && oldChild->value.vertex==11 && oldShadow->value.vertex==21);
    // Identical stationary-cursor writes must not regenerate a snapshot.
    morphDragonTraverseHierarchy(&dst,&src,&src,&src);
    morphDragonTraverseHierarchy(&dstShadow,&srcShadow,&srcShadow,&srcShadow);
    assert(retireCalls==3 && submit(&body)==newBody && submit(&child)==newChild && submit(&shadow)==newShadow);
    assert(submit(&unchanged)==staticModel);
    // Normal-only, vertex-only, then radius-only changes at same address.
    targetBody.mC_Quads[0].m14_extraData[0].m0_normals[0]=222;
    expectedValues={100,101,222,0};
    morphDragonProcessNode(&body,&targetBody,&targetBody,&targetBody);
    auto normal=submit(&body);
    assert(retireCalls==4 && normal->value.normal==222 && newBody->value.normal==102);
    targetBody.m8_vertices[0][0]=333;expectedValues.vertex=333;
    morphDragonProcessNode(&body,&targetBody,&targetBody,&targetBody);
    auto vertex=submit(&body);
    assert(retireCalls==5 && vertex->value.vertex==333 && normal->value.vertex==101);
    targetBody.m0_radius=444;expectedValues.radius=444;
    morphDragonProcessNode(&body,&targetBody,&targetBody,&targetBody);
    assert(retireCalls==6 && submit(&body)->value.radius==444 && vertex->value.radius==100);
    puts("PASS native mutation hook: body, child, shadow, idle reuse, normal/vertex/radius changes and snapshot lifetime");
}
