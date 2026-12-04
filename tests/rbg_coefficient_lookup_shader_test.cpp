#include "lagi/rbg_coefficient_rows.h"
#include <cassert>
#include <cstdio>
#include <random>
struct float2 {float r,g;float2(float a,float b):r(a),g(b){}};
struct float4 {float2 rg;};
using sampler2D=unsigned;
static lagi::RbgCoefficientLookup atlas{};
static std::array<lagi::RbgCoefficientRows,2> rows{};
static std::array<unsigned char,0x80000> raw{};
static unsigned reads=0;
static float4 tex2D(sampler2D id,float2 uv){++reads;
    if(id==0){unsigned x=unsigned(std::floor(uv.r*256)),y=unsigned(std::floor(uv.g*2));assert(x<256&&y<2);auto c=rows[y][x];return {{c.scale,c.invalid}};}
    unsigned x=unsigned(std::floor(uv.r*1024)),y=unsigned(std::floor(uv.g*4));assert(x<1024&&y<4);auto c=atlas[y*1024+x];return {{c.scale,c.invalid}};}
using std::fmod;using std::floor;
#define uniform
#include "prepared_rbg_coefficient_host.inc"
int main(){using namespace lagi;std::mt19937 rng(0x8f6);for(auto& b:raw)b=rng();int lo,hi;assert(rbgCoefficientXRange(1.324f,lo,hi));unsigned long long cases=0;
for(unsigned j=0;j<32;++j){for(unsigned p=0;p<2;++p){unsigned size=j%2?2:4,base=((j+p)%8)*size*65536;auto c=captureRbgFixedCoefficient(j%3?rng():0xffffffc0u,rng()%131072-65536,(j+p)%3?std::uint32_t(rng()%131072-65536)|64u:0u);
assert(buildRbgCoefficientLookupPlane(raw.data(),c,base,size,true,p,lo,hi,atlas));if(!c.dot)assert(buildRbgFixedCoefficientRows(raw.data(),c,base,size,true,rows[p]));
for(unsigned y=0;y<224;y++)for(unsigned sx=0;sx<352;sx++){int x=int(std::floor(176.f+(float(sx)+.5f-176.f)*1.324f));auto expected=decodeRbgCoefficient(raw.data(),rbgFixedCoefficientAddress(c,base,size,y,x),size);reads=0;auto v=preparedRbgCoefficient(1,float(4+p+(c.dot?2:0)),float(y),float(x));assert(v.r==expected.scale&&v.g==expected.invalid&&reads==(c.dot?2u:1u));++cases;if(!c.dot){reads=0;auto w=preparedRbgCoefficient(0,float(p),float(y),float(x));assert(w.r==v.r&&w.g==v.g&&reads==1);++cases;}}}}
std::printf("PASS %llu actual prepared RBG shader lookup cases, A/B and read counts\n",cases);}
