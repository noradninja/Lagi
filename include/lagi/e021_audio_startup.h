#pragma once
namespace lagi {
enum class E021AudioReadiness {Waiting,Ready,Failed};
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
template<class Find,class Queue>E021StartupStep e021StartupStep(E021AudioReadiness state,Find find,Queue queue){
    if(state==E021AudioReadiness::Waiting)return E021StartupStep::Wait;
    if(state==E021AudioReadiness::Failed)return E021StartupStep::Fault;
    if(find(100)>=0)return E021StartupStep::Finish;
    // Queue-full means nothing was accepted; retry only unaccepted requests.
    return queue()?E021StartupStep::Finish:E021StartupStep::Wait;
}
}
