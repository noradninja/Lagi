// Staged shared shop drawing service. Presentation and the eventual typed
// shop task own all resources. DrawPlan carries no pointers into the save.
#include "lagi/native_shop_draw.h"
#include "lagi/native_shop_indicators.h"
#include "kernel/graphicalObject.h"
#include "kernel/vdp1Allocator.h"
#include "lagi/native_shop_session.h"
#include "lagi/native_task_disposal.h"
#include "items.h"
#include "kernel/menuCursor.h"

namespace lagi::shop {
// Native font selection clears the text layer. Select first, then republish
// the complete shop text and icon set. Skip identical snapshots so an idle
// shop does not churn VDP2 memory or the dirty-page tracker every frame.
class TextPublisher {
    DrawPlan previous;
    bool published=false;
public:
    void invalidate(){published=false;}
    bool publish(Presentation& presentation,const DrawPlan& plan){
        if(!presentation.isActive())return false;
        if(plan.text.empty())return true; // leave closing/fade presentation intact
        if(published&&previous==plan)return true;
        if(!presentation.selectFont(plan.itemDetail))return false;
        clearVdp2TextMemory();
        apply_category_palette(plan.categoryHighlight,getVdp2VramU16,setVdp2VramU16);
        setupVDP2StringRendering(0,0,44,32);
        vdp2StringContext.m38=0;
        for(const auto& cell:plan.text){
            // The shared text renderer maps context indices 0/1/9 to native
            // palettes 12/13/14. Use its normal text service, not host glyphs.
            vdp2StringContext.m0=cell.palette==13?1:cell.palette==14?9:0;
            vdp2StringContext.m4_cursorX=cell.x;
            vdp2StringContext.m8_cursorY=cell.y;
            drawObjectName(cell.text.c_str());
        }
        for(const auto& cell:plan.icons){
            const auto id=static_cast<eItems>(cell.id);
            const auto* object=getObjectListEntry(id);
            if(object&&object->m1_type>=0&&object->m1_type<10)
                displayObjectIcon(0,cell.x,cell.y,getObjectIcon(id));
        }
        if(!plan.detail.empty()){
            setupVDP2StringRendering(2,24,40,4);
            vdp2StringContext.m0=0;
            vdp2StringContext.m38=0;
            drawObjectName(plan.detail.c_str());
        }
        previous=plan;published=true;return true;
    }
};

// Reuse the inventory's native blink and spinning arrow tasks. Their config
// pointers refer to this stable, noncopyable object owned by the shop task.
class CursorBindings {
    s_graphicEngineStatus_40BC scroll{};
    std::array<u16,8> categoryPoints{};
    std::vector<std::array<s16,2>> rowPoints;
    s_MenuCursorWorkArea* category=nullptr;
    s_MenuCursor2* row=nullptr;
    bool attempted=false;
    static bool live(const void* area){
        auto* task=lagi::tasks::find_linked_work_area_task(area);
        return task&&!task->isFinished()&&!task->isDeleting();
    }
    static void finish(const void* area){
        if(auto* task=lagi::tasks::find_linked_work_area_task(area))task->markFinished();
    }
public:
    CursorBindings()=default;
    CursorBindings(const CursorBindings&)=delete;
    CursorBindings& operator=(const CursorBindings&)=delete;
    bool attach(p_workArea owner,const Art& art,bool pal){
        if(attempted||!live(owner))return false;
        attempted=true;
        for(unsigned i=0;i<art.category.size();++i){
            categoryPoints[2*i]=art.category[i].first;
            categoryPoints[2*i+1]=art.category[i].second;
        }
        const auto& points=pal?art.rowsPal:art.rows;
        rowPoints.clear();
        for(auto p:points)rowPoints.push_back({static_cast<s16>(p.first),static_cast<s16>(p.second)});
        // Native category cursor points to the same NBG1 scroll pair
        // (CARA task +0404/+0406). The row cursor uses its own NTSC/PAL table.
        scroll.scrollX=0;scroll.scrollY=pal?0:16;
        sMainMenuTaskInitData2 config{&scroll,categoryPoints.data()};
        category=createMenuCursorTask(owner,&config);
        if(!category)return false;
        category->m0_selectedEntry=-1;category->mC=0;
        row=createMenuCursorTask2(owner,&rowPoints);
        if(!row){retire();return false;}
        row->m0=-1;row->m8=0;row->mC=2;return true;
    }
    void select(const DrawPlan& plan){
        if(live(category))category->m0_selectedEntry=
            plan.categoryCursor>=0&&plan.categoryCursor<4?plan.categoryCursor:-1;
        if(live(row))row->m0=plan.rowCursor>=0&&plan.rowCursor<5?plan.rowCursor:-1;
    }
    void retire(){
        finish(row);finish(category);row=nullptr;category=nullptr;
        // Keep config storage intact until the parent's typed disposal, after
        // the scheduler has retired all children.
    }
};

// Read the actual shared object table, not duplicated item strings. Caller
// owns the Session and validates the ScriptLease before invoking this.
template<class GameState>
DrawPlan snapshot(const Session& session,GameState& game){
    if(!session.ready)return {};
    return make_draw_plan(session.navigation,session.buy,session.sell,game.gameStats.m38_dyne,
        [&](ItemId id){return Session::read_balance(game,id);},
        [&](ItemId id){return session.prices[id];},
        [](ItemId id){return getObjectListEntry(static_cast<eItems>(id))->m4_name;},
        [](ItemId id){return getObjectListEntry(static_cast<eItems>(id))->m8_description;});
}
} // namespace lagi::shop

namespace lagi::shop {
// Submit to the same native VDP1 packet list as menuCursor/menuSprite.
// No alternate renderer or hardcoded town texture base.
inline bool draw_indicators(const Indicators& art,const Navigation& navigation,bool pal){
    if(dramAllocatorEnd.empty())return false;
    auto* bundle=dramAllocatorEnd[0].mC_fileBundle;
    auto* owner=lagi::tasks::find_linked_work_area_task(bundle);
    if(!owner||owner->isFinished()||owner->isDeleting()||!bundle->m4_vd1Allocation)return false;
    auto& context=graphicEngineStatus.m14_vdp1Context[0];
    emit_indicators(art,navigation,bundle->m4_vd1Allocation->m4_vdp1Memory,pal,
        [&](u16 control,u16 mode,u16 color,u16 source,u16 size,s16 x,s16 y){
            if(context.m1C>=1024||context.mC>=1024)return;
            auto& cmd=*context.m0_currentVdp1WriteEA;
            cmd.m0_CMDCTRL=control;cmd.m4_CMDPMOD=mode;cmd.m6_CMDCOLR=color;
            cmd.m8_CMDSRCA=source;cmd.mA_CMDSIZE=size;cmd.mC_CMDXA=x;cmd.mE_CMDYA=y;
            context.m20_pCurrentVdp1Packet->m4_bucketTypes=0;
            context.m20_pCurrentVdp1Packet->m6_vdp1EA=&cmd;
            ++context.m20_pCurrentVdp1Packet;++context.m1C;
            ++context.m0_currentVdp1WriteEA;++context.mC;
        });
    return true;
}
} // namespace lagi::shop
