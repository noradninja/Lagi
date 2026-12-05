#include "lagi/garil_boss_growth_line.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
using namespace lagi;
int main(int argc,char**argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);const std::vector<unsigned char> b((std::istreambuf_iterator<char>(f)),{});
    auto word=[&](unsigned a){const auto i=a-0x06006000u;assert(i+1<b.size());return unsigned(b[i])*256+b[i+1];};
    auto ea=[&](unsigned a){return (word(a)<<16)|word(a+2);};
    for(unsigned start:{0x0602ca16u,0x0602ca6eu,0x0602cab4u}){for(unsigned i=0;i<8;++i)assert(word(start+2*i)==0x3124);assert(word(start+16)==0x4124 && word(start+18)==0x611c && word(start+20)==0x4118);}
    assert(word(0x0602ca14)==0x2127 && word(0x0602ca6c)==0x2127 && word(0x0602cab2)==0x0019);
    assert(ea(0x0602ce34)==0x0602c76a && ea(0x0602ce38)==0x0602c704);
    assert(ea(0x0602ce50)==0x0602c724 && ea(0x0602ce54)==0x0602c780 && ea(0x0602ce58)==0x0602c718 && ea(0x0602ce5c)==0x0602c774);
    assert(word(0x0602cd14)==0x55e4 && word(0x0602cd1e)==0x55e5 && word(0x0602cd74)==0x85e7 && word(0x0602cd84)==0x85e6 && word(0x0602cd94)==0x85e4 && word(0x0602cda4)==0x85e5);
    assert(word(0x0602c704)==0x5245 && word(0x0602c708)==0x3253 && word(0x0602c70c)==0x3353);
    // Within nonwrapping positive/negative input ranges, compare all fractional
    // DIV1 outcomes to independent arithmetic (negative exact ratios bias low).
    unsigned cases=0;
    for(int d=1;d<=512;++d)for(int n=1;n<=d;++n){
        const int positive=std::min(255,n*256/d),negative=std::min(255,(n*256-1)/d);
        assert(bossGrowthClipWeight(n,d,false)==positive*256);
        assert(bossGrowthClipWeight(n,d,true)==positive*256);
        assert(bossGrowthClipWeight(-n,-d,true)==negative*256);++cases;
    }
    assert(cases==131328);
    BossGrowthLineProjection p{65536,4*65536,176,112,-176,176,-112,112};BossGrowthScreenLine s{};
    assert(projectBossGrowthLine({{{-65536,32768,65536},{65536,-32768,65536}}},p,s));assert(s==BossGrowthScreenLine({{{-176,56},{176,-56}}}));
    assert(!projectBossGrowthLine({{{0,0,65535},{0,0,1}}},p,s));
    assert(!projectBossGrowthLine({{{0,0,65536},{0,0,4*65536}}},p,s));
    assert(projectBossGrowthLine({{{0,0,32768},{65536,32768,98304}}},p,s));assert(s[0][0]==88 && s[0][1]==28 && s[1][0]==117 && s[1][1]==37);
    assert(projectBossGrowthLine({{{2*65536,65536,65536},{0,0,65536}}},p,s));assert(s[0][0]==176 && s[0][1]==56 && s[1][0]==0);
    assert(projectBossGrowthLine({{{-2*65536,65536,65536},{0,0,65536}}},p,s));assert(s[0][0]==-176 && s[0][1]==56);
    assert(!projectBossGrowthLine({{{2*65536,0,65536},{3*65536,0,65536}}},p,s));
    assert(projectBossGrowthLine({{{0,2*65536,65536},{65536,0,65536}}},p,s));assert(s[0][1]==112 && s[0][0]==87);
    assert(projectBossGrowthLine({{{0,-2*65536,65536},{65536,0,65536}}},p,s));assert(s[0][1]==-112 && s[0][0]==88);
}
