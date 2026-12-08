#pragma once
struct s_workArea;
struct townDebugTask2Function;
struct sTownOverlay;
struct s_dramAllocator;
struct s_vdp1Allocator;
namespace lagi {
enum class E022EntryStage:unsigned {Audio,Clip,Dram,Vdp1,Register,Script,Display,Background,MainLogic,Projection,Camera,Dragon,Count};
constexpr unsigned e022EntryBit(E022EntryStage s){return 1u<<static_cast<unsigned>(s);}
struct E022TownEntry {
    townDebugTask2Function* owner{};
    sTownOverlay* overlay{},*previousOverlay{};
    s_dramAllocator* dram{},*previousDram{};
    s_vdp1Allocator* vdp1{},*previousVdp1{};
    s_workArea* script{},*background{},*mainLogic{},*camera{};
    unsigned attempted{},completed{};
    bool fault{};
    bool assembled()const{return !fault&&completed==e022EntryBit(E022EntryStage::Count)-1;}
};
// Explicit seams for the two unresolved native services. No placeholder
// implementations: entry rejects missing hooks before publishing resources.
struct E022EntryHooks {
    bool (*prepareAudio)(s_workArea*,sTownOverlay*){};
    s_workArea* (*createMainLogic)(s_workArea*){};
    bool (*verifiedOverlay)(sTownOverlay*){};
};
}
// Staged only. Caller owns entry state on both success and partial failure.
// Overlay verification must include full mounted admission and script bindings.
bool lagiAssembleE022TownEntry(townDebugTask2Function*,sTownOverlay*,unsigned,const lagi::E022EntryHooks&,lagi::E022TownEntry&);
