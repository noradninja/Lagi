#include "lagi/native_falloff_snapshot.h"
#include <cassert>
#include <cstdio>
#include <cstdint>
using s8=std::int8_t;
using s16=std::int16_t;
using s32=std::int32_t;
using s64=std::int64_t;
using u32=std::uint32_t;
using fixedPoint=s32;
lagi::NativeFalloffPublisher publisher;
namespace lagi::azel_bridge {
void clear_native_interpolated_falloff(){publisher.clear();}
void publish_native_interpolated_falloff(const s16 (&table)[32][4]){publisher.publish(table);}
}
#include "generated_falloff.inc"
int main(){
    generateMasterLightFalloffMap(0x030201,0x030201,0x030201);
    assert(!publisher.current());
    fixedPoint values[9]={0x18000,0x28000,-0x18000,0x18000,0x28000,-0x18000,0x18000,0x28000,-0x18000};
    generateMasterLightFalloffMapInterpolated(values);
    auto first=publisher.current();assert(first);
    for(unsigned i=0;i<32;++i){
        assert((*first)[i][0]==384 && (*first)[i][1]==640 && (*first)[i][2]==-384);
        for(unsigned c=0;c<3;++c)assert((*first)[i][c]==lightFalloffMap[i][c]);
    }
    generateMasterLightFalloffMapInterpolated(values);assert(publisher.current()==first);
    values[6]+=0x4000;
    generateMasterLightFalloffMapInterpolated(values);auto second=publisher.current();assert(second!=first);
    for(unsigned i=0;i<32;++i)for(unsigned c=0;c<3;++c)assert((*second)[i][c]==lightFalloffMap[i][c]);
    assert((*first)[31][0]==384 && (*second)[31][0]!=384);
    generateMasterLightFalloffMap(0,0,0);assert(!publisher.current());
    assert((*first)[31][0]==384 && (*second)[31][0]!=384);
    puts("PASS actual native generator publication, fractional signed values and static handoff");
}
