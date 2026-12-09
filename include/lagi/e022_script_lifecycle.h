#pragma once
#include <cstdint>
namespace lagi {
// Engine-thread script ownership. Acceptance is distinct from retirement.
class E022ScriptLifecycle {
    const void* owner_{},*overlay_{};
    bool fault_{},accepted_{};
public:
    bool begin(const void* owner,const void* overlay){
        if(owner_||!owner||!overlay)return false;
        owner_=owner;overlay_=overlay;return true;
    }
    bool owns(const void* owner,const void* overlay)const{return owner&&owner==owner_&&overlay&&overlay==overlay_;}
    bool running(const void* owner,const void* overlay)const{return owns(owner,overlay)&&!fault_&&!accepted_;}
    bool report(const void* owner){if(!owner||owner!=owner_)return false;fault_=true;return true;}
    bool observe(const void* owner,const void* overlay,int result){
        if(!running(owner,overlay))return false;
        if(result<0){report(owner);return false;}
        return true;
    }
    bool accept(const void* owner,const void* overlay,std::uint32_t pc,bool controlComplete,bool streamComplete){
        if(!running(owner,overlay))return false;
        if(pc!=0x060542a0||!controlComplete||!streamComplete){report(owner);return false;}
        accepted_=true;return true;
    }
    bool accepted(const void* owner)const{return owner&&owner==owner_&&accepted_&&!fault_;}
    bool fault(const void* owner)const{return owner&&owner==owner_&&fault_;}
    bool retire(const void* owner,bool& fault){if(!owner||owner!=owner_)return false;fault=fault_||!accepted_;*this={};return true;}
};
inline E022ScriptLifecycle e022ScriptLifecycle;
}
