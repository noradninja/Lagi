// Run with CHANGE*.PRG/PNB/SCB extracted from Disc One in the working directory.
// Compile with -std=c++17 -Iinclude tests/disc_change_test.cpp src/frontend_font.cpp
#include "lagi/frontend_font.h"
#include "lagi/disc_image.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <memory>
using s32=int;
using p_workArea=void*;
struct {
    struct { int m3=0, m0_menuId=0, m1_isMenuAllowed=1; } m40AC;
    struct {
        struct { struct { int m8_newButtonDown=0; } m0_current; } m0_inputDevices[1];
    } m4514;
} graphicEngineStatus;
struct { int m4_gameStatus=0x11; } gGameStatus;
struct { int m8_gameMode=1,m9_fieldIndex=2,mA_subFieldIndex=3,mB_entryPointIndex=4; } gSaveGameStatus;
struct { int readPackedBits(int,int) {return 1;} } mainGameState;
template<class T> struct s_workAreaTemplate {
    using Method=void(*)(T*);
    struct TypedTaskDefinition { Method init,update,draw,remove; };
    bool finished=false;
    auto getTask() { return this; }
    void markFinished() { finished=true; }
};
template<class T> T* createSubTask(void*) { return new T; }
namespace lagi {
namespace tasks { void register_work_area_disposer(void*,void(*)(void*)) {} }
namespace platform::logging { void writef(const char*,...) {} }
namespace frontend { const LatinFont& font() { static LatinFont f; return f; } }
namespace disc {
bool read_file(const char* file, std::vector<std::uint8_t>& out) {
    std::ifstream f(file,std::ios::binary);
    if (!f) return false;
    out.assign(std::istreambuf_iterator<char>(f),{});
    return true;
}
}
}
#include "../src/integration/lagi_disc_change.inc"

int main() {
    using Phase=DiscChange::Phase;
    auto run=[](int page) {
        return std::unique_ptr<DiscChange>(static_cast<DiscChange*>(lagiLoadDiscChange(nullptr,page)));
    };
    auto t=run(4);
    auto tick=[&](int n) { while (n--) DiscChange::Update(t.get()); };
    auto& start=graphicEngineStatus.m4514.m0_inputDevices[0].m0_current.m8_newButtonDown;
    auto& menu=graphicEngineStatus.m40AC;
    assert(!menu.m1_isMenuAllowed && t->phase==Phase::Caption);
    tick(120);
    assert(t->pixels==t->art && t->phase==Phase::Wait);
    start=2; tick(3); assert(!menu.m0_menuId);
    for (int attempt=0;attempt<2;++attempt) {
        start=8; tick(1); start=0; tick(30);
        assert(menu.m0_menuId==8 && menu.m3==1);
        assert(!gSaveGameStatus.m8_gameMode && !gSaveGameStatus.m9_fieldIndex &&
               !gSaveGameStatus.mA_subFieldIndex && !gSaveGameStatus.mB_entryPointIndex);
        tick(2); assert(!t->finished);
        if (attempt) menu.m3=0;
        menu.m0_menuId=0; tick(1);
        if (!attempt) { tick(30); assert(!t->finished && t->phase==Phase::Wait); }
    }
    assert(t->finished);
    DiscChange::Delete(t.get());
    assert(!lagi::change::current);
    bool available[]={true,false,false,false};
    assert(lagi::selector::highlight(2,available)==0);
    available[1]=true;
    assert(lagi::selector::highlight(2,available)==1);
    for (int page=0;page<4;++page) {
        gGameStatus.m4_gameStatus=0x4b+page;
        lagi::selector::requested=0;
        lagi::selector::gain=30;
        t=run(page); start=8; tick(1); start=0; tick(179);
        assert(t->phase==Phase::Hold && !t->finished && !menu.m0_menuId && t->pixels==t->art);
        start=8; tick(1); start=0; tick(29);
        assert(!lagi::selector::requested && lagi::selector::gain==1);
        tick(1);
        assert(lagi::selector::requested==page+1 && lagi::selector::gain==0);
        for (auto pixel:t->pixels) assert(pixel==0xff000000u);
        DiscChange::Delete(t.get());
    }
}
