#include "lagi/vdp2_line_color.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
#include <random>
static unsigned unpack(unsigned c){unsigned w=0;for(unsigned k=0;k<3;k++)w|=unsigned(std::round(float((c>>(8*k))&255)*31.f/255.f))<<(5*k);return w;}
int main(int argc,char**argv){assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<unsigned char> p((std::istreambuf_iterator<char>(f)),{}),raw(0x81000);auto src=[&](unsigned a){return unsigned(p.at(a-0x6054000))*256+p.at(a-0x6054000+1);};
std::mt19937 rng(0x8f5);for(unsigned i=0;i<0x80000;i+=4){raw[i+3]=rng();}raw[0x2a400]=0;raw[0x2a401]=4;
for(unsigned i=0;i<128;i++){unsigned rgb=src(0x60b0dd8+2*i);raw[0x80800+2*i]=rgb>>8;raw[0x80801+2*i]=rgb;}
lagi::Vdp2LineColorState s{0x15200,0x12,0,0x13b4};int lo,hi;assert(lagi::rbgCoefficientXRange(1.324f,lo,hi));unsigned long long cases=0;
for(unsigned j=0;j<96;j++){auto c=lagi::captureRbgFixedCoefficient(j%3==0?0xffffffc0u:rng(),rng()%131072-65536,j%3?std::uint32_t(rng()%131072-65536)|64u:0u);
if(c.dot){lagi::RbgLineColorLookup lookup{};assert(lagi::buildRbgLineColorLookup(raw.data(),s,c,1.324f,lookup));for(unsigned y=0;y<224;y++)for(int x=lo;x<=hi;x++){
const auto head=lookup[y];unsigned k=unsigned(std::floor(head.r+head.g*x));assert(k<lagi::rbgCoefficientLookupWidth);unsigned v=unsigned(lookup[lagi::rbgCoefficientLookupWidth+k].r);unsigned idx=lagi::rbgFixedCoefficientIndex(c,y,x);unsigned selector=raw[idx*4+3]&127;assert(v==(src(0x60b0dd8+2*selector)&32767));++cases;}}
else{lagi::RbgLineColorRows rows{};for(unsigned bank=0;bank<8;bank++){assert(lagi::buildRbgFixedLineColorRows(raw.data(),s,c,bank*262144,rows));for(unsigned y=0;y<224;y++){unsigned idx=lagi::rbgFixedCoefficientIndex(c,y,0);unsigned selector=raw[((bank*262144+idx*4)&0x7ffff)+3]&127;assert(unpack(rows[y])==(src(0x60b0dd8+2*selector)&32767));++cases;}}}}
lagi::RbgLineColorLookup lut{};s.lcta|=0x80000000u;assert(!lagi::buildRbgLineColorLookup(raw.data(),s,lagi::captureRbgFixedCoefficient(0,65536,64),1.324f,lut));
printf("PASS %llu exact authored-palette line-color lookups across roll and wrap\n",cases);}
