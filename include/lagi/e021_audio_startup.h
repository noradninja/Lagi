#pragma once
#include "lagi/e021_audio_fence.h"
namespace lagi {
// MAIN06054014: selection, not playback readiness, controls bank changes.
template<class Load>void prepareE021AudioBanks(int selected,Load load){
    if(selected!=0x0a){load(-1,0);load(0x0a,0);}
}
// MAIN0602C128 waits for readiness, then sends sound100, bank1, vol127.
// Check again on the worker to avoid duplicate starts from stale producer IDs.
template<class Find,class Play>bool startE021AudioSound(bool ready,Find find,Play play){
    if(!ready)return false;
    if(find(100)<0)play(100,1,127,0);
    return find(100)>=0;
}
enum class E021StartupStep {Wait,Finish,Fault};
template<class Queue>E021StartupStep e021StartupStep(E021AudioPhase state,bool workerAvailable,Queue queue){
    if(!workerAvailable)return E021StartupStep::Fault;
    switch(state){
    case E021AudioPhase::Preparing:case E021AudioPhase::Starting:return E021StartupStep::Wait;
    case E021AudioPhase::Ready:queue();return E021StartupStep::Wait;
    case E021AudioPhase::Started:return E021StartupStep::Finish;
    default:return E021StartupStep::Fault;
    }
}
}
