#pragma once
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace lagi {
// 060135C8/06013638: one MAC.L or MAC.W sum, then extract. Do not
// separately truncate products; MAC.W truncates both weights to 2.14 first.
constexpr std::int64_t bossMorphFloorShift(std::int64_t value,unsigned bits) {
    const std::int64_t divisor=std::int64_t(1)<<bits;
    return value/divisor-(value<0 && value%divisor!=0?1:0);
}
constexpr std::int32_t bossMorphPair32(std::int32_t a,std::int32_t b,std::int32_t weight) {
    return static_cast<std::int32_t>(bossMorphFloorShift(std::int64_t(a)*weight+
        std::int64_t(b)*(0x10000-weight),16));
}
constexpr std::int16_t bossMorphPair16(std::int16_t a,std::int16_t b,std::int32_t weight) {
    return static_cast<std::int16_t>(bossMorphFloorShift(std::int64_t(a)*(weight/4)+
        std::int64_t(b)*((0x10000-weight)/4),14));
}
constexpr std::int16_t bossMorphSigned16(std::uint16_t bits) {
    return static_cast<std::int16_t>(bits<0x8000u?int(bits):int(bits)-0x10000);
}

template<class Model> struct BossGrowthMeshPair {
    Model* dst{};const Model* current{};const Model* transition{};
};
template<class Model> using BossGrowthMeshPlan=std::vector<BossGrowthMeshPair<Model>>;

// 06014FF4 follows the destination hierarchy. 060135C8 uses destination
// vertex count and polygon stream; source index values are not copied.
// DRAGONC0 has two nodes with extra vertices. Require capacity, not equal
// vertex counts, and preserve all destination topology/command addresses.
template<class Model> bool validBossGrowthMesh(const Model& d,const Model& a,const Model& b) {
    if(!d.m4_numVertices)return true;
    const auto n=d.m4_numVertices;
    if(d.m8_vertices.size()!=n || a.m8_vertices.size()<n || b.m8_vertices.size()<n ||
        a.m4_numVertices<n || b.m4_numVertices<n || d.mC_Quads.size()!=a.mC_Quads.size() ||
        d.mC_Quads.size()!=b.mC_Quads.size())return false;
    for(std::size_t q=0;q<d.mC_Quads.size();++q) {
        const auto& x=d.mC_Quads[q];const auto& y=a.mC_Quads[q];const auto& z=b.mC_Quads[q];
        const auto type=(x.m8_lightingControl>>8)&3u;
        const unsigned extras=type==0?0:type==1?1:4;
        if(((y.m8_lightingControl>>8)&3u)!=type || ((z.m8_lightingControl>>8)&3u)!=type ||
            x.m14_extraData.size()!=extras || y.m14_extraData.size()!=extras || z.m14_extraData.size()!=extras)return false;
    }
    return true;
}

template<class Node,class Model> bool collectBossGrowthMeshes(Node* dst,const Node* a,const Node* b,
    BossGrowthMeshPlan<Model>& plan,unsigned& budget) {
    while(dst || a || b) {
        if(!dst || !a || !b || !budget)return false;
        --budget;
        auto* d=dst->m0_3dModel;const auto* x=a->m0_3dModel;const auto* y=b->m0_3dModel;
        if(bool(d)!=bool(x) || bool(d)!=bool(y))return false;
        if(d) {
            if(d==x || d==y || !validBossGrowthMesh(*d,*x,*y))return false;
            // Reject cross-node aliasing before writing anything. Both
            // immutable source hierarchies must remain independent of dst.
            for(const auto& p:plan)if(d==p.dst || d==p.current || d==p.transition ||
                x==p.dst || y==p.dst)return false;
            plan.push_back({d,x,y});
        }
        if(!collectBossGrowthMeshes(dst->m4_subNode,a->m4_subNode,b->m4_subNode,plan,budget))return false;
        dst=dst->m8_nextNode;a=a->m8_nextNode;b=b->m8_nextNode;
    }
    return true;
}

template<class Node,class Model> bool prepareBossGrowthMeshPlan(Node* body,const Node* currentBody,const Node* transitionBody,
    Node* shadow,const Node* currentShadow,const Node* transitionShadow,BossGrowthMeshPlan<Model>& out) {
    if(!out.empty() || !body || !shadow)return false;
    BossGrowthMeshPlan<Model> prepared;
    unsigned budget=256; // actual original body+shadow have at most 66 nodes
    if(!collectBossGrowthMeshes(body,currentBody,transitionBody,prepared,budget) ||
        !collectBossGrowthMeshes(shadow,currentShadow,transitionShadow,prepared,budget) || prepared.empty())return false;
    out=std::move(prepared);return true;
}

// Geometry only. The owning adapter must retain every bundle until plan
// retirement. The same native model cache retirement service used by the
// existing two-pose morph publishes new immutable Neptune snapshots.
template<class Model,class Retire> bool applyBossGrowthMeshPlan(const BossGrowthMeshPlan<Model>& plan,
    std::int32_t weight,Retire retire) {
    if(plan.empty() || weight<0 || weight>0x10000)return false;
    // Model sizes are immutable throughout a pulse. Revalidate before any
    // mutation so an unexpected host model edit cannot partially morph it.
    for(const auto& p:plan)if(!p.dst || !p.current || !p.transition ||
        !validBossGrowthMesh(*p.dst,*p.current,*p.transition))return false;
    for(const auto& p:plan) {
        auto& d=*p.dst;const auto& a=*p.current;const auto& b=*p.transition;
        if(!d.m4_numVertices)continue;
        bool changed=false;
        auto assign=[&](auto& target,auto value){if(target!=value){target=value;changed=true;}};
        assign(d.m0_radius,bossMorphPair32(a.m0_radius,b.m0_radius,weight));
        for(std::size_t i=0;i<d.m8_vertices.size();++i)for(unsigned axis=0;axis<3;++axis)
            assign(d.m8_vertices[i][axis],bossMorphPair16(a.m8_vertices[i][axis],b.m8_vertices[i][axis],weight));
        for(std::size_t q=0;q<d.mC_Quads.size();++q) {
            auto& x=d.mC_Quads[q];const auto& y=a.mC_Quads[q];const auto& z=b.mC_Quads[q];
            const auto type=(x.m8_lightingControl>>8)&3u;
            for(std::size_t i=0;i<x.m14_extraData.size();++i)for(unsigned axis=0;axis<3;++axis) {
                assign(x.m14_extraData[i].m0_normals[axis],bossMorphPair16(y.m14_extraData[i].m0_normals[axis],z.m14_extraData[i].m0_normals[axis],weight));
                if(type==2)assign(x.m14_extraData[i].m6_colors[axis],static_cast<std::uint16_t>(bossMorphPair16(
                    bossMorphSigned16(y.m14_extraData[i].m6_colors[axis]),bossMorphSigned16(z.m14_extraData[i].m6_colors[axis]),weight)));
            }
        }
        if(changed){d.m_vertexBuffersDirty=true;retire(&d);}
    }
    return true;
}
}

struct s_fileBundle;
struct sProcessed3dModel;
// Native source binding: output must be a separately owned temporary bundle.
bool lagiPrepareBossGrowthMeshes(s_fileBundle* output,s_fileBundle* current,s_fileBundle* transition,
    unsigned currentLevel,lagi::BossGrowthMeshPlan<sProcessed3dModel>& plan);
bool lagiApplyBossGrowthMeshes(const lagi::BossGrowthMeshPlan<sProcessed3dModel>& plan,std::int32_t weight);
