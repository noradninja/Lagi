#include "lagi/vdp2_dirty_audit.h"
namespace {
// 060587D4 writes one RGB555 row at CRAM byte offset 200. Slots 0 and
// 15 are fixed, while slots 1 through 14 rotate in reverse frame order.
struct LagiGarilMultiPalette : s_workAreaTemplateWithCopy<LagiGarilMultiPalette> {
    s_3dModel model{};
    u32 angle{};
    s32 scale=0xC000;
    unsigned first{};
    u8 fadeRequested{};

    static void update(LagiGarilMultiPalette* self) {
        self->first=self->first<=1?14:self->first-1;
        const auto palette=g_BTL_A5->getSaturnPtr(0x060AD784);
        auto* cram=getVdp2Cram(0x200);
        WRITE_BE_U16(cram,readSaturnU16(palette));
        for (unsigned slot=1;slot<=14;++slot) {
            const auto source=1+(self->first+slot-2)%14;
            WRITE_BE_U16(cram+2*slot,readSaturnU16(palette+2*source));
        }
        WRITE_BE_U16(cram+30,readSaturnU16(palette+30));
        lagi::vdp2_dirty::markDestination(cram, 32);
        self->angle+=0x16C16C;
        if (self->fadeRequested==1) {
            self->scale-=0x300;
            if (self->scale<=0) {
                self->scale=0;
                self->getTask()->markFinished();
            }
        }
    }

    static void draw(LagiGarilMultiPalette* self) {
        const auto& center=gBattleManager->m10_battleOverlay->m4_battleEngine->mC_battleCenter;
        const sVec3_FP position{center[0],0,center[2]};
        pushCurrentMatrix();
        translateCurrentMatrix(position);
        rotateCurrentMatrixShiftedY(lagi::formationSignedBits(self->angle));
        scaleCurrentMatrixRow0(self->scale);
        scaleCurrentMatrixRow1(self->scale);
        scaleCurrentMatrixRow2(self->scale);
        self->model.m18_drawFunction(&self->model);
        popMatrix();
    }

    static TypedTaskDefinition* getTypedTaskDefinition() {
        static TypedTaskDefinition definition{nullptr,&update,&draw,nullptr};
        return &definition;
    }
};
}

// 06058724 schedules the palette model under the slot 6 resource owner.
// The formation signals the original fade byte once and drops its handle.
u8* lagiCreateGarilMultiPalette() {
    if (!g_BTL_A5 || dramAllocatorEnd.size()<=6)
        return nullptr;
    auto* owner=dramAllocatorEnd[6].mC_fileBundle;
    if (!owner || !owner->m0_fileBundle)
        return nullptr;
    auto* bundle=owner->m0_fileBundle;
    auto* hierarchy=bundle->getModelHierarchy(4);
    if (!hierarchy)
        return nullptr;
    auto* task=createSubTaskWithCopy<LagiGarilMultiPalette>(owner);
    if (!task)
        return nullptr;
    lagi::tasks::register_work_area_disposer(task,
        [](void* p){delete static_cast<LagiGarilMultiPalette*>(p);});
    if (!init3DModelRawData(task,&task->model,0,bundle,4,nullptr,
            bundle->getStaticPose(0x68,hierarchy->countNumberOfBones()),nullptr,nullptr)) {
        task->m_UpdateMethod=nullptr;
        task->m_DrawMethod=nullptr;
        task->getTask()->markFinished();
        return nullptr;
    }
    return &task->fadeRequested;
}
