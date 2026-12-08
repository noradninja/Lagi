#include "lagi/e022_background.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
#include <iostream>
struct Regs {unsigned mE_RAMCTL=0xabcd,m10_CYCA0{},mA8_LCTA=0xfff80000,mAC_BKTA{},mE0_SPCTL=0xffff,mF0_PRISA{},mF2_PRISB{},mF4_PRISC{},mF6_PRISD{},mF8_PRINA{},mFA_PRINB{},mFC_PRIR{},mB8_OVPNRA=1,mEC_CCCTL=0x55;};
int main(int argc,char** argv){
 assert(argc==2);std::ifstream in(argv[1],std::ios::binary);assert(in);std::vector<std::uint8_t> d{std::istreambuf_iterator<char>(in),{}};
 lagi::E022BackgroundPlan p;assert(lagi::decodeE022Background(d.data(),d.size(),p));assert(p.maps[0][15]==0x25e60000&&p.maps[1][15]==0x25e60800);
 for(unsigned i:{0x480u,0xa45cu,0xa4dcu,0xa540u}){d[i]^=1;assert(!lagi::decodeE022Background(d.data(),d.size(),p));d[i]^=1;}
 assert(!lagi::decodeE022Background(d.data(),d.size()-1,p));
 Regs r;lagi::applyE022BackgroundRegisters(r);assert(r.mE_RAMCTL==0xabb4&&r.m10_CYCA0==0x13ff57ff&&r.mA8_LCTA==0xfff92800&&r.mAC_BKTA==0x12801&&r.mE0_SPCTL==0xdaf3&&r.mFC_PRIR==3&&r.mB8_OVPNRA==0&&r.mEC_CCCTL==0x55);
 lagi::E022BackgroundFrame f;f.position={100,200,-100};f.rotation={0,-4097,0};f.clipping={-176,-112,176,112};f.projection={250,251};lagi::E022RotationFrame a;assert(lagi::makeE022RotationFrame(f,a));assert(a.pitch==-0x4000000&&a.yaw==4097&&a.pivotX==0&&a.pivotY==0&&a.pivotZ==251&&a.scale==0x40000);assert((a.base==std::array<std::int32_t,3>{25600,-25600,12800}));assert((lagi::e022GroundTranslation(a,{0,0,65536})==std::array<std::int32_t,3>{25600,-25600,12800-251*65536}));assert((lagi::e022SkyScroll(-4097,500)==std::array<std::int32_t,2>{2048,11*65536}));f.projection[0]=0;assert(!lagi::makeE022RotationFrame(f,a));std::cout<<"E022 background plan and rotation arithmetic: PASS\n";
}
