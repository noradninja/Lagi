#pragma once
#include <atomic>
#include <cstdint>
namespace lagi {
enum class E021AudioPhase:std::uint32_t {Idle,Preparing,Ready,Starting,Started,Ramping,Ramped,Retiring,Retired,Failed};
// Single game-thread producer, single audio-worker consumer. Pack the phase
// and scene generation into one 32-bit publication (Vita ARM atomic width).
// Never wrap or reuse a generation; a stale event/ack cannot change a new scene.
class E021AudioFence {
    std::atomic<std::uint32_t> value_{0};
    static constexpr std::uint32_t word(std::uint32_t generation,E021AudioPhase phase){return (generation<<4)|static_cast<std::uint32_t>(phase);}
    static constexpr E021AudioPhase phase(std::uint32_t value){return static_cast<E021AudioPhase>(value&15u);}
public:
    static constexpr std::uint32_t maxGeneration=0x0fffffffu;
    E021AudioPhase state(std::uint32_t generation) const {
        const auto v=value_.load(std::memory_order_acquire);
        return generation&&generation==(v>>4)?phase(v):E021AudioPhase::Idle;
    }
    bool begin(std::uint32_t generation){
        const auto v=value_.load(std::memory_order_acquire);
        if(!generation||generation>maxGeneration||generation<=(v>>4)||
            (phase(v)!=E021AudioPhase::Idle&&phase(v)!=E021AudioPhase::Retired))return false;
        value_.store(word(generation,E021AudioPhase::Preparing),std::memory_order_release);return true;
    }
    // Publish the pending state before the queue publishes its event. A full
    // queue never published the event, so only that request may roll back.
    template<class Enqueue>bool request(std::uint32_t generation,E021AudioPhase from,E021AudioPhase to,Enqueue enqueue){
        if(!generation||generation>maxGeneration)return false;
        const bool legal=(from==E021AudioPhase::Ready&&to==E021AudioPhase::Starting)||
            (from==E021AudioPhase::Started&&to==E021AudioPhase::Ramping)||
            (to==E021AudioPhase::Retiring&&(from==E021AudioPhase::Ready||from==E021AudioPhase::Started||from==E021AudioPhase::Ramped||from==E021AudioPhase::Failed));
        if(!legal)return false;
        auto expected=word(generation,from);
        if(!value_.compare_exchange_strong(expected,word(generation,to),std::memory_order_acq_rel))return false;
        if(enqueue())return true;
        expected=word(generation,to);
        value_.compare_exchange_strong(expected,word(generation,from),std::memory_order_acq_rel);return false;
    }
    // The worker calls this only after execution and the corresponding drain
    // observation, or a permanent failure. No queue admission is an ack.
    bool acknowledge(std::uint32_t generation,E021AudioPhase pending,bool success){
        if(!generation||generation>maxGeneration)return false;
        E021AudioPhase next;
        switch(pending){
        case E021AudioPhase::Preparing:next=E021AudioPhase::Ready;break;
        case E021AudioPhase::Starting:next=E021AudioPhase::Started;break;
        case E021AudioPhase::Ramping:next=E021AudioPhase::Ramped;break;
        case E021AudioPhase::Retiring:next=E021AudioPhase::Retired;break;
        default:return false;
        }
        auto expected=word(generation,pending);
        return value_.compare_exchange_strong(expected,word(generation,success?next:E021AudioPhase::Failed),std::memory_order_acq_rel);
    }
};
// Mailbox bit7 is the driver's outstanding command batch, not a claim that
// an audible sample or the authored fade duration has completed.
inline bool e021AudioDrainReady(bool initialized,int loading,bool commandsEmpty,bool pendingSoundsEmpty,unsigned timing){
    return initialized&&loading<0&&commandsEmpty&&pendingSoundsEmpty&&!(timing&0x80u);
}
}
