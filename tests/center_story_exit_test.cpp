#include <cassert>
#define PDS_Log(...) ((void)0)
struct Task {
    bool finished{};
    bool isFinished() { return finished; }
    void markFinished() { finished = true; }
    Task* getTask() { return this; }
} task;
struct Manager { int m0_status=1, mE=0; void* m10_battleOverlay{}; } manager;
Manager* gBattleManager = &manager;
struct { int m4_gameStatus=14, m8_nextGameStatus=0, m2=0; } gGameStatus;
struct {
    int writes=0;
    void setBit(int bit) { assert(bit==0x2a); ++writes; }
} mainGameState;
namespace lagi {
namespace tasks { Task* find_linked_work_area_task(Manager* m) { return m ? &task : nullptr; } }
namespace platform::logging { void writef(const char*, ...) {} }
struct {
    bool released(Task*) { return false; }
    bool releasedE022(Task*) { return false; }
} e021DispatchGate;
}
void setNextGameStatus(int r4) {
#include "request.inc"
}
int exitMenuTaskSub1TaskDrawSub1(Task*, int index) {
    switch(index) {
#include "cases.inc"
    default: assert(false);
    }
    return 0;
}
void step(Task* pWorkArea) {
#include "decision.inc"
}
int main() {
    auto& next = gGameStatus.m8_nextGameStatus;
    gBattleManager=nullptr; step(&task); assert(!next);
    gBattleManager=&manager;
    task.finished=true; step(&task); assert(!next); task.finished=false;
    manager.m0_status=4; step(&task); assert(!next); manager.m0_status=1;
    manager.m10_battleOverlay=&task; step(&task); assert(!next);
    manager.m10_battleOverlay=nullptr;
    manager.mE=2; step(&task); assert(next==0x49);
    gGameStatus.m4_gameStatus=11; next=0; step(&task); assert(next==0x49);
    gGameStatus.m4_gameStatus=14; manager.mE=0;
    next=0x4f; step(&task); assert(next==0x4f);
    next=0; step(&task); assert(next==15 && !mainGameState.writes);
    gGameStatus.m4_gameStatus=next; next=0; gBattleManager=nullptr;
    step(&task); assert(next==16 && mainGameState.writes==1);
}
