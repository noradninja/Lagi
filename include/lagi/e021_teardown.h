#pragma once
#include "lagi/e021_audio_fence.h"
namespace lagi {
enum class E021TeardownPhase {Idle,CloseStream,StopChildren,WaitChildren,Audio,Resources,Receipt,Done};
enum class E021TeardownResult {Waiting,Blocked,Succeeded,Failed};
// Pump only from the live scene owner's Update, never from Delete. The
// scheduler performs Delete and unlink in distinct passes. Each service
// returning false must be retry-safe and must not publish partial success.
class E021Teardown {
    E021TeardownPhase phase_{E021TeardownPhase::Idle};
    bool success_{},retireQueued_{},audioAdmitted_{};
public:
    E021TeardownPhase phase()const{return phase_;}
    bool begin(bool accepted,bool assembled,bool audioAdmitted){
        if(phase_!=E021TeardownPhase::Idle)return false;
        success_=accepted&&assembled&&audioAdmitted;audioAdmitted_=audioAdmitted;
        phase_=E021TeardownPhase::CloseStream;return true;
    }
    void fault(){success_=false;}
    template<class Services>E021TeardownResult tick(Services& s){
        using P=E021TeardownPhase;using A=E021AudioPhase;using R=E021TeardownResult;
        switch(phase_){
        case P::Idle:return R::Blocked;
        case P::CloseStream:
            if(!s.closeStream())return R::Blocked;
            phase_=P::StopChildren;return R::Waiting;
        case P::StopChildren:
            if(!s.stopChildren())return R::Blocked;
            phase_=P::WaitChildren;return R::Waiting;
        case P::WaitChildren:
            if(!s.childrenUnlinked())return R::Waiting;
            phase_=P::Audio;return R::Waiting;
        case P::Audio:{
            if(!audioAdmitted_){phase_=P::Resources;return R::Waiting;}
            const auto a=s.audioPhase();
            if(a==A::Failed)success_=false;
            if(!s.workerAvailable()) {success_=false;return R::Blocked;}
            if(a==A::Idle){success_=false;return R::Blocked;}
            if(a==A::Retired){
                if(!retireQueued_){success_=false;return R::Blocked;}
                phase_=P::Resources;return R::Waiting;
            }
            if(a==A::Preparing||a==A::Starting||a==A::Ramping||a==A::Retiring)return R::Waiting;
            if(retireQueued_){success_=false;return R::Blocked;}
            if(success_&&a!=A::Ramped){success_=false;}
            if(s.queueRetire(success_))retireQueued_=true;
            return R::Waiting;
        }
        case P::Resources:
            if(!s.childrenUnlinked()||!s.releaseResources())return R::Blocked;
            phase_=P::Receipt;return R::Waiting;
        case P::Receipt:
            if(!s.retireReceipt())return R::Blocked;
            phase_=P::Done;return success_?R::Succeeded:R::Failed;
        case P::Done:return success_?R::Succeeded:R::Failed;
        }
        return R::Blocked;
    }
};
}
