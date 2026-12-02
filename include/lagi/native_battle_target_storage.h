#pragma once
#include <array>
#include <cstddef>
#include <memory>
#include <new>
#include <type_traits>

namespace lagi {
// Records and the position buffers they point at have the same lifetime.
// The allocator owns the original (possibly unaligned) allocation; no
// individual actor, cursor or projectile may free or recycle these records.
template<class Record,class Position,std::size_t Count>
struct BattleTargetStorage {
    std::array<Record,Count> records{};
    std::array<Position,Count> positions{};
};
template<class Storage,class Owner,class Allocate>
Storage* allocateBattleTargetStorage(Owner* battle,Allocate allocate) {
    static_assert(std::is_trivially_destructible<Storage>::value,
        "Battle task heap drains raw storage after all child Delete callbacks");
    if(!battle)return nullptr;
    std::size_t space=sizeof(Storage)+alignof(Storage)-1;
    void* raw=allocate(battle,space);
    if(!raw)return nullptr;
    void* aligned=std::align(alignof(Storage),sizeof(Storage),raw,space);
    return aligned?::new(aligned) Storage{}:nullptr;
}
}
