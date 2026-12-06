#pragma once
#include <cstdint>
#include <limits>
namespace lagi {
// Main task thread only. A token is captured by each child at creation;
// never reconstruct it from the currently active scene on callback.
struct E021SceneToken {
    const void* owner{};
    std::uint64_t generation{};
};
enum class E021ScenePhase { idle, entering, playing, complete, closed, accepted, failed, cancelled };
class E021SceneReceipt {
    E021SceneToken token_{};
    const void* stream_{};
    E021ScenePhase phase_{E021ScenePhase::idle};
    bool matches(E021SceneToken t) const {
        return t.owner && t.owner==token_.owner && t.generation==token_.generation;
    }
public:
    E021SceneReceipt()=default;
    E021SceneReceipt(const E021SceneReceipt&)=delete;
    E021SceneReceipt& operator=(const E021SceneReceipt&)=delete;
    E021ScenePhase phase() const {return phase_;}
    E021SceneToken begin(const void* owner){
        if(!owner||phase_!=E021ScenePhase::idle||token_.generation==std::numeric_limits<std::uint64_t>::max())return {};
        token_={owner,token_.generation+1};phase_=E021ScenePhase::entering;return token_;
    }
    bool attach(E021SceneToken t,const void* stream){
        if(!matches(t)||!stream||phase_!=E021ScenePhase::entering)return false;
        stream_=stream;phase_=E021ScenePhase::playing;return true;
    }
    bool fail(E021SceneToken t){
        if(!matches(t)||phase_==E021ScenePhase::accepted||phase_==E021ScenePhase::cancelled)return false;
        phase_=E021ScenePhase::failed;return true;
    }
    // Call only from the natural playback terminal path BEFORE stop/cleanup
    // can synthesize final frame/state. EOF and the authored clock are both required.
    bool naturalEnd(E021SceneToken t,const void* stream,unsigned consumed,unsigned frontier,unsigned frame){
        if(!matches(t)||!stream||stream!=stream_||phase_!=E021ScenePhase::playing)return false;
        if(consumed!=5850808||frontier!=6898||frame!=6900){fail(t);return false;}
        phase_=E021ScenePhase::complete;return true;
    }
    // Must be invoked before shared stop mutates counters or drops identity.
    bool close(E021SceneToken t,const void* stream){
        if(!matches(t)||!stream||stream!=stream_)return false;
        stream_=nullptr;
        if(phase_==E021ScenePhase::complete){phase_=E021ScenePhase::closed;return true;}
        if(phase_==E021ScenePhase::playing)phase_=E021ScenePhase::cancelled;
        return false;
    }
    // Only the authored script termination callback may request acceptance.
    bool accept(E021SceneToken t){
        if(!matches(t)||phase_!=E021ScenePhase::closed)return false;
        phase_=E021ScenePhase::accepted;return true;
    }
    bool cancel(E021SceneToken t){
        if(!matches(t)||phase_==E021ScenePhase::accepted||phase_==E021ScenePhase::failed)return false;
        phase_=E021ScenePhase::cancelled;return true;
    }
    // Entry owner calls this only after all children/stream resources retire.
    bool retire(E021SceneToken t){
        if(!matches(t)||stream_||(phase_!=E021ScenePhase::accepted&&phase_!=E021ScenePhase::failed&&phase_!=E021ScenePhase::cancelled))return false;
        token_.owner=nullptr;phase_=E021ScenePhase::idle;return true;
    }
};
}
