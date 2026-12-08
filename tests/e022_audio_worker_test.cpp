#include "lagi/native_e022_audio.h"
#include <cassert>
#include <deque>
#include <iostream>
#include <vector>
using E021Phase=lagi::E021AudioPhase;
enum class AudioEventType{Sound,E022Prepare,E022Start,E022Retire};
struct AudioEvent{AudioEventType type=AudioEventType::Sound;std::uint32_t generation{};};
struct PendingSound{int sound,bank,volume,arg;};
static AudioEvent g_e021PendingAck;
static std::deque<AudioEvent> fifo;static bool queueOK=true,worker=true,g_scspInitialized=true;
static int g_loadingState=-1,g_sequenceNumber=-1,activeSound=-1;
static std::atomic<int> g_readySoundSequence{-1};
static std::vector<int> loads,g_commands,g_pendingSounds;
static unsigned mailbox{},soundStarts{};
static struct{bool running{};bool active()const{return running;}}g_cutscenePCM;
static bool lagiE021AudioWorkerAvailable(){return worker;}
static bool push_audio_event(const AudioEvent& e){if(!queueOK)return false;fifo.push_back(e);return true;}
static void worker_load_banks(int bank,int mode){assert(mode==0);loads.push_back(bank);g_sequenceNumber=bank;g_readySoundSequence=-1;g_loadingState=bank<0?-1:0;}
static void service_pending_sounds(){g_pendingSounds.clear();}
static void submit_sound_request(PendingSound s){assert(s.sound==100&&s.bank==1&&s.volume==127&&!s.arg);++soundStarts;activeSound=s.sound;g_commands.push_back(1);}
static int find_active_sound(int n){return activeSound==n?0:-1;}
static unsigned m68k_read_memory_8(unsigned a){assert(a==0x4e0);return mailbox;}
#include "../src/integration/lagi_e022_audio_worker.inc"
#include "../src/integration/lagi_e022_audio_producer.inc"
static void dispatch(){assert(!fifo.empty());auto e=fifo.front();fifo.pop_front();execute_e022_audio_event(e);}
int main(){using P=E021Phase;
    assert(!lagiQueueE022StartAudio(1));assert(lagiQueueE022PrepareAudio(1));assert(lagiE022AudioPhase(1)==P::Preparing);service_e022_audio_ack();assert(lagiE022AudioPhase(1)==P::Preparing);
    dispatch();assert((loads==std::vector<int>{-1,0x45}));service_e022_audio_ack();assert(lagiE022AudioPhase(1)==P::Preparing);
    g_loadingState=-1;g_readySoundSequence=0x45;mailbox=0x80;service_e022_audio_ack();assert(lagiE022AudioPhase(1)==P::Preparing);mailbox=0;service_e022_audio_ack();assert(lagiE022AudioPhase(1)==P::Ready);
    queueOK=false;assert(!lagiQueueE022StartAudio(1)&&lagiE022AudioPhase(1)==P::Ready);queueOK=true;assert(lagiQueueE022StartAudio(1)&&!lagiQueueE022StartAudio(1));dispatch();service_e022_audio_ack();assert(lagiE022AudioPhase(1)==P::Starting&&soundStarts==1);g_commands.clear();service_e022_audio_ack();assert(lagiE022AudioPhase(1)==P::Started);
    assert(lagiQueueE022RetireAudio(1,true));dispatch();g_cutscenePCM.running=true;service_e022_audio_ack();assert(lagiE022AudioPhase(1)==P::Retiring);g_cutscenePCM.running=false;service_e022_audio_ack();assert(lagiE022AudioPhase(1)==P::Retired);
    assert(lagiQueueE022PrepareAudio(2));dispatch();g_loadingState=-1;g_readySoundSequence=10;service_e022_audio_ack();assert(lagiE022AudioPhase(2)==P::Failed&&!lagiQueueE022RetireAudio(2,true));assert(lagiQueueE022RetireAudio(2,false));dispatch();service_e022_audio_ack();assert(lagiE022AudioPhase(2)==P::Retired);
    queueOK=false;assert(!lagiQueueE022PrepareAudio(3)&&lagiE022AudioPhase(3)==P::Failed);queueOK=true;assert(lagiQueueE022RetireAudio(3,false));dispatch();service_e022_audio_ack();assert(lagiE022AudioPhase(3)==P::Retired);
    worker=false;assert(!lagiQueueE022PrepareAudio(4));assert(lagiE022AudioPhase(4)==P::Idle);assert(fifo.empty());std::cout<<"E022 native audio worker fence: PASS\n";
}
