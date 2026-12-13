#pragma once
#include <cstddef>
namespace lagi::town {
// Native NPC slot is one pointer. Host has separate task and NPC views.
// Publishing a non-NPC object must not leave the prior NPC view alive.
template<class Slots,class Area>
bool bind_object_slot(Slots& slots,int index,Area* owner){
    if(index<0 || static_cast<std::size_t>(index)>=slots.size())return false;
    auto& slot=slots[static_cast<std::size_t>(index)];
    slot.workArea=owner;
    slot.pNPC=nullptr;
    return true;
}
// A late Delete from a replaced actor must never clear its successor.
template<class Slots,class Area>
bool clear_owned_slot(Slots& slots,int index,Area* owner){
    if(!owner || index<0 || static_cast<std::size_t>(index)>=slots.size())return false;
    auto& slot=slots[static_cast<std::size_t>(index)];
    if(slot.workArea!=owner)return false;
    slot.workArea=nullptr;
    slot.pNPC=nullptr;
    return true;
}
}
