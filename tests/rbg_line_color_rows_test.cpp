#include "lagi/vdp2_line_color.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <vector>
#include <iterator>
static unsigned unpack(unsigned c){unsigned w=0;for(unsigned k=0;k<3;k++)w|=unsigned(std::round(float((c>>(8*k))&255)*31.f/255.f))<<(5*k);return w;}
int main(int argc,char** argv){assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<unsigned char> p((std::istreambuf_iterator<char>(f)),{}), raw(0x81000);auto src=[&](unsigned a){return unsigned(p.at(a-0x6054000))*256+p.at(a-0x6054000+1);};
for(unsigned w=0;w<65536;w++) assert(unpack(lagi::packRbgLineColor(w))==(w&32767));
unsigned cases=0;
for(unsigned i=0;i<128;i++){unsigned c=src(0x60b0dd8+2*i);raw[0x80800+2*i]=c>>8;raw[0x80801+2*i]=c;}
for(unsigned k=0;k<0x80000;k+=4)raw[k+3]=((k/4)*17+5)&255;
raw[0x2a400]=0;raw[0x2a401]=4;
lagi::Vdp2LineColorState s{0x15200,0x12,0,0x13b4};lagi::RbgLineColorUniforms u;lagi::RbgLineColorRows rows{};
for(unsigned mode=0;mode<3;mode++)for(unsigned bank=0;bank<8;bank++)for(float start:{0.f,63.f,65535.f})for(float step:{-1.f,0.f,1.f,1.25f}){
float a[4]={start,step,0,0},b[4]={start,step,0,0};assert(lagi::buildRbgLineColorUniforms(s,0x1a,mode,0x1111,bank|(bank<<8),a,b,1,u));assert(lagi::buildRbgLineColorRows(raw.data(),s,u,rows));for(unsigned y=0;y<224;y++){unsigned idx=unsigned(static_cast<int>(std::floor(start+step*y)))&65535u;unsigned addr=(bank*262144u+idx*4)&0x7ffffu;unsigned selector=raw[addr+3]&127u;assert(unpack(rows[y])==(src(0x60b0dd8+2*selector)&32767));cases++;}}
auto old=rows;u.rotation[2]=0.0000001f;assert(!lagi::buildRbgLineColorRows(raw.data(),s,u,rows)&&rows==old);u.rotation[2]=0;u.rotation[0]=65535.999f;assert(lagi::buildRbgLineColorRows(raw.data(),s,u,rows));assert(!lagi::buildRbgLineColorRows(nullptr,s,u,rows));printf("PASS %u original palette rows, all 65536 RGB555 words\n",cases);}
