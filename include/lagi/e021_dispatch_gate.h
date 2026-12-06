#pragma once
#include <string_view>
namespace lagi {
// Engine-thread handoff only. A queued status is not itself authorization.
// Retain the manager identity across the native owner's two deletion passes.
enum class E021DispatchPhase {Idle,Pending,Released,Entered,Retired,Following,Failed};
class E021DispatchGate {
    const void* manager_{};
    E021DispatchPhase phase_{E021DispatchPhase::Idle};
    bool at(const void* manager,E021DispatchPhase p)const{return manager&&manager==manager_&&phase_==p;}
public:
    E021DispatchPhase phase()const{return phase_;}
    bool queue(const void* manager){
        if(!manager||phase_!=E021DispatchPhase::Idle)return false;
        manager_=manager;phase_=E021DispatchPhase::Pending;return true;
    }
    bool release(const void* manager,bool battleRetired,bool overlayRetired,bool victory,bool storyBit){
        if(!at(manager,E021DispatchPhase::Pending)||!battleRetired||!overlayRetired||!victory||!storyBit)return false;
        phase_=E021DispatchPhase::Released;return true;
    }
    bool pending(const void* manager)const{return at(manager,E021DispatchPhase::Pending);}
    bool released(const void* manager)const{return at(manager,E021DispatchPhase::Released);}
    bool enter(const void* manager,int town,int sub,std::string_view name){
        if(!released(manager))return false;
        if(town!=9||sub!=0||name!="TWN_E021.PRG"){phase_=E021DispatchPhase::Failed;return false;}
        phase_=E021DispatchPhase::Entered;return true;
    }
    bool entered(const void* manager)const{return at(manager,E021DispatchPhase::Entered);}
    bool fail(const void* manager){
        if(!manager||manager!=manager_||phase_==E021DispatchPhase::Following)return false;
        phase_=E021DispatchPhase::Failed;return true;
    }
    bool retire(const void* manager){
        if(!at(manager,E021DispatchPhase::Entered))return false;
        phase_=E021DispatchPhase::Retired;return true;
    }
    bool retired(const void* manager)const{return at(manager,E021DispatchPhase::Retired);}
    bool following(const void* manager){
        if(!retired(manager))return false;
        phase_=E021DispatchPhase::Following;return true;
    }
};
inline E021DispatchGate e021DispatchGate;
}
