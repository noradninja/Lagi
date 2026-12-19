#include <cassert>
#include <cstring>
#include <random>
#include <cstdio>
#include <vector>
#include "lagi/native_gpu_lighting.h"

using namespace lagi::gpu_light;
struct Quad {float corner[4][3]{};};
struct Light {
    std::int32_t additionalPointParams[5]{0,0,0,1048576,0};
    std::int32_t additionalPointView[12]{65536,0,0,0,0,65536,0,0,0,0,65536,0};
    int vector[3]{-32,32,0};
    std::uint16_t color[3]{1,2,3};
    lagi::AdditionalModelLight additionalLight{};
    bool nativePrimaryPointPerCorner=false;
};
struct Normal {
    short normal[3]{4096,0,0};
    bool hasColor=true;
    std::uint16_t color[3]{0xff00,0,256};
};
int main(){
    static_assert(capacity*3<=65535);
    std::vector<Vertex> stream(capacity*3);
    std::vector<std::uint32_t> pixels(width*height);
    for(unsigned size:{0u,1u,2u})for(unsigned i=0;i<capacity;++i){
        const bool triangle=!size;
        const auto v=control(i%controls);
        place(stream.data(),i,v,triangle,size);
        const auto& a=stream[i*(triangle?3:1)];
        for(unsigned k=0;k<(triangle?3u:1u);++k){
            const auto xy=clip(i,size,k);
            const auto& old=stream[i*(triangle?3:1)+k];
            assert(old.target[0]==xy.x && old.target[1]==xy.y);
        }
        const auto x=unsigned((a.target[0]+1)*width/2);
        const auto y=unsigned((1-a.target[1])*height/2);
        const unsigned shift=size==2?1:0;
        assert((y-shift)*width+x-shift==offset(i) && x<width && y<height);
        if(triangle) {
            assert(stream[i*3+1].target[0]-a.target[0]==4.f/width);
            assert(a.target[1]-stream[i*3+2].target[1]==4.f/height);
        }
    }
    for(unsigned i=0;i<controls;++i) {
        auto v=control(i);
        std::int32_t pos[3]{},params[5]{int(v.delta[0]),int(v.delta[1]),int(v.delta[2]),int(v.target[2]),int(v.target[3])};
        lagi::PreparedPointCornerBasis b{};
        for(int k=0;k<3;++k)for(int j=0;j<3;++j)b.column[k][j]=int(v.column[k][j]);
        const std::uint16_t color[3]={std::uint16_t(v.column[2][3]),std::uint16_t(v.column[1][3]),std::uint16_t(v.column[0][3])};
        const std::int16_t normal[3]={short(v.normal[0]),short(v.normal[1]),short(v.normal[2])};
        lagi::AdditionalModelLight out{};
        int accum[3]{int(v.base[0]),int(v.base[1]),int(v.base[2])};
        if(i==1){accum[0]+=256;accum[1]+=512;accum[2]+=768;}
        if(lagi::evaluate_native_identity_corner(pos,params,color,b,out))
            lagi::accumulate_additional_model_light(out,normal,accum);
        for(unsigned k=0;k<3;++k)assert(std::clamp(accum[k]>>8,0,31)==expected(i)[k]);
    }
    for(bool triangle:{false,true}){
        Batch batch;
        batch.reset(triangle);
        for(unsigned n=0;n<controls;++n) {
            const auto old=control(n);
            const auto roundtrip=batch.inspect(n);
            assert(std::memcmp(&old,&roundtrip,sizeof(Vertex))==0);
        }
        Corner group[4]{};
        LightBlock block{};
        for(unsigned slot:{0u,0u,1u,0u}){
            block.words[0]=float(slot+1);
            batch.quad(slot,block,group);
        }
        assert(batch.spans.size()==controls+3 && batch.spans[controls].count==8);
        assert(batch.count()==controls+16 && batch.bytes()==(controls+16)*batch.copies*32);
        assert(batch.inspect(controls+8).target[2]==2 && batch.inspect(controls+12).target[2]==1);
        batch.reset(!triangle);
        assert(!batch.same(0) && batch.count()==controls);
        batch.fillGrid();
        assert(batch.count()==capacity && batch.spans.size()==controls+1);
        for(unsigned k=controls;k<capacity;++k)for(unsigned copy=0;copy<batch.copies;++copy){
            const auto& c=batch.records[k*batch.copies+copy];
            for(unsigned j=0;j<3;++j)assert(c.base[j]==float(((k>>(5*j))&31)*256));
        }
    }
    Light l;Normal n;
    l.additionalLight.color[0]=12;
    float xyz[3]{1,0,0};
    short base[3]{256,512,768};
    Vertex v{};
    lagi::PreparedPointCornerBasis basis{};
    basis.column[2][1]=-12345;
    assert(make(v,l,n,2,base,xyz,basis));
    assert(v.delta[0]==-65536 && v.delta[3]==3 && v.base[0]==0 && v.base[2]==1024);
    assert(v.column[2][3]==12 && v.column[2][1]==-12345 && v.direction[1]==32);
    l.nativePrimaryPointPerCorner=true;
    assert(make(v,l,n,1,base,xyz,basis) && v.base[0]==256 && v.direction[1]==0);
    l.additionalPointParams[3]=16777217;
    assert(!make(v,l,n,1,base,xyz,basis));
    std::mt19937 rng(641305);
    for(unsigned q=0;q<65536;++q) {
        l.additionalPointParams[3]=1048576;
        l.additionalPointParams[4]=int(rng()%65536);
        l.nativePrimaryPointPerCorner=bool(q&1);
        for(unsigned k=0;k<3;++k){
            l.additionalPointParams[k]=int(rng()%200000)-100000;
            l.vector[k]=int(rng()%200000)-100000;
            l.color[k]=std::uint16_t(rng());
            l.additionalLight.color[k]=std::uint16_t(rng());
            n.normal[k]=std::int16_t(q+17*k);
            n.color[k]=std::uint16_t(rng());
            base[k]=std::int16_t(rng());
            xyz[k]=float(int(rng()%10000)-5000)/256.f;
            for(auto& x:basis.column[k])x=int(rng()%200000)-100000;
        }
        const unsigned mode=1+((q>>1)&1);
        assert(make(v,l,n,mode,base,xyz,basis));
        LightBlock block;Corner corner;
        assert(prepareBlock(block,l,basis) && prepareCorner(corner,l,n,mode,base,xyz));
        const auto expanded=expand(corner,block);
        assert(std::memcmp(&expanded,&v,sizeof(v))==0);
    }
    LightBlock block;Corner corner;
    l.additionalPointParams[3]=16777217;
    assert(!prepareBlock(block,l,basis));
    xyz[0]=std::numeric_limits<float>::infinity();
    assert(!prepareCorner(corner,l,n,1,base,xyz));
    Quad cpu{},gpu{};
    const unsigned first=capacity-4;
    for(unsigned q=0;q<32;++q){
        for(auto& corner:cpu.corner)for(auto& c:corner)c=shade(q);
        for(unsigned c=0;c<4;++c)pixels[offset(first+c)]=0xff000000u+(8*q+4)*0x10101;
        assert(compareQuad(pixels.data(),first,cpu,gpu).exact());
    }
    pixels[offset(first)]=0;
    pixels[offset(first+2)]=0xff000000;
    auto r=compareQuad(pixels.data(),first,cpu,gpu);
    assert(!r.exact() && r.missing==1 && r.corners==1 && r.channels==3 && r.peak==31);
    std::puts("GPU lighting ABI, controls, clipping and RGB555 readback PASS");
}
