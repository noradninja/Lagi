#pragma once
#include "lagi/e021_scene_receipt.h"
namespace lagi {
// The native stream callbacks run synchronously on the town task thread.
// No worker callback may use this pointer-only interface. Other children
// must retain the explicit entry token for fault/cancellation reporting.
class E021NativePlayback {
    E021SceneReceipt receipt_;
    E021SceneToken entry_{}, streamToken_{};
    const void* stream_{};
    bool owns(const void* owner) const {return owner&&owner==entry_.owner;}
    bool bound(const void* stream) const {return stream&&stream==stream_;}
public:
    E021SceneToken begin(const void* owner){
        auto t=receipt_.begin(owner);if(t.owner)entry_=t;return t;
    }
    E021ScenePhase phase() const {return receipt_.phase();}
    bool hasAttachedStream() const {return stream_!=nullptr;}
    E021SceneToken tokenForOwner(const void* owner) const {return owns(owner)?entry_:E021SceneToken{};}
    bool canAttach(const void* owner) const {return owns(owner)&&phase()==E021ScenePhase::entering;}
    bool requestAttach(const void* owner){
        if(canAttach(owner))return true;
        if(owns(owner))receipt_.fail(entry_);
        return false;
    }
    bool attach(const void* owner,const void* stream,int state){
        if(!canAttach(owner))return false;
        if(state!=2||!receipt_.attach(entry_,stream)){receipt_.fail(entry_);return false;}
        stream_=stream;streamToken_=entry_;return true;
    }
    bool fail(E021SceneToken token){return receipt_.fail(token);}
    bool cancel(E021SceneToken token){return receipt_.cancel(token);}
    void error(const void* stream){if(bound(stream))receipt_.fail(streamToken_);}
    void skip(const void* stream){if(bound(stream))receipt_.cancel(streamToken_);}
    void naturalEnd(const void* stream,int state,unsigned size,unsigned total,unsigned consumed,unsigned frontier,unsigned frame){
        if(!bound(stream))return;
        if(state!=4||size!=5850808||total!=6900){error(stream);return;}
        receipt_.naturalEnd(streamToken_,stream,consumed,frontier,frame);
    }
    void beforeStop(const void* stream){
        if(!bound(stream))return;
        receipt_.close(streamToken_,stream);stream_=nullptr;streamToken_={};
    }
    bool acceptScript(const void* owner){return owns(owner)&&receipt_.accept(entry_);}
    bool retire(E021SceneToken token){
        if(!receipt_.retire(token))return false;
        entry_={};return true;
    }
};
// One process-wide receipt, shared by the generated town script/stream TUs.
// Entry and retirement are intentionally not wired until the town owner exists.
inline E021NativePlayback e021NativePlayback;
}
