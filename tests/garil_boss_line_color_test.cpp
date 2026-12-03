#include "lagi/garil_boss_line_color.h"
#include <array>
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
using Word=std::uint32_t;
int main(int argc,char** argv) {
    assert(argc==3);
    auto load=[](const char* p){std::ifstream f(p,std::ios::binary);return std::vector<unsigned char>((std::istreambuf_iterator<char>(f)),{});};
    auto overlay=load(argv[1]),main=load(argv[2]);
    auto w=[](const auto& b,unsigned base,unsigned a){return unsigned(b.at(a-base))*256+b.at(a-base+1);};
    auto o=[&](unsigned a){return w(overlay,0x6054000,a);};
    auto m=[&](unsigned a){return w(main,0x6006000,a);};
    assert(o(0x06062954)==0x9657 && o(0x0606298e)==0x343c && o(0x06062992)==0x7401);
    assert(o(0x0606299a)==0x2279 && o(0x060629a6)==0x76ff);
    assert(o(0x060629de)==0x342c && o(0x060629e2)==0x74ff && o(0x060629f0)==0x75fc);
    assert(o(0x06062a06)==0x1a8 && o(0x06062a08)==0x143 && o(0x06062a0a)==0x200);
    assert(o(0x06062a1c)==0x80ff && o(0x06062a1e)==0xffff);
    assert(m(0x06034094)==0x936d && m(0x06034172)==0xe8 && m(0x060340a6)==0x4108);
    assert(m(0x060342d0)==0x5351 && m(0x06034292)==0xffef && m(0x06034432)==0x4d18 && m(0x0603439a)==0xefff);
    assert(o(0x06062408)==0x400 && o(0x060624a8)==1 && o(0x060624aa)==0x5200);
    auto byte=[&](unsigned j){auto v=overlay.at(0x60b0ff8-0x6054000+j);assert(v<128);return v;};
    assert(byte(0x200)==63 && byte(0x1ff)==127);
    constexpr unsigned N=lagi::garilCoefficientCount;
    for(unsigned boundary=0;boundary<=N;++boundary)for(bool enabled:{false,true}) {
        std::array<Word,512> a{},b{};
        for(unsigned i=0;i<a.size();++i){a[i]=(i<boundary?0x80000000u:0u)|0x55010000u|i;b[i]=(i>=boundary?0x80000000u:0u)|0x22020000u|i;}
        auto oldA=a,oldB=b;
        auto readA=[&](unsigned i){return a.at(i);};auto writeA=[&](unsigned i,Word v){a.at(i)=v;};
        auto readB=[&](unsigned i){return b.at(i);};auto writeB=[&](unsigned i,Word v){b.at(i)=v;};
        assert(lagi::garilApplyGroundLineColor(readA,writeA,byte,enabled)==(boundary==N?0x143:0x143-int(N-boundary)));
        lagi::garilApplySkyLineColor(readB,writeB,byte,enabled);
        for(unsigned i=0;i<a.size();++i){
            const auto ea=enabled&&i>=boundary&&i<N?(oldA[i]&0x80ffffffu)|(Word(byte(0x200+i-boundary))<<24):oldA[i];
            const auto eb=enabled&&boundary<N&&i>0&&i<=boundary?(oldB[i]&0x80ffffffu)|(Word(byte(0x200-boundary+i))<<24):oldB[i];
            assert(a[i]==ea && b[i]==eb);
        }
    }
    for(unsigned bank=0;bank<16;++bank)for(unsigned index=0;index<128;++index)
        assert(lagi::coefficientLineColorIndex(bank*128+127,index)==bank*128+index);
}
