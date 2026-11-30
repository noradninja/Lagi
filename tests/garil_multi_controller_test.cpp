// Standalone host validation: c++ -std=c++17 -Iinclude tests/garil_multi_controller_test.cpp -o garil_multi_controller_test
#include "lagi/garil_multi_controller.h"
#include <cassert>
int main(){
 for(unsigned q=0;q<4;++q)for(unsigned member=0;member<2;++member)for(unsigned f=0;f<2;++f){
  const unsigned opposite=(q+2)&3;
  unsigned expected=0xA500 | (1u<<q);
  unsigned sectors[4]={0,0,0,0};sectors[opposite]=1;
  if(member){sectors[1]=0;sectors[3]=0;sectors[f?0:2]=0;}
  for(unsigned i=0;i<4;++i)expected|=sectors[i]<<(4+i);
  assert(lagi::garilMultiQuadrantStatus(0xA5FF,q<<16,member,f)==expected);
 }
 for(unsigned q=0;q<4;++q)for(unsigned d=0;d<4;++d){
  const unsigned flags=(q<<16)|0x1000;
  const unsigned mode[4]={3,2,0,2};
  auto result=lagi::garilMultiReaction(flags,d);
  assert(result.leadFlags==(q<<16)&&result.nextMode==mode[(d+4-q)&3]);
  result=lagi::garilMultiReaction(flags|2,d);
  assert(result.leadFlags==(flags|2)&&result.nextMode==0);
  result=lagi::garilMultiReaction(q<<16,d);
  assert(result.leadFlags==(q<<16)&&result.nextMode==0);
 }
 for(std::uint16_t mask=0;mask<1024;++mask)for(unsigned lead=0;lead<2;++lead){
  auto r=lagi::garilMultiCompletionStep(90,lead,mask,true);
  bool ready=lead&&mask==1023;
  assert(r.remaining==(ready?89:90)&&r.signalPalette==ready&&!r.finished);
 }
 for(unsigned palette=0;palette<2;++palette){
  std::int16_t timer=90;
  for(int i=0;i<91;++i){auto r=lagi::garilMultiCompletionStep(timer,true,1023,palette);timer=r.remaining;assert(r.signalPalette==bool(palette));assert(r.finished==(i==90));}
  assert(timer==-1);
 }
 auto wrapped=lagi::garilMultiCompletionStep(-32768,true,1023,true);
 assert(wrapped.remaining==32767&&!wrapped.finished);
}
