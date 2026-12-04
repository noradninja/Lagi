#include "lagi/rbg_coefficient_rows.h"
#include <cassert>
#include <cstdio>
#include <random>
static std::array<unsigned char,0x80000> raw{};
int main(){using namespace lagi;std::mt19937 rng(0x8f4);for(auto& b:raw)b=rng();
int lo,hi;assert(rbgCoefficientXRange(960.f/544.f/(4.f/3.f),lo,hi));
unsigned long long cases=0;RbgCoefficientLookup atlas{};
for(unsigned j=0;j<64;++j){unsigned base=(j%8)*4*65536;unsigned size=j%2?2:4;
auto a=captureRbgFixedCoefficient(rng(),rng()%131072-65536,(j%3)?std::uint32_t(rng()%131072-65536):0);
auto b=captureRbgFixedCoefficient(rng(),rng()%131072-65536,(j%5)?std::uint32_t(rng()%131072-65536):0);
for(unsigned plane=0;plane<2;plane++){const auto& c=plane?b:a;assert(buildRbgCoefficientLookupPlane(raw.data(),c,base,size,true,plane,lo,hi,atlas));
for(unsigned y=0;y<224;y++)for(int x=lo;x<=hi;x++){auto h=atlas[plane*rbgCoefficientLookupWidth+y];if(c.dot){unsigned k=unsigned(std::floor(h.scale+h.invalid*x));assert(k<rbgCoefficientLookupWidth);h=atlas[(plane+2)*rbgCoefficientLookupWidth+k];}
auto expected=decodeRbgCoefficient(raw.data(),rbgFixedCoefficientAddress(c,base,size,y,x),size);assert(h.scale==expected.scale&&h.invalid==expected.invalid);++cases;}
if(!c.dot){RbgCoefficientRows rows{};assert(buildRbgFixedCoefficientRows(raw.data(),c,base,size,true,rows));for(unsigned y=0;y<224;++y){auto expected=atlas[plane*rbgCoefficientLookupWidth+y];assert(rows[y].scale==expected.scale&&rows[y].invalid==expected.invalid);}}}}
auto edge=captureRbgFixedCoefficient(0xffffffc0,64,0);RbgCoefficientRows rows{};assert(buildRbgFixedCoefficientRows(raw.data(),edge,0,4,true,rows));assert(rows[0].scale==decodeRbgCoefficient(raw.data(),65535*4,4).scale);assert(rows[1].scale==decodeRbgCoefficient(raw.data(),0,4).scale);
assert(!buildRbgFixedCoefficientRows(raw.data(),captureRbgFixedCoefficient(0,0,64),0,4,true,rows));assert(!buildRbgCoefficientLookupPlane(raw.data(),captureRbgFixedCoefficient(0,0,16*65536),0,4,true,0,lo,hi,atlas));
assert(buildRbgCoefficientLookupPlane(nullptr,{},0,4,false,1,lo,hi,atlas));for(unsigned y=0;y<224;y++)assert(atlas[rbgCoefficientLookupWidth+y].scale==1&&atlas[rbgCoefficientLookupWidth+y].invalid==0);
std::printf("PASS %llu native coefficient lookup cases; mixed A/B, exact rows, per-dot, bounds and wrap\n",cases);}
