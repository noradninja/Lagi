#pragma once
#include <cstdint>

namespace lagi {
constexpr unsigned garilCoefficientCount=0x1a8;
constexpr unsigned garilLineColorOrigin=0x200;
constexpr std::uint32_t garilWithLineColor(std::uint32_t word,std::uint8_t index) {
    return (word&0x80ffffffu)|(std::uint32_t(index&0x7f)<<24);
}
// BTL_A5_2 06062954: scan to the first nonnegative coefficient;
// read forward from table+200 regardless of remaining count.
template<class Read,class Write,class Byte>
int garilApplyGroundLineColor(Read read,Write write,Byte byte,bool enabled) {
    for(unsigned i=0;i<garilCoefficientCount;++i) {
        if(read(i)&0x80000000u)continue;
        if(enabled)for(unsigned j=i;j<garilCoefficientCount;++j)
            write(j,garilWithLineColor(read(j),byte(garilLineColorOrigin+j-i)));
        return 0x143-int(garilCoefficientCount-i);
    }
    return 0x143;
}
// 060629AE: scan to the first negative coefficient, including index i in
// the backward writes, but excluding index zero. Source starts at +200.
template<class Read,class Write,class Byte>
void garilApplySkyLineColor(Read read,Write write,Byte byte,bool enabled) {
    if(!enabled)return;
    for(unsigned i=0;i<garilCoefficientCount;++i) {
        if(!(read(i)&0x80000000u))continue;
        for(unsigned j=i;j>0;--j)
            write(j,garilWithLineColor(read(j),byte(garilLineColorOrigin-(i-j))));
        return;
    }
}
// VDP2 manual 6.4: the upper four bits of the 11-bit line table CRAM
// address supply the bank; the coefficient supplies the lower seven.
constexpr unsigned coefficientLineColorIndex(unsigned lineWord,unsigned coefficientIndex) {
    return (lineWord&0x780u)|(coefficientIndex&0x7fu);
}
}
