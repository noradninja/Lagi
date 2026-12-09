#pragma once
#include "lagi/native_e022_entry.h"
namespace lagi {
enum class E022ExitPhase {Idle,Stream,Children,Audio,Resources,Done};
enum class E022ExitResult {Waiting,Blocked,Failed,Succeeded};
struct E022TownExit {
    E022ExitPhase phase=E022ExitPhase::Idle;
    E022ExitResult result=E022ExitResult::Waiting;
    bool fault{},streamStopped{},displayStopped{},mainStopped{},scriptAdmitted{};
};
}
lagi::E022ExitResult lagiServiceE022TownTeardown(townDebugTask2Function*,const lagi::E022TownEntry&,lagi::E022TownExit&,bool abort);
