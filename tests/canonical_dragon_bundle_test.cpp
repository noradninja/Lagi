#include "canonical_dragon_bundle_test_types.h"
#include "fileBundle.h"
#include "lagi/native_canonical_dragon_bundle.h"
#include <vector>
using Owner=lagi::NativeCanonicalDragonBundle;
static std::vector<u8> raw(){
    std::vector<u8> b(256);
    auto put=[&](unsigned o,unsigned v){for(unsigned i=0;i<4;++i)b[o+i]=u8(v>>(24-i*8));};
    put(4,128);put(8,132);put(12,136);put(16,140);put(20,64);put(24,80);
    put(64,144);put(68,96);put(72,0);put(80,148);put(96,152);
    return b;
}
static void populate(s_fileBundle* b){
    assert(b->get3DModel(4)->patch==0x2400);assert(b->get3DModel(4)==b->getCollisionModel(4));
    assert(b->getCollisionModel(8)->patch==0);assert(b->getAnimation(12));assert(b->getStaticPose(16,2));
    assert(b->getModelHierarchy(20)->m4_subNode);assert(b->getModelHierarchy(24));
    assert(!b->getAnimation(28)&&!b->get3DModel(28)&&!b->getModelHierarchy(28)&&!b->getStaticPose(28,2));
    assert(b->getAnimation(12)==b->getAnimation(12));
}
int main(){
    const auto bytes=raw();
    for(unsigned i=0;i<256;++i){
        const unsigned previous=retired;
        Owner first,second;assert(first.prepare(bytes,0x2400));assert(!first.prepare(bytes,0x2400));
        assert(first.get()->getRawBuffer()!=bytes.data());populate(first.get());
        assert(second.prepare(bytes,0x2400));populate(second.get());
        assert(models==10&&nodes==6&&poses==2&&animations==2);
        // The first owner is not the head of the registration list.
        first.reset();first.reset();assert(!first.get()&&models==5&&nodes==3&&poses==1&&animations==1);
        assert(retired==previous+5);populate(second.get());
        // Unregistered cache entries must retain the existing lifetime contract.
        auto copy=bytes;s_fileBundle ordinary(copy.data());auto* model=ordinary.get3DModel(4);
        second.reset();assert(models==1&&!nodes&&!poses&&!animations&&retired==previous+10);
        assert(!model->retiredFlag);lagi::azel_bridge::retire_native_model(model);delete model;
        assert(!models);assert(first.prepare(bytes,0x2400));populate(first.get());
    }
    assert(!models&&!nodes&&!poses&&!animations&&retired==256*16);
}
