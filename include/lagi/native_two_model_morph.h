#pragma once
#include <cstdint>

namespace lagi {
// MAIN06013676: accumulate both products before the single XTRCT shift.
inline std::int32_t blendTwoModelLong(std::int32_t a,std::int32_t b,
    std::int32_t wa,std::int32_t wb) {
    const auto bits=static_cast<std::uint64_t>(std::int64_t(a)*wa)+
                    static_cast<std::uint64_t>(std::int64_t(b)*wb);
    const auto result=static_cast<std::uint32_t>(bits>>16);
    return result<=0x7fffffffu?static_cast<std::int32_t>(result):
        -1-static_cast<std::int32_t>(~result);
}
inline std::int16_t modelMorphSignedWord(std::uint32_t value) {
    const auto v=value&0xffffu;
    return static_cast<std::int16_t>(v<=0x7fffu?static_cast<int>(v):static_cast<int>(v)-0x10000);
}
// MAIN06013638: signed MAC.W, SHLL2, SHLR16, store low word.
inline std::int16_t blendTwoModelShort(std::int16_t a,std::int16_t b,
    std::int32_t wa,std::int32_t wb) {
    auto weight=[](std::int32_t v){return modelMorphSignedWord(static_cast<std::uint32_t>(v>>2));};
    const auto sum=static_cast<std::uint32_t>(std::int64_t(a)*weight(wa)+std::int64_t(b)*weight(wb));
    return modelMorphSignedWord((sum<<2)>>16);
}
// MAIN060135C8/06014FF4. Validate the entire topology before mutation.
// No polygon/material interpolation: only radius, vertices and native extras.
template<class Model>
bool validateTwoModelMorph(const Model* d,const Model* a,const Model* b) {
    if(!d || !a || !b)return false;
    if(!d->m4_numVertices)return true;
    if(d==a || d==b || d->m4_numVertices!=a->m4_numVertices || d->m4_numVertices!=b->m4_numVertices ||
       d->m8_vertices.size()!=d->m4_numVertices || a->m8_vertices.size()!=d->m8_vertices.size() ||
       b->m8_vertices.size()!=d->m8_vertices.size() || d->mC_Quads.size()!=a->mC_Quads.size() ||
       d->mC_Quads.size()!=b->mC_Quads.size())return false;
    for(unsigned i=0;i<d->mC_Quads.size();++i) {
        const auto& q=d->mC_Quads[i];const auto& qa=a->mC_Quads[i];const auto& qb=b->mC_Quads[i];
        const auto type=(q.m8_lightingControl>>8)&3;
        const unsigned count=type==1?1:type?4:0;
        if(((qa.m8_lightingControl>>8)&3)!=type || ((qb.m8_lightingControl>>8)&3)!=type ||
           q.m14_extraData.size()!=count || qa.m14_extraData.size()!=count || qb.m14_extraData.size()!=count)return false;
    }
    return true;
}
template<class Model,class Retire>
void blendTwoModelNode(Model* d,const Model* a,const Model* b,std::int32_t wa,std::int32_t wb,Retire& retire) {
    if(!d->m4_numVertices)return;
    retire(d);
    d->m0_radius=blendTwoModelLong(a->m0_radius.asS32(),b->m0_radius.asS32(),wa,wb);
    for(unsigned i=0;i<d->m8_vertices.size();++i)
        for(unsigned axis=0;axis<3;++axis)
            d->m8_vertices[i][axis]=blendTwoModelShort(a->m8_vertices[i][axis],b->m8_vertices[i][axis],wa,wb);
    for(unsigned i=0;i<d->mC_Quads.size();++i) {
        auto& q=d->mC_Quads[i];const auto& qa=a->mC_Quads[i];const auto& qb=b->mC_Quads[i];
        for(unsigned j=0;j<q.m14_extraData.size();++j)
            for(unsigned axis=0;axis<3;++axis) {
                q.m14_extraData[j].m0_normals[axis]=blendTwoModelShort(qa.m14_extraData[j].m0_normals[axis],qb.m14_extraData[j].m0_normals[axis],wa,wb);
                if(((q.m8_lightingControl>>8)&3)==2)
                    q.m14_extraData[j].m6_colors[axis]=static_cast<std::uint16_t>(blendTwoModelShort(
                        modelMorphSignedWord(qa.m14_extraData[j].m6_colors[axis]),modelMorphSignedWord(qb.m14_extraData[j].m6_colors[axis]),wa,wb));
            }
    }
    d->m_vertexBuffersDirty=true;
}
template<class Node>
bool validateTwoModelHierarchy(const Node* d,const Node* a,const Node* b) {
    while(d) {
        if(!a || !b || (d->m0_3dModel && !validateTwoModelMorph(d->m0_3dModel,a->m0_3dModel,b->m0_3dModel)))return false;
        if(d->m4_subNode && !validateTwoModelHierarchy(d->m4_subNode,a->m4_subNode,b->m4_subNode))return false;
        d=d->m8_nextNode;a=a->m8_nextNode;b=b->m8_nextNode;
    }
    return !a && !b;
}
template<class Node,class Retire>
void blendTwoModelHierarchy(Node* d,const Node* a,const Node* b,std::int32_t wa,std::int32_t wb,Retire& retire) {
    while(d) {
        if(d->m0_3dModel)blendTwoModelNode(d->m0_3dModel,a->m0_3dModel,b->m0_3dModel,wa,wb,retire);
        if(d->m4_subNode)blendTwoModelHierarchy(d->m4_subNode,a->m4_subNode,b->m4_subNode,wa,wb,retire);
        d=d->m8_nextNode;a=a->m8_nextNode;b=b->m8_nextNode;
    }
}
}
