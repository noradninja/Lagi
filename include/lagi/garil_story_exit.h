#pragma once

namespace lagi {
// Story battle 0B owns a module transition, NOT a random encounter return.
// MAIN 06027AC0 -> 06027CAA: byte0B OR 80, then request status0C.
constexpr unsigned garilStoryBattleStatus=0x0b;
constexpr unsigned garilStoryTownStatus=0x0c;
constexpr unsigned garilStoryVictoryBit=0x91; // existing BattleEnd receipt
constexpr unsigned garilStoryModuleBit=0x58; // authored module-exit flag

enum class GarilStoryExit { Unrelated, Wait, Victory, Defeat, PendingTown };
constexpr GarilStoryExit garilStoryExitDecision(unsigned current,unsigned next,
    bool managerRetired,bool moduleRetired,int result,bool victoryReceipt){
    if(current!=garilStoryBattleStatus)return GarilStoryExit::Unrelated;
    if(next==garilStoryTownStatus)return GarilStoryExit::PendingTown;
    if(next || !managerRetired || !moduleRetired)return GarilStoryExit::Wait;
    if(result==2)return GarilStoryExit::Defeat;
    if(result==0 && victoryReceipt)return GarilStoryExit::Victory;
    return GarilStoryExit::Wait;
}
}
