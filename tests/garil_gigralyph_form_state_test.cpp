#include "lagi/garil_gigralyph_form_targets.h"
#include "lagi/native_two_model_morph.h"
#include "lagi/native_formation_motion.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <memory>
#include <vector>
using u32=std::uint32_t;using s32=std::int32_t;
static std::vector<unsigned char> prg;
struct File{u32 getSaturnPtr(u32 a){return a;}}file;static auto* g_BTL_A5_2=&file;
static u32 readSaturnU32(u32 a){auto i=a-0x6054000;return u32(prg.at(i))*0x1000000+u32(prg.at(i+1))*65536+u32(prg.at(i+2))*256+prg.at(i+3);}
static s32 readSaturnS32(u32 a){return lagi::formationSignedBits(readSaturnU32(a));}
struct FP{s32 value{};s32 asS32()const{return value;}FP& operator=(s32 v){value=v;return *this;}};
struct s_hotpointDefinition{unsigned m4_count{};std::vector<int> m0;};
struct sHotpointBundle{u32 table;std::vector<s_hotpointDefinition> bones;explicit sHotpointBundle(u32 a):table(a){}std::vector<s_hotpointDefinition>* getData(unsigned n){for(unsigned i=0;i<n;++i){unsigned count=readSaturnU32(table+8*i+4);bones.push_back({count,std::vector<int>(count)});}return &bones;}};
struct Model{unsigned m12_numBones{};std::vector<s_hotpointDefinition>* m40{};std::vector<std::vector<int>> m44_hotpointData;};
struct Target{u32 m50_flags=0xdead;unsigned radius=123,hitValue=29;};
struct Group{bool retired{};unsigned registered{};lagi::GigralyphInitialTargetGroup data;std::array<Target,6> records;};
struct s_battleEngine{unsigned m22C_dragonCurrentQuadrant{};std::array<s32,4> m364_perQuadrantDragonAltitude{},m45C_perQuadrantDragonSpeed{};std::array<FP,3> m1A0_battleAutoScrollDelta{},m104_dragonPosition{};};
struct Actor{std::array<Model,5> models;std::array<Group,4> groups;std::array<std::unique_ptr<sHotpointBundle>,4> formHotpoints;
 unsigned modelForm=1,modelVariant=2;s32 morphWeight=0x10000;
 #include "../src/integration/lagi_gigralyph_form_state.inc"
};
int main(int argc,char** argv){
 assert(argc==2);std::ifstream f(argv[1],std::ios::binary);prg.assign(std::istreambuf_iterator<char>(f),{});
 lagi::GigralyphFormTargets initial;assert(lagi::readGigralyphFormTargets(1,readSaturnU32,initial));Actor a;constexpr unsigned counts[]={1,2,2,6};
 std::array<Target*,4> addresses{};
 for(unsigned g=0;g<4;++g){a.groups[g].data=initial.groups[g];a.groups[g].registered=initial.groups[g].count;addresses[g]=a.groups[g].records.data();auto& m=a.models[g+1];m.m12_numBones=counts[g];m.m44_hotpointData.resize(counts[g]);for(unsigned p=0;p<a.groups[g].registered;++p){const auto& t=initial.groups[g].entries[p];m.m44_hotpointData[t.bone].resize(t.point+1);}}
 for(unsigned form=1;form<=4;++form){lagi::GigralyphFormTargets data;assert(lagi::readGigralyphFormTargets(form,readSaturnU32,data));assert(a.replaceFormHotpoints(form));
  for(unsigned g=0;g<4;++g){assert(a.groups[g].records.data()==addresses[g]);assert(a.models[g+1].m40==&a.formHotpoints[g]->bones);for(unsigned p=0;p<a.groups[g].registered;++p){assert(a.groups[g].records[p].m50_flags==data.groups[g].entries[p].flags&&a.groups[g].records[p].radius==123&&a.groups[g].records[p].hitValue==29);}}
 }
 auto* before=a.models[1].m40;a.groups[3].retired=true;assert(!a.replaceFormHotpoints(2)&&a.models[1].m40==before);a.groups[3].retired=false;
 s_battleEngine engine;constexpr u32 altitude[]={0,0x60afddc,0x60afdfc,0x60afe0c,0x60afe1c};
 for(unsigned form=1;form<=4;++form){assert(a.setFormDragonAltitudes(engine,form));for(unsigned q=0;q<4;++q)assert(engine.m364_perQuadrantDragonAltitude[q]==readSaturnS32(altitude[form]+4*q));
  for(unsigned variant=1;variant<=4;++variant)for(unsigned q=0;q<4;++q){a.modelForm=form;a.modelVariant=variant;engine.m22C_dragonCurrentQuadrant=q;
   for(auto weight:{0,0x5555,0x10000}){a.morphWeight=weight;assert(a.updateFormBattleMotion(engine));auto reference=[&](u32 first,u32 last){s32 start=readSaturnS32(first),end=readSaturnS32(last);return lagi::formationSubtract(end,lagi::blendTwoModelLong(lagi::formationSubtract(end,start),0,weight,0));};
    assert(engine.m1A0_battleAutoScrollDelta[2].asS32()==reference(0x60b08f4+4*form,0x60b08f4+4*variant));assert(engine.m104_dragonPosition[1].asS32()==reference(altitude[form]+4*q,altitude[variant]+4*q));for(unsigned s=0;s<4;++s)assert(engine.m45C_perQuadrantDragonSpeed[s]==reference(0x60b08a4+16*form+4*s,0x60b08a4+16*variant+4*s));
   }
  }
 }
 assert(!a.setFormDragonAltitudes(engine,0)&&!a.replaceFormHotpoints(0));
}
