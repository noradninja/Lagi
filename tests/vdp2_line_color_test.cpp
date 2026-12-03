#include "lagi/vdp2_line_color.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
int main(int argc,char** argv) {
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);
    std::vector<unsigned char> overlay((std::istreambuf_iterator<char>(f)),{}),raw(0x81000);
    auto originalWord=[&](unsigned a){auto i=a-0x6054000;return unsigned(overlay.at(i))*256+overlay.at(i+1);};
    auto put=[&](unsigned a,unsigned v){raw.at(a)=v&255;raw.at(a+1)=v>>8;};
    auto putCram=[&](unsigned a,unsigned v){raw.at(a)=v>>8;raw.at(a+1)=v&255;};
    for(unsigned i=0;i<256;++i)putCram(0x80800+2*i,originalWord(0x060b0dd8+2*i));
    put(0x2a400,0x400);
    lagi::Vdp2LineColorState s{0x15200,0x10,0,0x13b4};std::uint16_t color=0;
    // Every color is read from original arena CRAM, including MSB and zero.
    for(unsigned i=0;i<128;++i){
        assert(lagi::readLineColorRgb555(raw.data(),s,223,i,color));
        assert(color==originalWord(0x060b0dd8+2*i));
    }
    assert(lagi::readLineColorRgb555(raw.data(),s,0,128,color)&&color==originalWord(0x060b0dd8));
    for(unsigned flags=0;flags<64;++flags){s.lnclen=flags;for(unsigned layer=0;layer<7;++layer)assert(lagi::lineColorInserted(s,layer)==(layer<6&&bool(flags&(1u<<layer))));}
    for(unsigned mode=0;mode<4;++mode)for(bool b:{false,true})assert(lagi::lineColorCoefficientPlane(mode,b)==unsigned(mode==1||(mode==3&&b)));
    // Invalid/sign bit is separate from the index; wrapping is intentional.
    for(unsigned i=0;i<128;++i)for(unsigned sign:{0u,128u}){raw[0]=i|sign;assert(lagi::decodeCoefficientLineColor(raw.data(),0x7fffd,4)==i);assert(lagi::decodeCoefficientLineColor(raw.data(),0x7fffd,2)==128);}
    // Noninterlaced per-line table and 1024-color CRAM mirroring.
    s.lcta=0x80015200;s.ramctl=0x03b4;
    put(0x2a400+2*223,0x47f);putCram(0x80000+2*127,0xabcd);
    assert(lagi::readLineColorRgb555(raw.data(),s,223,128,color)&&color==0xabcd);
    assert(!lagi::readLineColorRgb555(raw.data(),s,224,0,color));
    assert(!lagi::readLineColorRgb555(raw.data(),s,0,129,color));
    s.ramctl=0x23b4;assert(!lagi::readLineColorRgb555(raw.data(),s,0,0,color));
}
