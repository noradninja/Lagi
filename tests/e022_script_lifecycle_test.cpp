#include "lagi/e022_script_lifecycle.h"
#include <cassert>
#include <iostream>
int main(){
    lagi::E022ScriptLifecycle s;int owner{},overlay{},foreign{};bool fault=true;
    assert(!s.accept(&owner,&overlay,0x060542a0,true,true));
    assert(s.begin(&owner,&overlay)&&!s.begin(&owner,&overlay));
    assert(!s.observe(&foreign,&overlay,-1)&&s.running(&owner,&overlay));
    assert(s.observe(&owner,&overlay,0)&&s.observe(&owner,&overlay,30));
    assert(!s.accept(&owner,&overlay,0x0605429c,true,true)&&s.fault(&owner));
    assert(!s.accept(&owner,&overlay,0x060542a0,true,true));assert(s.retire(&owner,fault)&&fault);
    for(int i=0;i<2;++i){assert(s.begin(&owner,&overlay));assert(!s.accept(&owner,&overlay,0x060542a0,i==0,i==1));assert(s.retire(&owner,fault)&&fault);}
    assert(s.begin(&owner,&overlay));assert(!s.observe(&owner,&overlay,-1));assert(!s.running(&owner,&overlay));assert(s.retire(&owner,fault)&&fault);
    assert(s.begin(&owner,&overlay));assert(s.accept(&owner,&overlay,0x060542a0,true,true));assert(!s.running(&owner,&overlay)&&s.accepted(&owner));
    assert(!s.accept(&owner,&overlay,0x060542a0,true,true));assert(!s.retire(&foreign,fault));assert(s.retire(&owner,fault)&&!fault);
    assert(s.begin(&owner,&overlay));assert(s.accept(&owner,&overlay,0x060542a0,true,true));assert(s.report(&owner)&&!s.accepted(&owner));assert(s.retire(&owner,fault)&&fault);
    std::cout<<"E022 script acceptance and fault lifecycle: PASS\n";
}
