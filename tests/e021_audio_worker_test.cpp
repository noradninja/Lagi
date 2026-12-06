// Compile the actual worker/producer adapters against a controlled native
// command mailbox, sequence loader, PCM owner and SPSC event queue.
#include "lagi/native_e021_audio.h"
#include "lagi/e021_audio_exit.h"
#include <cassert>
#include <deque>
#include <vector>
#include <array>
using u8=unsigned char;
enum class AudioEventType {Sound,E021Prepare,E021StartSound,E021ExitRamp,E021Retire};
struct AudioEvent {AudioEventType type=AudioEventType::Sound;int a=0,b=0,c=0,d=0;std::uint32_t generation=0;};
static std::deque<AudioEvent> events;
static bool full=false;
static std::atomic<bool> g_audioWorkerRunning{true};
static bool push_audio_event(const AudioEvent& event){if(full)return false;events.push_back(event);return true;}
static bool g_scspInitialized=true;
static int g_sequenceNumber=-1,g_loadingState=-1,active=-1;
static std::atomic<int> g_readySoundSequence{-1};
static std::vector<int> loads,g_pendingSounds;
static std::vector<std::array<int,4>> g_commands;
static unsigned timing=0;
static bool allowSound=true;
struct PCM{bool running=false;bool active()const{return running;}} g_cutscenePCM;
static unsigned m68k_read_memory_8(unsigned a){assert(a==0x4e0);return timing;}
static void worker_load_banks(int seq,int mode){assert(mode==0);loads.push_back(seq);g_sequenceNumber=seq;g_readySoundSequence=-1;g_loadingState=seq<0?-1:0;active=-1;}
static void service_pending_sounds(){g_pendingSounds.clear();}
static int find_active_sound(int id){assert(id==100);return active;}
struct PendingSound{int id,bank,volume,arg;};
static void queue_command(u8 a,u8 b,u8 c,u8 d){g_commands.push_back({a,b,c,d});}
static void submit_sound_request(PendingSound s){assert(s.id==100&&s.bank==1&&s.volume==127&&s.arg==0);if(allowSound){queue_command(1,1,1,1);active=1;}}
#include "../src/integration/lagi_e021_audio_worker.inc"
#include "../src/integration/lagi_e021_audio_producer.inc"
using P=lagi::E021AudioPhase;
static void dispatch(){assert(!events.empty());auto e=events.front();events.pop_front();execute_e021_audio_event(e);}
static void drain(){g_commands.clear();timing=0;service_e021_audio_ack();}
int main(){
    assert(!lagiQueueE021StartSound(1)&&!lagiQueueE021ExitRamp(1,2));
    assert(lagiQueueE021PrepareAudio(1)&&lagiE021AudioPhase(1)==P::Preparing);
    service_e021_audio_ack();assert(lagiE021AudioPhase(1)==P::Preparing);
    dispatch();assert((loads==std::vector<int>{-1,10}));service_e021_audio_ack();assert(lagiE021AudioPhase(1)==P::Preparing);
    g_loadingState=-1;g_readySoundSequence=10;timing=0x80;service_e021_audio_ack();assert(lagiE021AudioPhase(1)==P::Preparing);
    drain();assert(lagiE021AudioPhase(1)==P::Ready);
    full=true;assert(!lagiQueueE021StartSound(1)&&lagiE021AudioPhase(1)==P::Ready);full=false;
    assert(lagiQueueE021StartSound(1)&&!lagiQueueE021StartSound(1));
    execute_e021_audio_event({AudioEventType::E021StartSound,0,0,0,0,2});assert(active<0);
    dispatch();assert(active==1&&g_commands.size()==1);service_e021_audio_ack();assert(lagiE021AudioPhase(1)==P::Starting);
    g_commands.clear();timing=0x80;service_e021_audio_ack();assert(lagiE021AudioPhase(1)==P::Starting);
    drain();assert(lagiE021AudioPhase(1)==P::Started&&!lagiQueueE021RetireAudio(1,true));
    assert(!lagiQueueE021ExitRamp(1,3)&&lagiQueueE021ExitRamp(1,2));dispatch();assert(g_commands.size()==8);
    for(unsigned i=0;i<8;++i)assert((g_commands[i]==std::array<int,4>{5,7-int(i),0,2}));
    service_e021_audio_ack();assert(lagiE021AudioPhase(1)==P::Ramping);drain();assert(lagiE021AudioPhase(1)==P::Ramped);
    assert(lagiQueueE021RetireAudio(1,true)&&!lagiQueueE021PrepareAudio(2));dispatch();
    g_cutscenePCM.running=true;service_e021_audio_ack();assert(lagiE021AudioPhase(1)==P::Retiring);
    g_cutscenePCM.running=false;service_e021_audio_ack();assert(lagiE021AudioPhase(1)==P::Retired);
    assert(lagiQueueE021PrepareAudio(2));execute_e021_audio_event({AudioEventType::E021ExitRamp,2,0,0,0,1});assert(g_commands.empty());
    dispatch();drain();assert(lagiE021AudioPhase(2)==P::Ready&&loads.size()==2);
    active=-1;allowSound=false;assert(lagiQueueE021StartSound(2));dispatch();assert(lagiE021AudioPhase(2)==P::Failed&&!lagiQueueE021RetireAudio(2,true));
    assert(lagiQueueE021RetireAudio(2,false));dispatch();drain();assert(lagiE021AudioPhase(2)==P::Retired);
    full=true;assert(!lagiQueueE021PrepareAudio(3)&&lagiE021AudioPhase(3)==P::Failed);full=false;
    assert(lagiQueueE021RetireAudio(3,false));dispatch();drain();assert(lagiE021AudioPhase(3)==P::Retired);
    g_audioWorkerRunning=false;assert(!lagiQueueE021PrepareAudio(4)&&lagiE021AudioPhase(4)==P::Idle);
}
