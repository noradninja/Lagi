#pragma once
namespace lagi {
// MAIN0602C2BE(2) -> 0602C268(0,2): eight raw command05 messages.
// This is neither a sequence stop nor a logical sound-ID lookup.
template<class Queue>bool emitE021ExitRamp(int duration,Queue queue){
    if(duration!=2)return false;
    for(int slot=7;slot>=0;--slot)queue(0x05,slot,0,duration);
    return true;
}
}
