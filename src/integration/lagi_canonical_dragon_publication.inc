// Included only in dragonData.cpp after native dragon/model declarations.
#include "lagi/native_dragon_publication.h"
#include "lagi/native_canonical_dragon_bundle.h"
#include "lagi/native_task_disposal.h"
#include <unordered_map>

namespace {
using CanonicalOwner=std::shared_ptr<lagi::NativeCanonicalDragonBundle>;
std::unordered_map<const s_dragonState*,CanonicalOwner> canonicalOwners;
struct DragonMenuBorrow {
    const s_dragonState* state{};
    const s_task* task{};
    const s_fileBundle* bundle{};
    CanonicalOwner pin;
};
std::unordered_map<const s_workArea*,DragonMenuBorrow> dragonMenuBorrows;
CanonicalOwner canonicalOwner(const s_dragonState* state){
    const auto i=canonicalOwners.find(state);
    return i==canonicalOwners.end()?CanonicalOwner{}:i->second;
}
void disposeCanonicalDragon(void* area){
    auto* state=static_cast<s_dragonState*>(area);
    auto i=canonicalOwners.find(state);
    if(i==canonicalOwners.end())return;
    auto owner=std::move(i->second);canonicalOwners.erase(i);
    // A newer dragon can already be published during the second delete pass.
    if(gDragonState==state)gDragonState=nullptr;
    if(gDragonModel==owner->get())gDragonModel=nullptr;
    delete state; // decoded objects outlive the state and all pinned menus
}
void registerCanonicalDragon(s_dragonState* state,CanonicalOwner owner){
    assert(state && owner && state->m0_pDragonModelBundle==owner->get());
    const bool inserted=canonicalOwners.emplace(state,std::move(owner)).second;
    assert(inserted);(void)inserted;
    lagi::tasks::register_work_area_disposer(state,&disposeCanonicalDragon);
}
}
bool lagiCanonicalDragonOwns(const s_dragonState* state){
    auto* task=lagi::tasks::find_linked_work_area_task(state);
    auto owner=canonicalOwner(state);
    return task && !task->isFinished() && owner && state->m0_pDragonModelBundle==owner->get();
}
bool lagiCanonicalDragonHasBorrower(const s_dragonState* state){
    for(const auto& entry:dragonMenuBorrows)
        if(entry.second.state==state)return true; // until concrete menu disposal
    return false;
}
bool lagiBeginDragonMenuBorrow(s_workArea* menu){
    auto* menuTask=lagi::tasks::find_linked_work_area_task(menu);
    auto* stateTask=lagi::tasks::find_linked_work_area_task(gDragonState);
    if(!menuTask || menuTask->isFinished() || !stateTask || stateTask->isFinished() ||
       !gDragonState->m0_pDragonModelBundle)return false;
    return dragonMenuBorrows.emplace(menu,DragonMenuBorrow{gDragonState,stateTask,
        gDragonState->m0_pDragonModelBundle,canonicalOwner(gDragonState)}).second;
}
bool lagiDragonMenuBorrowCurrent(s_workArea* menu){
    auto i=dragonMenuBorrows.find(menu);
    if(i==dragonMenuBorrows.end() || i->second.state!=gDragonState)return false;
    auto* task=lagi::tasks::find_linked_work_area_task(gDragonState);
    return task && task==i->second.task && !task->isFinished() &&
        gDragonState->m0_pDragonModelBundle==i->second.bundle;
}
void lagiEndDragonMenuBorrow(s_workArea* menu){dragonMenuBorrows.erase(menu);}
