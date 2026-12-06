#pragma once
#include "lagi/e021_scene_receipt.h"
struct s_workArea;
struct sTownOverlay;
struct townDebugTask2Function;
struct s_dramAllocator;
struct s_vdp1Allocator;
struct npcFileDeleter;
namespace lagi {
enum class E021EntryStage:unsigned {Audio,Clip,Dram,Vdp1,Register,Script,Background,MainLogic,Projection,Camera,Slot4,Count};
constexpr unsigned e021EntryBit(E021EntryStage stage){return 1u<<static_cast<unsigned>(stage);}
struct E021TownEntry {
    E021SceneToken token{};
    sTownOverlay* overlay{};
    sTownOverlay* previousOverlay{};
    s_dramAllocator* previousDram{};
    s_dramAllocator* dram{};
    s_vdp1Allocator* previousVdp1{};
    s_vdp1Allocator* vdp1{};
    s_workArea* script{};
    s_workArea* background{};
    s_workArea* mainLogic{};
    s_workArea* camera{};
    npcFileDeleter* slot4{};
    unsigned attempted{},completed{};
    bool assembled()const{return completed==e021EntryBit(E021EntryStage::Count)-1;}
};
}
// Unpublished entry service: future scene owner must retain state even on
// failure and unwind attempted resources. Do not call from a dispatcher
// until the paired owner update/Delete and audio retirement are integrated.
bool lagiAssembleE021TownEntry(townDebugTask2Function* parent,unsigned arg,lagi::E021TownEntry& state);
