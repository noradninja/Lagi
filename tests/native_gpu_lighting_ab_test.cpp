#include <algorithm>
#include <cassert>
#include <cstdio>
#include <random>
#include "lagi/native_gpu_lighting_ab.h"
using namespace lagi::gpu_light;
struct Source {std::int16_t normal[3];bool hasColor;std::uint16_t color[3];};
struct State {
    int additionalPointView[12]{65536,0,0,0,0,65536,0,0,0,0,65536,0};
    int additionalPointParams[5]{};
};
template<unsigned N> void checkDelta(){
    std::mt19937 random(614);
    DeltaCache<N> cache;
    Source src{};
    std::int16_t row[3]{};
    unsigned hits=0,misses=0;
    State states[3]{};
    Corner c{},ref{};
    float world[17][3];
    for(auto& v:world)for(auto& x:v)x=float(int(random()%4000)-2000)/256.f;
    for(unsigned frame=0;frame<128;++frame){
        cache.begin();
        for(auto& l:states){
            for(auto& v:l.additionalPointView)v=int(random()%131073)-65536;
            for(auto& v:l.additionalPointParams)v=int(random()%1048576)-524288;
        }
        for(unsigned n=0;n<1024;++n){
            const unsigned slot=(n/8)%3;
            const auto& l=states[slot];
            const auto* xyz=world[(n/2)%17];
            src.hasColor=n%4!=0;
            for(int k=0;k<3;++k){
                src.normal[k]=std::int16_t(random());
                src.color[k]=std::uint16_t(random());
                row[k]=std::int16_t(random());
            }
            assert(cache.prepare(c,slot,l,src,n%2+1,row,xyz));
            assert(prepareCorner(ref,l,src,n%2+1,row,xyz));
            assert(!std::memcmp(&c,&ref,sizeof(c)));
        }
        hits+=cache.hits;misses+=cache.misses;
    }
    assert(hits>=65536 && misses>=128 && hits+misses==131072);
    float same[3]{};
    cache.begin();
    for(unsigned slot:{1u,2u,1u}){
        assert(cache.prepare(c,slot,states[slot],src,2,row,same));
        assert(prepareCorner(ref,states[slot],src,2,row,same));
        assert(!std::memcmp(&c,&ref,sizeof(c)));
    }
    states[1].additionalPointParams[0]=100000000;
    cache.begin();
    assert(!cache.prepare(c,1,states[1],src,2,row,same));
    assert(!cache.prepare(c,1,states[1],src,2,row,same));
    assert(!cache.hits);
    std::printf("Delta N=%u PASS hits=%u misses=%u\n",N,hits,misses);
}
void testUniforms(){
    Batch b;Corner corners[4]{};
    for(bool triangles:{false,true}){
        b.reset(triangles);
        LightBlock x{};
        // A live span never combines with a control.
        b.quad(2,x,corners,true);
        b.quad(0,x,corners,true);
        assert(b.spans.size()==controls+1 && b.merged==1 && b.same(0));
        for(unsigned k=0;k<20;++k){
            x.words[k]=float(10+k);
            b.quad(k+1,x,corners,true);
            assert(b.spans.size()==controls+k+2);
            const auto v=b.inspect(controls+8+k*4);
            LightBlock restored;Corner c;
            splitControl(v,c,restored);
            assert(!std::memcmp(&restored,&x,sizeof(x)));
        }
        assert(b.count()==controls+88 && b.spans[controls].count==8);
        assert(b.uniformBytes()==80*(controls+21));
    }
}
int main(){
    testUniforms();
    checkDelta<1>();checkDelta<4096>();
}
