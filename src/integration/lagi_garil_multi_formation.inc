#include "lagi/garil_multi_controller.h"

namespace {
struct LagiGarilMultiFormation : s_workAreaTemplateWithCopy<LagiGarilMultiFormation> {
    LagiGarilMultiMemberLink lead{};
    std::array<LagiGarilMultiMemberLink,10> members{};
    u16 sharedFlags{};
    s16 completionTimer=0x5A;
    u8* paletteFade{};
    bool variant{};

    bool initialize(s32 argument) {
        if (!allocateNPC(this,0xA) || !allocateNPC(this,2))
            return false;
        // 060585E8 inverts the descriptor argument for both actor factories.
        variant=argument==0;
        if (variant) {
            paletteFade=lagiCreateGarilMultiPalette();
            if (!paletteFade)
                return false;
        }
        if (!lagiCreateGarilMultiLead(this,lead,variant))
            return false;
        for (unsigned index=0;index<members.size();++index)
            if (!lagiCreateGarilMultiMember(this,members[index],sharedFlags,index,variant))
                return false;
        displayFormationName(0x18,1,9);
        auto* intro=gBattleManager->m10_battleOverlay->m4_battleEngine->m3CC;
        intro->m2=0x78;
        intro->m0=static_cast<s16>(intro->m2*10/100);
        return true;
    }

    void fadePalette() {
        if (paletteFade) {
            *paletteFade=1;
            paletteFade=nullptr;
        }
    }

    // 06057664. A finished actor advertises bit 40 before the task retires.
    void stepCompletion() {
        u16 completed=0;
        for (unsigned index=0;index<members.size();++index)
            if (members[index].flags&0x40u)
                completed|=static_cast<u16>(1u<<index);
        const auto result=lagi::garilMultiCompletionStep(
            completionTimer,(lead.flags&0x40u)!=0,completed,paletteFade!=nullptr);
        completionTimer=result.remaining;
        if (result.signalPalette)
            fadePalette();
        if (result.finished)
            getTask()->markFinished();
    }

    static void retire(LagiGarilMultiFormation* self) { self->fadePalette(); }

    static TypedTaskDefinition* getTypedTaskDefinition() {
        static TypedTaskDefinition definition{nullptr,nullptr,nullptr,&retire};
        return &definition;
    }
};
}

// The BTL_A5 dispatcher is connected after all six controller modes are wired.
s_workAreaCopy* lagiCreateGarilMultiFormation(s_workAreaCopy* owner,s32 argument) {
    if (!owner || !g_BTL_A5)
        return nullptr;
    auto* formation=createSubTaskWithCopy<LagiGarilMultiFormation>(owner);
    if (!formation)
        return nullptr;
    lagi::tasks::register_work_area_disposer(formation,
        [](void* p){delete static_cast<LagiGarilMultiFormation*>(p);});
    if (!formation->initialize(argument)) {
        formation->fadePalette();
        formation->getTask()->markFinished();
        return nullptr;
    }
    return formation;
}
