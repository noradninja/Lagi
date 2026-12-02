#include "lagi/native_linked_task_lookup.h"
#include <cassert>
struct Area {int rewards{};};
struct Task {
    Task* m0_pNextTask{},*m4_pSubTask{};
    Area* area{};
    bool finished{};
    unsigned cancellations{};
    Area* getWorkArea(){return area;}
    void markFinished(){finished=true;++cancellations;}
};
int main() {
    Area rootArea,dragonArea,meterArea,formationArea,dialogueArea;
    Task root{},dragon{},meter{},formation{},dialogue{};
    root.area=&rootArea;root.m4_pSubTask=&dragon;
    dragon.area=&dragonArea;dragon.m4_pSubTask=&meter;dragon.m0_pNextTask=&formation;
    meter.area=&meterArea;
    formation.area=&formationArea;formation.m4_pSubTask=&dialogue;dialogue.area=&dialogueArea;
    auto lookup=[&](const void* area){return lagi::tasks::findLinkedWorkArea(&root,area);};
    assert(lookup(&rootArea)==&root && lookup(&meterArea)==&meter && lookup(&dialogueArea)==&dialogue);
    assert(!lookup(nullptr));
    Area* meterHandle=&meterArea;
    lagi::tasks::cancelLinkedWorkArea(meterHandle,lookup);
    assert(!meterHandle && meter.finished && meter.cancellations==1 && meterArea.rewards==0);
    lagi::tasks::cancelLinkedWorkArea(meterHandle,lookup);assert(meter.cancellations==1);
    // Simulate a sibling's second deletion pass before its former borrower's Delete.
    dragon.m4_pSubTask=nullptr;meterHandle=&meterArea;
    assert(!lookup(meterHandle));lagi::tasks::cancelLinkedWorkArea(meterHandle,lookup);
    assert(!meterHandle && meter.cancellations==1);
    Area* dialogueHandle=&dialogueArea;
    lagi::tasks::cancelLinkedWorkArea(dialogueHandle,lookup);
    assert(!dialogueHandle && dialogue.finished && !formation.finished);
    root.m4_pSubTask=nullptr;dialogueHandle=&dialogueArea;
    lagi::tasks::cancelLinkedWorkArea(dialogueHandle,lookup);
    assert(!dialogueHandle && dialogue.cancellations==1);
}
