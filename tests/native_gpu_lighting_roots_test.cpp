#include <cassert>
#include <cmath>
#include <cstdio>
#include <algorithm>
#include "lagi/native_point_corner_exact.h"
#include "lagi/native_gpu_lighting_cases.h"

// Model a one-step error around the square-root estimate. This
// isolates the divisor hypothesis without assuming SGX instruction timing.
float corrected(float dist,float est){
 float r=std::floor(est);
 if(r*r>dist)r-=1.f;
 float next=r+1.f;
 if(next*next<=dist)r=next;
 return r;
}
int main(){
 for(const auto& x:lagi::gpu_light::captures){
   std::int32_t params[5]={x.delta[0],x.delta[1],x.delta[2],x.range,x.nearLimit},pos[3]={};
   std::uint16_t rgb[3]={std::uint16_t(x.point[2]),std::uint16_t(x.point[1]),std::uint16_t(x.point[0])};
   lagi::PreparedPointCornerBasis basis{};
   for(int i=0;i<9;++i)basis.column[i/3][i%3]=x.basis[i];
   lagi::AdditionalModelLight l{};
   assert(lagi::evaluate_native_identity_corner(pos,params,rgb,basis,l));
   int actual[3];std::copy_n(x.base,3,actual);
   lagi::accumulate_additional_model_light(l,x.normal,actual);
   for(int c=0;c<3;c++)assert(std::clamp(actual[c],0,7936)/256==x.cpu[c]);
   float sq=0;for(auto d:x.delta)sq+=float(d)*d;
   float dist=std::floor(sq/65536.f);
   assert((dist==225.f || dist==900.f) && dist<x.nearLimit);
   float est=std::nextafter(std::sqrt(dist),0.f);
   auto emit=[&](float divisor,const int* expected){
     float factor=std::floor(1048576.f/divisor),p[3],n=0;
     for(int i=0;i<3;i++)p[i]=std::floor(x.delta[i]*(factor/65536.f));
     for(int i=0;i<3;i++){float r=0;for(int j=0;j<3;j++)r+=float(x.basis[3*i+j])*p[j]; n+=std::floor(r/65536.f)*x.normal[i];}
     auto intensity=std::max(0.f,std::floor(n/65536.f));
     for(int i=0;i<3;i++)assert(std::clamp(int(x.base[i]+x.point[i]*intensity),0,7936)/256==expected[i]);
   };
   emit(std::floor(est),x.gpu);emit(corrected(dist,est),x.cpu);
   std::printf("%d dist %.0f lower %.0f corrected %.0f reproduced CPU and prior GPU\n",x.pub,dist,std::floor(est),corrected(dist,est));
 }
 for(unsigned d=0;d<16777216u;++d){
   float actual=float(lagi::native_point_integer_sqrt(d)),r=std::sqrt(float(d));
   for(float est:{std::nextafter(r,0.f),r,std::nextafter(r,8192.f)})assert(corrected(float(d),est)==actual);
 }
 std::puts("50,331,648 bounded root checks PASS");
}
