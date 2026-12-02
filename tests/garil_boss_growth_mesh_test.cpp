#include "lagi/garil_boss_growth_mesh.h"
#include <array>
#include <cassert>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
using namespace lagi;
using Vec=std::array<std::int16_t,3>;
struct Mesh {
    struct Extra {Vec m0_normals{};std::array<std::uint16_t,3> m6_colors{};};
    struct Quad {std::array<unsigned,4> indices{};unsigned m8_lightingControl{};std::vector<Extra> m14_extraData;};
    std::int32_t m0_radius{};unsigned m4_numVertices{};
    std::vector<Vec> m8_vertices;std::vector<Quad> mC_Quads;
    bool m_vertexBuffersDirty{};
};
struct Node {Mesh* m0_3dModel{};Node *m4_subNode{},*m8_nextNode{};};
static std::vector<std::uint8_t> load(const std::string& path) {
    std::ifstream f(path,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};
}
struct Bundle {
    std::vector<std::uint8_t> bytes;
    std::vector<std::unique_ptr<Node>> nodes;
    std::vector<std::unique_ptr<Mesh>> meshes;
    unsigned w(unsigned i) const {return unsigned(bytes.at(i))*256+bytes.at(i+1);}
    std::uint32_t l(unsigned i) const {return w(i)*65536u+w(i+2);}
    Vec vec(unsigned i) const {return {bossMorphSigned16(w(i)),bossMorphSigned16(w(i+2)),bossMorphSigned16(w(i+4))};}
    Node* tree(unsigned o) {
        if(!o)return nullptr;
        assert(nodes.size()<128);nodes.emplace_back(new Node);auto* n=nodes.back().get();
        const auto m=l(o);
        if(m) {
            meshes.emplace_back(new Mesh);auto& d=*meshes.back();n->m0_3dModel=&d;
            d.m0_radius=static_cast<std::int32_t>(l(m));d.m4_numVertices=l(m+4);
            for(unsigned i=0;i<d.m4_numVertices;++i)d.m8_vertices.push_back(vec(l(m+8)+6*i));
            for(unsigned q=m+12; l(q)||l(q+4);) {
                Mesh::Quad x;for(unsigned i=0;i<4;++i)x.indices[i]=w(q+2*i);
                x.m8_lightingControl=w(q+8);const auto type=(x.m8_lightingControl>>8)&3u;q+=20;
                for(unsigned i=0;i<(type==0?0u:type==1?1u:4u);++i) {
                    Mesh::Extra e;e.m0_normals=vec(q);q+=6;
                    if(type==2){for(unsigned axis=0;axis<3;++axis)e.m6_colors[axis]=w(q+2*axis);q+=6;}
                    x.m14_extraData.push_back(e);
                }
                if(type==1)q+=2;
                d.mC_Quads.push_back(x);
            }
        }
        n->m4_subNode=tree(l(o+4));n->m8_nextNode=tree(l(o+8));return n;
    }
};
int main(int argc,char** argv) {
    assert(argc==4);const std::string dir=argv[3];
    Bundle common{load(argv[1]),{},{}},main{load(argv[2]),{},{} };
    auto w=[&](unsigned a){return main.w(a-0x06006000);};
    assert(w(0x060135da)==0x005f && w(0x060135dc)==0x006f && w(0x060135e2)==0x201d);
    assert(w(0x0601363c)==0x405f && w(0x0601363e)==0x406f && w(0x06013648)==0x4108 && w(0x0601364c)==0x4129);
    assert(w(0x060136c8)==0x4421 && w(0x060136ca)==0x4421);
    assert(bossMorphPair32(-1,-1,0x8000)==-1 && bossMorphPair16(32767,-32768,0x8001)==1);
    unsigned extraVertices=0,differentIndices=0;
    for(unsigned level=0;level<5;++level) {
        const auto base=load(dir+"/DRAGON"+std::to_string(level)+".MCB");
        Bundle output{base,{},{}},current{base,{},{}},change{load(dir+"/DRAGONC"+std::to_string(level)+".MCB"),{},{} };
        const unsigned row=0x65e8+0x5c*level;
        const auto body=common.w(row+8),shadow=common.w(row+10),cb=common.w(row+0x50),cs=common.w(row+0x52);
        auto* d=output.tree(output.l(body));auto* a=current.tree(current.l(body));auto* b=change.tree(change.l(cb));
        auto* ds=output.tree(output.l(shadow));auto* as=current.tree(current.l(shadow));auto* bs=change.tree(change.l(cs));
        BossGrowthMeshPlan<Mesh> plan;
        assert(prepareBossGrowthMeshPlan(d,a,b,ds,as,bs,plan));
        assert(output.nodes.size()==(level==0||level==3?62u:level==4?66u:64u));
        for(const auto& p:plan) {
            if(p.transition->m4_numVertices>p.dst->m4_numVertices)++extraVertices;
            for(std::size_t i=0;i<p.dst->mC_Quads.size();++i)if(p.dst->mC_Quads[i].indices!=p.transition->mC_Quads[i].indices)++differentIndices;
        }
        unsigned invalidations=0;auto retire=[&](Mesh* p){assert(p->m_vertexBuffersDirty);++invalidations;};
        assert(!applyBossGrowthMeshPlan(plan,-1,retire));assert(!invalidations);
        for(int weight:{0x10000,0x8001,0,0x10000}) {
            assert(applyBossGrowthMeshPlan(plan,weight,retire));
            for(const auto& p:plan)if(p.dst->m4_numVertices) {
                assert(p.dst->m0_radius==bossMorphPair32(p.current->m0_radius,p.transition->m0_radius,weight));
                for(unsigned i=0;i<p.dst->m4_numVertices;++i)for(unsigned axis=0;axis<3;++axis)
                    assert(p.dst->m8_vertices[i][axis]==bossMorphPair16(p.current->m8_vertices[i][axis],p.transition->m8_vertices[i][axis],weight));
                for(std::size_t q=0;q<p.dst->mC_Quads.size();++q) {
                    const auto& x=p.dst->mC_Quads[q];const auto& y=p.current->mC_Quads[q];const auto& z=p.transition->mC_Quads[q];
                    assert(x.indices==y.indices);
                    for(std::size_t i=0;i<x.m14_extraData.size();++i)for(unsigned axis=0;axis<3;++axis)
                        assert(x.m14_extraData[i].m0_normals[axis]==bossMorphPair16(y.m14_extraData[i].m0_normals[axis],z.m14_extraData[i].m0_normals[axis],weight));
                }
            }
        }
        const auto old=invalidations;assert(old>0 && applyBossGrowthMeshPlan(plan,0x10000,retire)&&invalidations==old);
        for(auto& p:plan)if(p.dst->m4_numVertices){auto n=p.dst->m4_numVertices;p.dst->m4_numVertices=n+1;assert(!applyBossGrowthMeshPlan(plan,0,retire)&&invalidations==old);p.dst->m4_numVertices=n;break;}
        BossGrowthMeshPlan<Mesh> invalid;assert(!prepareBossGrowthMeshPlan(a,a,b,ds,as,bs,invalid)&&invalid.empty());
    }
    assert(extraVertices==2 && differentIndices==7);
}
