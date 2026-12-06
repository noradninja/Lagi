#include "canonical_dragon_bundle_test_types.h"
#include "lagi/native_e021_bundle_cache.h"
#include <cstdlib>
#include <cstring>
static void initialize(u8* b){
    std::memset(b,0,256);
    auto put=[&](unsigned o,unsigned v){for(unsigned i=0;i<4;++i)b[o+i]=u8(v>>(24-i*8));};
    put(4,128);put(8,132);put(12,136);put(16,140);put(20,64);put(24,80);
    put(64,144);put(68,96);put(72,0);put(80,148);put(96,152);
}
static void populate(s_fileBundle* b){
    assert(b->get3DModel(4)->patch==0x2400);assert(b->get3DModel(4)==b->getCollisionModel(4));
    assert(b->getCollisionModel(8)->patch==0);assert(b->getAnimation(12));assert(b->getStaticPose(16,2));
    assert(b->getModelHierarchy(20)->m4_subNode);assert(b->getModelHierarchy(24));
    assert(!b->getAnimation(28)&&!b->get3DModel(28)&&!b->getModelHierarchy(28)&&!b->getStaticPose(28,2));
    assert(b->getAnimation(12)==b->getAnimation(12));
}
int main(){
    using namespace lagi;
    assert(!registerE021DecodedBundle(nullptr,true)&&!retireE021DecodedBundle(nullptr,false));
    for(unsigned i=0;i<256;++i){
        auto* raw=static_cast<u8*>(std::malloc(256));assert(raw);initialize(raw);
        auto* actor=new s_fileBundle(raw);actor->setPatchFilePointers(0x2400);
        auto* data=new u8[256];initialize(data);auto* npc=new s_fileBundle(data);npc->setPatchFilePointers(0x2400);
        assert(registerE021DecodedBundle(actor,false)&&registerE021DecodedBundle(npc,true));
        assert(!registerE021DecodedBundle(actor,true)&&!retireE021DecodedBundle(actor,true)&&!retireE021DecodedBundle(npc,false));
        populate(actor);populate(npc);assert(models==10&&nodes==6&&poses==2&&animations==2);
        assert(retireE021DecodedBundle(actor,false)&&!retireE021DecodedBundle(actor,false));
        assert(actor->getRawBuffer()==raw&&READ_BE_U32(raw+4)==128);std::free(raw);delete actor;
        assert(models==5&&nodes==3&&poses==1&&animations==1);populate(npc);
        assert(retireE021DecodedBundle(npc,true)&&!models&&!nodes&&!poses&&!animations&&e021DecodedBundles.empty());
        assert(retired==(i+1)*10);
    }
}
