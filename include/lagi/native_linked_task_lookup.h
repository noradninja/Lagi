#pragma once
namespace lagi::tasks {
// Compare borrowed addresses only against the live scheduler list. Never
// call getTask() through a work area that may already have been disposed.
template<class Task>
Task* findLinkedWorkArea(Task* first,const void* area) {
    if(!area)return nullptr;
    for(auto* task=first;task;task=task->m0_pNextTask) {
        if(static_cast<const void*>(task->getWorkArea())==area)return task;
        if(auto* found=findLinkedWorkArea(task->m4_pSubTask,area))return found;
    }
    return nullptr;
}
// Cancellation is not a natural completion or a reward. Drop the borrowed
// handle even if its task has already been unlinked during overlay teardown.
template<class Area,class Lookup>
void cancelLinkedWorkArea(Area*& area,Lookup lookup) {
    if(area)if(auto* task=lookup(area))task->markFinished();
    area=nullptr;
}
}
