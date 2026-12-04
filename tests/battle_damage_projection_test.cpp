#include <cassert>
#include <cstdint>
#include <cstdio>
#include <algorithm>
using s16=std::int16_t;
using fixedPoint=std::int32_t;
struct sVec3_FP {fixedPoint m0_X{},m4_Y{},m8_Z{};};
struct sDamageDisplayTask {
 s16 m3A_projectedX{},m3C_projectedY{},m2E_screenX{},m30_screenY{};
 s16 m36_targetWidth=8,m38_targetHeight=16;
};
static s16 scaleX,scaleY;
static unsigned divCalls;
static void getVdp1ClippingPlanes(fixedPoint& nearPlane,fixedPoint& farPlane){nearPlane=0x10000;farPlane=0x400000;}
static void getVdp1ProjectionParams(s16* x,s16* y){*x=scaleX;*y=scaleY;}
static void getVdp1ScreenResolution(s16* r){r[0]=-176;r[1]=112;r[2]=175;r[3]=-112;}
static int setDividend(s16 scale,fixedPoint value,fixedPoint z){++divCalls;return int(std::int64_t(scale)*value/z);}
#include "projection.inc"
int main(){
 unsigned cases=0;
 // Deliberately asymmetric presets; include opposite signs, both clamp
 // edges, near/far boundaries, and both original digit heights.
 for(auto xScale:{88,176,200})for(auto yScale:{72,132,150})
 for(auto z:{0x8000,0x10000,0x20000,0x400000,0x410000})
 for(auto x:{-0x80000,-0x10000,0,0x10000,0x80000})
 for(auto y:{-0x80000,-0x10000,0,0x10000,0x80000})
 for(auto height:{11,16}){
  scaleX=s16(xScale);scaleY=s16(yScale);divCalls=0;
  sDamageDisplayTask task;task.m38_targetHeight=s16(height);
  sVec3_FP v{x,y,z};damageDisplay_projectToScreen(&task,&v);
  int px=0,py=0;
  if(z>=0x10000&&z<=0x400000){
   px=std::clamp(int(std::int64_t(xScale)*x/z),-168,143);
   py=std::clamp(int(std::int64_t(yScale)*y/z),-112+height+40,88);
   assert(divCalls==2);
  }else assert(divCalls==0);
  assert(task.m3A_projectedX==px&&task.m3C_projectedY==py);
  assert(task.m2E_screenX==px&&task.m30_screenY==py);++cases;
 }
 std::printf("PASS: %u independent-axis damage projection cases\n",cases);
}
