#include "lagi/native_point_corner_exact.h"
#include <cassert>
#include <random>
#include <cstdio>
int main(){
    std::mt19937 rng(0x504f494e);
    unsigned rejected=0;
    for(unsigned n=0;n<30000;++n) {
        std::int32_t view[12],basis[9],params[5];
        for(auto& v:view)v=int(rng()%131073)-65536;
        for(auto& v:basis)v=int(rng()%131073)-65536;
        for(unsigned k=0;k<3;++k)params[k]=int(rng()%1048576)-524288;
        params[3]=int(rng()%0x2000000u);
        params[4]=int(rng()%0x100000u);
        if(n%13==0)params[3]=static_cast<std::int32_t>(rng());
        const std::uint16_t color[3]={0x1000,0x800,0x400};
        float center[3],extent[3];
        for(unsigned k=0;k<3;++k){center[k]=float(int(rng()%65536)-32768)/1024.f;extent[k]=float(rng()%1024)/1024.f;}
        lagi::NativePointWorldBounds bounds;
        float corners[8][3];
        for(unsigned j=0;j<8;++j){
            for(unsigned k=0;k<3;++k)corners[j][k]=center[k]+((j>>k)&1?extent[k]:-extent[k]);
            bounds.include(corners[j]);
        }
        bool outside=bounds.outside(params,view);
        rejected+=outside;
        const auto prepared=lagi::prepare_point_corner_basis(basis,view);
        for(const auto& world:corners){
            std::int32_t pos[3],matrix[12];
            lagi::native_corner_view_position(world,view,pos);
            lagi::prepare_point_corner_matrix(world,view,matrix);
            for(unsigned k=0;k<3;++k)assert(pos[k]==matrix[k*4+3]);
            lagi::AdditionalModelLight a{},b{};
            const bool x=lagi::evaluate_native_identity_corner(pos,params,color,prepared,a);
            const bool y=lagi::evaluate_point_at_corner_prepared_basis(matrix,params,color,prepared,b);
            assert(x==y);
            if(outside)assert(!y);
            if(x)for(unsigned k=0;k<3;++k){assert(a.vector[k]==b.vector[k]);assert(a.color[k]==b.color[k]);}
        }
    }
    assert(rejected>0);
    std::printf("exact corner and bounds PASS; rejected=%u\n",rejected);
}
