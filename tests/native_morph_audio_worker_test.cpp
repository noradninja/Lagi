#include "lagi/native_morph_sound.h"
#include "lagi/native_morph_audio.h"
#include <atomic>
#include <cassert>
#include <cstdio>
#include <vector>
#include <array>
using s16=std::int16_t;
using P=lagi::MorphSoundPacket;
enum class AudioEventType { Sound,LoadBanks,StopBanks,FadeAll,BattleMark,PopSequence,CddaPlay,CddaStop,E021Prepare,E022Prepare,MorphBegin,MorphTrigger,MorphUpdate,MorphRelease,MorphRestore };
struct AudioEvent { AudioEventType type=AudioEventType::Sound;int a=0,b=0,c=0,d=0;std::uint32_t generation=0; };
std::atomic<std::uint32_t> g_morphCancelledThrough{0},g_morphAcquiredOwner{0};
std::atomic<bool> g_audioWorkerRunning{true};
std::array<std::atomic<int>,8> g_activeSoundIds{},g_activeSoundSequences{};
struct Active {int soundIndex=-1;short volume=0x80;bool stopped=false;};
std::array<Active,8> g_activeSounds{};
std::vector<P> g_commands;
std::vector<AudioEvent> events;
bool acceptEvent=true;
bool push_audio_event(const AudioEvent& e){if(!acceptEvent)return false;events.push_back(e);return true;}
int g_loadingState=-1,g_sequenceNumber=64;
bool g_sequence=true,g_morphPlayerReady=true,g_scspInitialized=true;
unsigned mailbox=0,fifoWrite=0,fifoRead=0;
unsigned m68k_read_memory_8(unsigned address){switch(address){case 0x4e0:return mailbox;case 0x8840:return fifoWrite;case 0x8842:return fifoRead;default:assert(false);return 0;}}
void queue_command(unsigned type,unsigned p1,unsigned p2,unsigned p3,unsigned p4){g_commands.push_back({static_cast<std::uint8_t>(type),static_cast<std::uint8_t>(p1),static_cast<std::uint8_t>(p2),static_cast<std::uint8_t>(p3),static_cast<std::uint8_t>(p4)});}
struct Config {int slot=-1;bool isNull()const{return slot<0;}Config operator+(int n)const{assert(n==3);return *this;}};
Config sound_config_for(s16 sound){return {sound==24?4:1};}
int readSaturnS8(Config c){return c.slot;}
unsigned pendingServices=0;
void service_pending_sounds(){++pendingServices;}
namespace lagi::platform::logging {template<class... T> void writef(T...){ }}
// Production includes; no transcribed worker or producer implementation.
#include "../src/integration/lagi_morph_audio_worker.inc"
#include "../src/integration/lagi_morph_audio_producer.inc"
static void ack(){g_commands.clear();mailbox=0;fifoRead=fifoWrite;}
static bool deliver(const AudioEvent& e){if(!service_morph_fence()||!morph_before_event(e))return false;if(is_morph_event(e.type))execute_morph_event(e);return true;}
static AudioEvent take(){assert(!events.empty());auto e=events.front();events.erase(events.begin());return e;}
int main(){
    g_activeSounds[4].soundIndex=24;g_activeSoundIds[4]=24;g_activeSoundSequences[4]=64;
    g_activeSounds[0].volume=73;
    const auto a=lagiBeginMorphSound();assert(a==1);
    auto begin=take();g_loadingState=4;assert(!deliver(begin));assert(g_commands.empty());
    g_loadingState=-1;assert(deliver(begin));assert(pendingServices==1&&g_commands.size()==9&&g_activeSoundIds[4]==-1&&g_activeSounds[4].stopped);
    lagiTriggerMorphSound(a,0,0);auto trigger=take();assert(!deliver(trigger));
    ack();mailbox=0x80;assert(!deliver(trigger));mailbox=0;fifoWrite=1;assert(!deliver(trigger));fifoRead=1;
    assert(deliver(trigger)&&g_commands.size()==6);ack();
    lagiUpdateMorphSound(a,2048,-2048);assert(deliver(take())&&g_commands.size()==4);
    for(int i=0;i<20;++i){lagiUpdateMorphSound(a,0,0);assert(deliver(take()));}assert(g_commands.size()==20);ack();
    lagiReleaseMorphSound(a);assert(deliver(take())&&g_commands.size()==2);ack();
    lagiRestoreMorphSound(a);assert(deliver(take())&&g_commands.size()==8&&g_commands[0].p2==73);
    for(auto s:g_activeSounds)assert(s.volume==0x80);
    AudioEvent load{AudioEventType::LoadBanks};assert(!deliver(load));ack();mailbox=0x80;assert(!deliver(load));mailbox=0;fifoWrite=2;assert(!deliver(load));fifoRead=2;assert(deliver(load));
    // A transition while active retires the old owner first and keeps the
    // transition at the ring head until the mailbox and internal FIFO drain.
    const auto b=lagiBeginMorphSound();assert(deliver(take()));ack();lagiTriggerMorphSound(b,0,0);assert(deliver(take()));ack();
    assert(!deliver(load)&&g_commands.size()==10&&g_morphSound.owner()==0);ack();assert(deliver(load));
    // Queue-full critical release cancels out of band; stale events cannot restart.
    const auto c=lagiBeginMorphSound();assert(deliver(take()));ack();lagiTriggerMorphSound(c,0,0);assert(deliver(take()));ack();
    acceptEvent=false;lagiUpdateMorphSound(c,0,0);assert(g_morphCancelledThrough==0);
    lagiReleaseMorphSound(c);assert(g_morphCancelledThrough==c);assert(!service_morph_fence()&&g_commands.size()==10);ack();assert(service_morph_fence());
    assert(deliver({AudioEventType::MorphBegin,0,0,0,0,c})&&g_morphSound.owner()==0&&g_commands.empty());
    acceptEvent=true;const auto d=lagiBeginMorphSound();assert(deliver(take()));ack();
    // New menu before previous restore: retire old owner before acquiring new.
    const auto e=lagiBeginMorphSound();auto reopen=take();assert(!deliver(reopen)&&g_commands.size()==10);ack();assert(deliver(reopen)&&g_morphSound.owner()==e);ack();
    lagiRestoreMorphSound(d);assert(deliver(take())&&g_morphSound.owner()==e&&g_commands.empty());
    // Ordinary SFX can proceed; an ordinary group4 replacement is fenced.
    assert(deliver({AudioEventType::Sound,1,1}));assert(!deliver({AudioEventType::Sound,24,1}));ack();assert(deliver({AudioEventType::Sound,24,1}));
    g_morphPlayerReady=false;lagiBeginMorphSound();assert(deliver(take())&&g_morphSound.owner()==0&&g_commands.empty());
    g_morphPlayerReady=true;g_loadingState=4;
    const auto f=lagiBeginMorphSound();auto waiting=take();assert(!deliver(waiting));
    lagiReleaseMorphSound(f);assert(g_morphCancelledThrough==f&&deliver(waiting)&&g_commands.empty());
    assert(deliver(load)); // cancelled pending begin cannot block a later load
    puts("PASS morph worker delivery, cancellation, FIFO drain, reopen and volume restore");
}
