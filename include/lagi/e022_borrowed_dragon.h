#pragma once
#include <cstddef>
namespace lagi {
// Engine-thread contract for type-3 entity slot zero. No allocation, freeing,
// scheduler mutation or dereferencing of borrowed pointers happens here.
class E022BorrowedDragon {
public:
    enum class Phase { idle, bound, detached, finishRequested, retired, failed };
    struct Identity {
        const void* scene{};
        const void* stream{};
        const void* child{};
        const void* model{};
    };
private:
    Identity id_{};
    Phase phase_{Phase::idle};
    bool matches(Identity x)const{
        return x.scene&&x.scene==id_.scene&&x.stream==id_.stream&&
               x.child==id_.child&&x.model==id_.model;
    }
public:
    Phase phase()const{return phase_;}
    // The native type-3 decoder uses a do/while and reads 12 bytes per bone.
    static bool poseFits(unsigned bones,std::size_t capacity,std::size_t payload){
        return bones!=0&&bones<=32&&capacity>=bones&&payload==384;
    }
    bool bind(Identity x,const void* persistentModel,unsigned bones,std::size_t capacity,
              bool directResourceChild,bool slotEmpty,bool npcEmpty){
        if(phase_!=Phase::idle)return false;
        if(!x.scene||!x.stream||!x.child||!x.model||x.model!=persistentModel||
           x.child==x.scene||x.child==x.stream||x.child==x.model||
           !directResourceChild||!slotEmpty||!npcEmpty||!poseFits(bones,capacity,384))return false;
        id_=x;phase_=Phase::bound;return true;
    }
    bool canDecode(Identity x,unsigned bones,std::size_t capacity,std::size_t payload)const{
        return phase_==Phase::bound&&matches(x)&&poseFits(bones,capacity,payload);
    }
    // Only acknowledge actual slot removal while the stream is still alive.
    // Stop decoding before clearing the slot; never free the persistent model.
    bool detached(Identity x,bool decoderStopped,bool slotCleared,bool streamLive){
        if(phase_!=Phase::bound||!matches(x)||!decoderStopped||!slotCleared||!streamLive)return false;
        phase_=Phase::detached;return true;
    }
    bool finishRequested(Identity x,bool childMarked){
        if(phase_!=Phase::detached||!matches(x)||!childMarked)return false;
        phase_=Phase::finishRequested;return true;
    }
    // Called with captured identity values, not a dereference of dead objects.
    bool retire(Identity x,bool childUnlinked,bool npcReleased,const void* persistentModel){
        if(phase_!=Phase::finishRequested||!matches(x)||!childUnlinked||!npcReleased||
           persistentModel!=id_.model)return false;
        phase_=Phase::retired;id_={};return true;
    }
    // Unexpected loss is terminal for successful scene completion, but does
    // not discharge the native owner's obligation to clean up resources.
    bool fail(Identity x){
        if(!matches(x)||phase_==Phase::idle||phase_==Phase::retired||phase_==Phase::failed)return false;
        phase_=Phase::failed;return true;
    }
};
}
