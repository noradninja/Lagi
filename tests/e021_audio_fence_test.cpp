#include "lagi/e021_audio_fence.h"
#include <cassert>
#include <thread>
#include <initializer_list>
using namespace lagi;
using P=E021AudioPhase;
int main(){
    E021AudioFence f;
    assert(!f.begin(0)&&!f.begin(E021AudioFence::maxGeneration+1));
    unsigned events=0;auto queue=[&]{++events;return true;};auto full=[](){return false;};
    for(std::uint32_t g=1;g<=100;++g){
        assert(f.begin(g)&&!f.begin(g+1)&&f.state(g)==P::Preparing);
        assert(!f.acknowledge(g-1,P::Preparing,true)&&!f.request(g,P::Ready,P::Starting,queue));
        assert(f.acknowledge(g,P::Preparing,true)&&!f.acknowledge(g,P::Preparing,true));
        assert(!f.request(g,P::Ready,P::Starting,full)&&f.state(g)==P::Ready);
        assert(f.request(g,P::Ready,P::Starting,queue)&&f.state(g)==P::Starting);
        assert(!f.request(g,P::Starting,P::Retiring,queue)&&!f.request(g,P::Ready,P::Starting,queue));
        assert(f.acknowledge(g,P::Starting,true)&&f.request(g,P::Started,P::Ramping,queue));
        assert(f.acknowledge(g,P::Ramping,true)&&!f.request(g,P::Ramped,P::Retiring,full));
        assert(f.request(g,P::Ramped,P::Retiring,queue)&&!f.begin(g+1));
        assert(f.acknowledge(g,P::Retiring,true)&&f.state(g)==P::Retired&&!f.begin(g));
    }
    assert(events==300);
    for(std::uint32_t g=101;g<=103;++g){
        assert(f.begin(g));auto p=P::Preparing;
        if(g>=102){assert(f.acknowledge(g,p,true)&&f.request(g,P::Ready,P::Starting,queue));p=P::Starting;}
        if(g==103){assert(f.acknowledge(g,p,true)&&f.request(g,P::Started,P::Ramping,queue));p=P::Ramping;}
        assert(f.acknowledge(g,p,false)&&f.state(g)==P::Failed);
        assert(f.request(g,P::Failed,P::Retiring,queue)&&f.acknowledge(g,P::Retiring,true));
    }
    for(unsigned flags=0;flags<32;++flags){
        assert(e021AudioDrainReady(flags&1,flags&2?-1:0,flags&4,flags&8,flags&16?0:0x80)==(flags==31));
    }
    // Exercise release/acquire publication across real producer/consumer threads.
    E021AudioFence concurrent;
    std::atomic<unsigned> executed{0};
    std::thread worker([&]{for(unsigned g=1;g<=1000;++g){
        for(auto p:{P::Preparing,P::Starting,P::Ramping,P::Retiring}){
            while(concurrent.state(g)!=p)std::this_thread::yield();
            executed.fetch_add(1,std::memory_order_relaxed);assert(concurrent.acknowledge(g,p,true));
        }
    }});
    for(unsigned g=1;g<=1000;++g){
        assert(concurrent.begin(g));
        while(concurrent.state(g)!=P::Ready)std::this_thread::yield();
        assert(concurrent.request(g,P::Ready,P::Starting,queue));
        while(concurrent.state(g)!=P::Started)std::this_thread::yield();
        assert(concurrent.request(g,P::Started,P::Ramping,queue));
        while(concurrent.state(g)!=P::Ramped)std::this_thread::yield();
        assert(concurrent.request(g,P::Ramped,P::Retiring,queue));
        while(concurrent.state(g)!=P::Retired)std::this_thread::yield();
        assert(executed.load(std::memory_order_relaxed)==g*4);
    }
    worker.join();
}
