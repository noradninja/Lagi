#include "lagi/native_battle_target_storage.h"
#include <cassert>
#include <cstdint>
#include <vector>

struct Position {int x{},y{},z{};};
struct alignas(16) Record {Position* position{};unsigned flags{};};
struct Battle {
    std::vector<std::unique_ptr<unsigned char[]>> allocations;
};
using Storage=lagi::BattleTargetStorage<Record,Position,6>;
int main() {
    Battle battle;
    unsigned calls=0;
    auto allocate=[&](Battle* b,std::size_t bytes)->void* {
        assert(b==&battle);++calls;
        b->allocations.emplace_back(new unsigned char[bytes+1]);
        return b->allocations.back().get()+1; // simulate unaligned task heap
    };
    assert(!lagi::allocateBattleTargetStorage<Storage>(static_cast<Battle*>(nullptr),allocate));
    assert(calls==0);
    assert(!lagi::allocateBattleTargetStorage<Storage>(&battle,[](Battle*,std::size_t)->void*{return nullptr;}));
    Record* borrowed=nullptr;Position* borrowedPosition=nullptr;
    {
        struct Actor {Storage* targets{};} actor;
        actor.targets=lagi::allocateBattleTargetStorage<Storage>(&battle,allocate);
        assert(actor.targets && reinterpret_cast<std::uintptr_t>(actor.targets)%alignof(Storage)==0);
        auto& target=actor.targets->records[5];
        assert(!target.position && !target.flags);
        target.position=&actor.targets->positions[5];target.position->x=123;
        borrowed=&target;borrowedPosition=target.position;
        target.flags|=0x40000; // native retire; actor scope now ends
    }
    for(unsigned i=0;i<128;++i) {
        auto* next=lagi::allocateBattleTargetStorage<Storage>(&battle,allocate);
        assert(next && &next->records[5]!=borrowed && !next->records[5].flags);
    }
    assert(calls==129 && battle.allocations.size()==129);
    assert(borrowed->flags==0x40000 && borrowed->position==borrowedPosition && borrowedPosition->x==123);
    battle.allocations.clear(); // only after all consumers retire
}
