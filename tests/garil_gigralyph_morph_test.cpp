#include "lagi/native_two_model_morph.h"
#include <array>
#include <cassert>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <vector>
using I=std::int32_t;using U=std::uint32_t;using S=std::int16_t;
struct FP {I value{};I asS32()const{return value;}FP& operator=(I v){value=v;return *this;}};
struct Extra {std::array<S,3> m0_normals{};std::array<std::uint16_t,3> m6_colors{};};
struct Quad {unsigned m8_lightingControl{};std::vector<Extra> m14_extraData;};
struct Model {FP m0_radius;unsigned m4_numVertices{};std::vector<std::array<S,3>> m8_vertices;std::vector<Quad> mC_Quads;bool m_vertexBuffersDirty{};};
struct Node {Model* m0_3dModel{};Node* m4_subNode{};Node* m8_nextNode{};};
static std::vector<unsigned char> mcb,prg;
static U word(const std::vector<unsigned char>& b,U i){return U(b.at(i))*256+b.at(i+1);}
static U lng(const std::vector<unsigned char>& b,U i){return word(b,i)*65536+word(b,i+2);}
static std::map<U,std::unique_ptr<Model>> meshes;
static std::vector<std::unique_ptr<Node>> nodes;
static Model* model(U off){
 if(meshes.count(off))return meshes[off].get();auto ptr=std::make_unique<Model>();auto& m=*ptr;
 m.m0_radius=static_cast<I>(lng(mcb,off));m.m4_numVertices=lng(mcb,off+4);
 U vertices=lng(mcb,off+8);for(unsigned i=0;i<m.m4_numVertices;++i){std::array<S,3> v{};for(unsigned j=0;j<3;++j)v[j]=lagi::modelMorphSignedWord(word(mcb,vertices+6*i+2*j));m.m8_vertices.push_back(v);}
 U q=off+12;unsigned guard=0;
 while(lng(mcb,q)||lng(mcb,q+4)) {
  assert(++guard<10000);Quad quad;quad.m8_lightingControl=word(mcb,q+8);q+=20;
  unsigned type=(quad.m8_lightingControl>>8)&3,count=type==1?1:type?4:0;
  for(unsigned i=0;i<count;++i){Extra e;for(auto& n:e.m0_normals){n=lagi::modelMorphSignedWord(word(mcb,q));q+=2;}if(type==2)for(auto& c:e.m6_colors){c=static_cast<std::uint16_t>(word(mcb,q));q+=2;}quad.m14_extraData.push_back(e);}
  if(type==1)q+=2;m.mC_Quads.push_back(quad);
 }
 auto* result=ptr.get();meshes.emplace(off,std::move(ptr));return result;
}
static Node* hierarchy(U off){
 if(!off)return nullptr;auto ptr=std::make_unique<Node>();auto* n=ptr.get();nodes.push_back(std::move(ptr));
 auto mesh=lng(mcb,off);if(mesh)n->m0_3dModel=model(mesh);
 n->m4_subNode=hierarchy(lng(mcb,off+4));n->m8_nextNode=hierarchy(lng(mcb,off+8));return n;
}
static unsigned meshCount(Node* n){return n?(n->m0_3dModel?1u:0u)+meshCount(n->m4_subNode)+meshCount(n->m8_nextNode):0;}
static void compare(Node* d,Node* a){
 assert(bool(d)==bool(a));if(!d)return;
 if(d->m0_3dModel){assert(d->m0_3dModel->m8_vertices==a->m0_3dModel->m8_vertices);assert(d->m0_3dModel->m0_radius.asS32()==a->m0_3dModel->m0_radius.asS32());assert(d->m0_3dModel->m_vertexBuffersDirty);}
 compare(d->m4_subNode,a->m4_subNode);compare(d->m8_nextNode,a->m8_nextNode);
}
int main(int argc,char** argv){
 assert(argc==3);auto load=[](const char* p){std::ifstream f(p,std::ios::binary);return std::vector<unsigned char>((std::istreambuf_iterator<char>(f)),{});};prg=load(argv[1]);mcb=load(argv[2]);
 assert(lagi::blendTwoModelLong(1,1,0x8000,0x8000)==1); // Single shift, unlike two rounded products.
 assert(lagi::blendTwoModelLong(-1,0,0x8000,0x8000)==-1);
 assert(lagi::blendTwoModelShort(-32768,32767,0x8000,0x8000)==-1);
 assert(lagi::blendTwoModelShort(-32768,32767,0x10000,0)==-32768);
 unsigned retired=0;auto retire=[&](Model*){++retired;};
 for(unsigned group=0;group<4;++group){
  U table=lng(prg,0x60af8b8+4*group-0x6054000)-0x6054000;
  auto* d=hierarchy(lng(mcb,word(prg,table)));
  for(unsigned form=1;form<=4;++form)for(unsigned variant=1;variant<=4;++variant){
   auto* a=hierarchy(lng(mcb,word(prg,table+2*form)));auto* b=hierarchy(lng(mcb,word(prg,table+2*variant)));
   assert(lagi::validateTwoModelHierarchy(d,a,b));
   retired=0;lagi::blendTwoModelHierarchy(d,a,b,0x10000,0,retire);assert(retired==meshCount(d));compare(d,a);
   retired=0;lagi::blendTwoModelHierarchy(d,a,b,0,0x10000,retire);assert(retired==meshCount(d));compare(d,b);
   lagi::blendTwoModelHierarchy(d,a,b,0x5555,0xaaab,retire);
  }
 }
 // Reject an alias before mutation; topology mismatch is not a partial morph.
 Model a;a.m4_numVertices=1;a.m8_vertices.resize(1);Model b=a,d=a;
 assert(!lagi::validateTwoModelMorph(&a,&a,&b));b.m4_numVertices=2;assert(!lagi::validateTwoModelMorph(&d,&a,&b));
}
