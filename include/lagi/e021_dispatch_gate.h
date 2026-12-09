#pragma once
#include <string_view>
namespace lagi {
// Engine-thread handoff only. A queued status is not itself authorization.
// Retain the manager identity across the native owner's two deletion passes.
enum class E021DispatchPhase {Idle,Pending,Released,Entered,Retired,Following,Failed,E022Released,E022Entered,E022Owned,E022Failed,E022Retired,E022CampQueued};
class E021DispatchGate {
    const void* manager_{};
    const void* e022Owner_{};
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
        if(!manager||manager!=manager_||phase_==E021DispatchPhase::Following||
           phase_==E021DispatchPhase::E022Released||phase_==E021DispatchPhase::E022Entered||
           phase_==E021DispatchPhase::E022Owned||phase_==E021DispatchPhase::E022Failed||phase_==E021DispatchPhase::E022Retired||phase_==E021DispatchPhase::E022CampQueued)return false;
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
    // E.3K.2: contract only. The native loader remains held until its
    // scene services exist. Callers must establish scheduler facts on the
    // engine thread; a status byte or an unlinked owner alone is insufficient.
    bool releaseE022(const void* manager,int current,int next,bool managerIdle,bool overlayRetired){
        if(!at(manager,E021DispatchPhase::Following)||current!=0x0c||next!=0x0d||
           !managerIdle||!overlayRetired)return false;
        phase_=E021DispatchPhase::E022Released;return true;
    }
    bool releasedE022(const void* manager)const{return at(manager,E021DispatchPhase::E022Released);}
    bool enterE022(const void* manager,int current,int town,int sub,std::string_view name){
        if(!at(manager,E021DispatchPhase::E022Released))return false;
        if(current!=0x0d||town!=0x0a||sub!=0||name!="TWN_E022.PRG"){
            phase_=E021DispatchPhase::E022Failed;return false;
        }
        phase_=E021DispatchPhase::E022Entered;return true;
    }
    bool bindE022Owner(const void* manager,const void* owner,bool directChild,bool childless){
        if(!at(manager,E021DispatchPhase::E022Entered))return false;
        if(!owner||owner==manager||!directChild||!childless){
            phase_=E021DispatchPhase::E022Failed;return false;
        }
        e022Owner_=owner;phase_=E021DispatchPhase::E022Owned;return true;
    }
    bool ownsE022(const void* manager,const void* owner)const{
        return owner&&owner==e022Owner_&&at(manager,E021DispatchPhase::E022Owned);
    }
    // Only the concrete owner's disposer may report actual unlink after the
    // successful child/worker/resource retirement and authorized Delete.
    bool retireE022(const void* manager,const void* owner,bool unlinked,bool managerIdle){
        if(!ownsE022(manager,owner)||!unlinked||!managerIdle)return false;
        e022Owner_=nullptr;phase_=E021DispatchPhase::E022Retired;return true;
    }
    bool retiredE022(const void* manager)const{return at(manager,E021DispatchPhase::E022Retired);}
    bool queueE022Camp(const void* manager,int current,int next,bool managerIdle){
        if(!retiredE022(manager)||current!=0x0d||next||!managerIdle)return false;
        phase_=E021DispatchPhase::E022CampQueued;return true;
    }
    bool e022CampQueued(const void* manager)const{return at(manager,E021DispatchPhase::E022CampQueued);}
    // A failed admission cannot be retried or used to manufacture completion.
    bool failE022(const void* manager){
        if(!at(manager,E021DispatchPhase::E022Released)&&!at(manager,E021DispatchPhase::E022Entered)&&
           !at(manager,E021DispatchPhase::E022Owned))return false;
        phase_=E021DispatchPhase::E022Failed;e022Owner_=nullptr;return true;
    }
};
inline E021DispatchGate e021DispatchGate;
}
