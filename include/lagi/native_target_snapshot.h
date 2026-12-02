#pragma once
#include <cstddef>

namespace lagi {
// A native player turn can hold a sorted registry snapshot while the
// target overlay retires entries. Read the slot without reviving it,
// retargeting to another slot, or changing the native selected count.
template<class Entries>
auto nativeLiveTargetAt(const Entries& entries,std::size_t index)
    -> decltype(entries[0]->m4_targetable) {
    if(index>=entries.size())return nullptr;
    auto* entry=entries[index];
    if(!entry || !entry->m4_targetable || (entry->m4_targetable->m50_flags&0x40000u))return nullptr;
    return entry->m4_targetable;
}
// Gun creation also requires the original positive registry state.
template<class Entries>
auto nativeActiveTargetAt(const Entries& entries,std::size_t index)
    -> decltype(entries[0]->m4_targetable) {
    auto* target=nativeLiveTargetAt(entries,index);
    return target && entries[index]->m0_isActive>0 ? target : nullptr;
}
}
