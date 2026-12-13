#include "lagi/native_town_npc_slots.h"
#include <array>
#include <cassert>
#include <cstdio>
struct Area{};
struct Npc:Area{};
struct Proxy{Area* workArea=nullptr;Npc* pNPC=nullptr;};
int main(){
    std::array<Proxy,16> slots{};
    Npc a,b;
    Area object;
    slots[2]={&a,&a};
    assert(lagi::town::bind_object_slot(slots,2,&object));
    assert(slots[2].workArea==&object && !slots[2].pNPC);
    assert(!lagi::town::clear_owned_slot(slots,2,&a));
    assert(slots[2].workArea==&object);
    slots[2]={&b,&b};
    assert(!lagi::town::clear_owned_slot(slots,2,&object));
    assert(slots[2].workArea==&b && slots[2].pNPC==&b);
    assert(lagi::town::clear_owned_slot(slots,2,&b));
    assert(!slots[2].workArea && !slots[2].pNPC);
    assert(!lagi::town::clear_owned_slot(slots,2,&b));
    assert(!lagi::town::bind_object_slot(slots,-1,&object));
    assert(!lagi::town::bind_object_slot(slots,16,&object));
    assert(!lagi::town::clear_owned_slot(slots,-1,&a));
    assert(!lagi::town::clear_owned_slot(slots,16,&a));
    std::puts("PASS NPC slot replacement, owned cleanup and bounds");
}
