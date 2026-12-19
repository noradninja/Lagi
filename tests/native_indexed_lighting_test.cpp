#include "lagi/native_indexed_lighting.h"
#include "lagi/native_frame_corner_cache.h"
#include <cassert>
#include <cstdio>
#include <random>

int main(){
    std::mt19937 rng(0x505135);
    static lagi::NativeFrameCornerCache reference;
    lagi::IndexedPointBatch batch;
    unsigned acceptedCount=0,rejectCount=0;
    for(unsigned frame=0;frame<512;++frame) {
        std::int32_t view[12],basis[9],params[5];
        for(auto& v:view)v=int(rng()%131073)-65536;
        for(auto& v:basis)v=int(rng()%131073)-65536;
        for(unsigned k=0;k<3;++k)params[k]=int(rng()%1048576)-524288;
        params[3]=frame%4?0x10000000:0;
        params[4]=int(rng()%0x100000u);
        const std::uint16_t color[3]={1024,2048,4096};
        float xyz[24][3];
        for(auto& x:xyz)for(auto& f:x)f=float(int(rng()%65536)-32768)/4096.f;
        unsigned faces[32][4];
        std::uint16_t first[24];std::fill_n(first,24,0xffff);
        std::vector<std::uint16_t> src;
        for(auto& face:faces) {
            for(auto& id:face)id=rng()%24;
            for(unsigned k:{0u,1u,2u,0u,2u,3u}){
                auto& i=first[face[k]];
                if(i==0xffff)i=std::uint16_t(src.size());
                src.push_back(i);
            }
        }
        const unsigned slot=frame%3;
        for(bool queued:{false,true}){
            reference.beginFrame(3);
            assert(batch.begin(23,32,src,slot,params,view,basis,color));
            unsigned unique=0;
            auto visit=[&](bool filling){
                for(unsigned p=1;p<32;++p)if((frame+p)%3)
                    for(unsigned c=0;c<4;++c){
                        auto* world=xyz[faces[p][c]];
                        if(filling){assert(batch.queue(p+23,c,world));continue;}
                        lagi::AdditionalModelLight a{},b{};
                        bool accepted=false,reuse=false;
                        const bool expected=reference.evaluate(slot,world,params,view,basis,color,a);
                        assert(batch.lookup(p+23,c,slot,world,b,accepted,reuse));
                        assert(expected==accepted && a.active==b.active);
                        for(int k=0;k<3;++k)assert(a.vector[k]==b.vector[k] && a.color[k]==b.color[k]);
                        unique+=!reuse;
                        if(accepted)++acceptedCount;else ++rejectCount;
                        assert(!batch.lookup(p+23,c,3,world,b,accepted,reuse));
                        const float other[3]={100,0,0};
                        assert(!batch.lookup(p+23,c,slot,other,b,accepted,reuse));
                    }
            };
            if(queued){visit(true);batch.evaluateQueued();}
            visit(false);assert(unique==batch.size() && unique<=24);
        }
        assert(!batch.begin(0,33,src,slot,params,view,basis,color));
        src[0]=0xffff;
        assert(batch.begin(0,32,src,slot,params,view,basis,color));
        assert(!batch.queue(0,0,xyz[0]));
        batch.clear();
    }
    assert(acceptedCount && rejectCount);
    std::printf("Indexed primary PASS accepted=%u rejected=%u\n",acceptedCount,rejectCount);
}
