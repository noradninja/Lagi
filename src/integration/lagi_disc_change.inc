#include "lagi/change_display.h"
#include "lagi/selector_return.h"
#include "lagi/disc_image.h"
#include "lagi/frontend_font.h"

namespace {
struct DiscChange : s_workAreaTemplate<DiscChange> {
    enum class Phase { Caption, FadeIn, Wait, FadeOut, Save, Hold, Return, Error };
    Phase phase = Phase::Caption;
    int ticks = 0;
    int target = 0;
    lagi::change::Frame pixels, art;

    static void Delete(DiscChange* t) {
        if (lagi::change::current == &t->pixels)
            lagi::change::current = nullptr;
    }
    void fade(int step) {
        const unsigned gain = step*256/30;
        for (unsigned i=0; i<art.size(); ++i) {
            const unsigned c=art[i];
            pixels[i]=0xff000000u|((((c&0xff00ffu)*gain)>>8)&0xff00ffu)|
                ((((c&0xff00u)*gain)>>8)&0xff00u);
        }
    }
    static void Update(DiscChange* t) {
        auto& menu=graphicEngineStatus.m40AC;
        switch (t->phase) {
        case Phase::Caption:
            if (++t->ticks>=90) {
                t->ticks=0;
                t->phase=Phase::FadeIn;
            }
            break;
        case Phase::FadeIn:
            t->fade(++t->ticks);
            if (t->ticks==30)
                t->phase=gGameStatus.m4_gameStatus==0x11 ? Phase::Wait : Phase::Hold;
            break;
        case Phase::Wait:
            if (graphicEngineStatus.m4514.m0_inputDevices[0].m0_current.m8_newButtonDown & 8)
                t->phase=Phase::FadeOut;
            break;
        case Phase::FadeOut:
            t->fade(--t->ticks);
            if (!t->ticks) {
                // MAIN 06026D90: world continuation, no field entry parameters.
                gSaveGameStatus.m8_gameMode=0;
                gSaveGameStatus.m9_fieldIndex=0;
                gSaveGameStatus.mA_subFieldIndex=0;
                gSaveGameStatus.mB_entryPointIndex=0;
                menu.m3=1;
                menu.m0_menuId=8;
                t->phase=Phase::Save;
                lagi::platform::logging::writef("[Change] mandatory save disc=%d mode=0\n",
                    int(mainGameState.readPackedBits(0xd4,2))+1);
            }
            break;
        case Phase::Save:
            if (menu.m0_menuId) break;
            // Only the save task's successful write clears the mandatory flag.
            if (menu.m3) {
                t->phase=Phase::FadeIn;
                break;
            }
            lagi::platform::logging::writef("[Change] save complete, leaving 11\n");
            t->getTask()->markFinished();
            break;
        case Phase::Hold:
            if (graphicEngineStatus.m4514.m0_inputDevices[0].m0_current.m8_newButtonDown & 8)
                t->phase=Phase::Return;
            break;
        case Phase::Return:
            t->fade(--t->ticks);
            lagi::selector::gain.store(t->ticks,std::memory_order_relaxed);
            if (!t->ticks) {
                lagi::selector::requested=t->target;
                t->phase=Phase::Error; // hold black until the platform takes over
            }
            break;
        case Phase::Error:
            break;
        }
    }
    static const TypedTaskDefinition* getTypedTaskDefinition() {
        static const TypedTaskDefinition def={nullptr,Update,nullptr,Delete};
        return &def;
    }
};

p_workArea lagiLoadDiscChange(p_workArea parent, s32 page) {
    using namespace lagi::change;
    auto* t=createSubTask<DiscChange>(parent);
    lagi::tasks::register_work_area_disposer(t,[](void* p){ delete static_cast<DiscChange*>(p); });
    graphicEngineStatus.m40AC.m1_isMenuAllowed=0;
    t->pixels.assign(width*height,0xff000000u);
    current=&t->pixels;
    Bytes program,bgMap,bg,map,text;
    using lagi::disc::read_file;
    const bool swap=page>=0 && page<4 && gGameStatus.m4_gameStatus==0x4B+page;
    const bool nativeText=lagi::frontend::font().ready();
    bool ok=((page==4 && gGameStatus.m4_gameStatus==0x11) || swap) && read_file("CHANGE.PRG",program) &&
        program.size()>=0xd73 && program[0xd72]==0 &&
        read_file("CHANGE2.PNB",bgMap) && read_file("CHANGE2.SCB",bg) &&
        read_file("CHANGE.PNB",map) && read_file("CHANGE.SCB",text) &&
        decode(program,bgMap,bg,map,text,page,t->art,swap && nativeText);
    lagi::platform::logging::writef("[Change] page=%d decoded=%d\n",int(page),int(ok));
    if (page==4 || !ok) {
        auto& font=lagi::frontend::font();
        auto* caption=ok ? reinterpret_cast<const char*>(program.data()+0xd60) :
            "CHANGE DATA UNAVAILABLE";
        font.drawScaled(t->pixels.data(),width,height,width,352-font.measure(caption),
                        208,caption,16,32);
    }
    if (!ok) t->phase=DiscChange::Phase::Error;
    else if (swap) {
        t->target=page+1;
        t->phase=DiscChange::Phase::FadeIn;
        if (nativeText) {
            const auto& font=lagi::frontend::font();
            auto line=[&](int y,const char* str) {
                font.drawScaled(t->art.data(),width,height,width,352-font.measure(str),y,str,16,32);
            };
            line(352,"Press the Start Button to return");
            line(384,"to the Disk Selection Screen.");
        }
        lagi::platform::logging::writef("[Change] selector target=%d font=%d\n",t->target,int(nativeText));
    }
    return t;
}
}
