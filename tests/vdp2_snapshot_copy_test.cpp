#include "lagi/vdp2_snapshot_copy.h"
#include <array>
#include <cassert>
#include <cstdio>
using namespace lagi;
int main(){
    using namespace vdp2_dirty;
    using namespace vdp2_snapshot;
    using Image=std::array<unsigned char,blockCount*blockBytes>;
    static Image shadow{},banks[2]{},publishedText{},pendingText{};
    CopyDebt debt;
    unsigned pending=0;
    for(unsigned frame=1;frame<=600;++frame){
        for(unsigned i=0;i<3;++i){
            const unsigned block=(frame*13+i*61)%blockCount;
            shadow[block*blockBytes+frame%blockBytes]=static_cast<unsigned char>(frame);
            debt.changed(block);
        }
        const auto previous=banks[pending^1];
        auto& dst=banks[pending];
        const unsigned copied=copyMarked(dst.data(),shadow.data(),debt.stale[pending],0,blockCount);
        assert(copied==debt.stale[pending].count());
        debt.completed(pending);
        assert(dst==shadow && banks[pending^1]==previous);
        // Reject or disable publication on some stages: reuse same physical
        // pending bank. The other bank's accumulated debt must survive.
        if(frame%5 && frame%7)pending^=1;
    }
    Mask publishDebt{};publishDebt.all();
    for(unsigned frame=0;frame<100;++frame){
        Mask text{};
        text.set(frame%128);text.set(128);
        pendingText[(frame%128)*blockBytes]=static_cast<unsigned char>(frame);
        pendingText[128*blockBytes+frame]=static_cast<unsigned char>(frame);
        merge(publishDebt,text);
        if(frame%3==0){
            copyMarked(publishedText.data(),pendingText.data(),publishDebt,0,blockCount);
            publishDebt.clear();
            assert(publishedText==pendingText);
        }
        if(frame%11==0){publishedText.fill(0xfe);publishDebt.all();}
    }
    copyMarked(publishedText.data(),pendingText.data(),publishDebt,0,blockCount);
    assert(publishedText==pendingText);
    publishedText[128*blockBytes+1]^=1;
    assert(repairMismatch(publishedText.data(),pendingText.data(),publishedText.size()));
    assert(!repairMismatch(publishedText.data(),pendingText.data(),publishedText.size()));
#if LAGI_VDP2_DIRTY_AUDIT && LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY
    candidates.clear();textCandidates.clear();markVramScalar<4>(4094);
    assert(candidates.count()==2 && textCandidates.count()==2);
    candidates.clear();markVramScalar<1>(8192);
    assert(candidates.count()==1 && textCandidates.count()==3);
    textCandidates.clear();assert(candidates.count()==1);
    invalidate();assert(candidates.isAll() && textCandidates.isAll());
#endif
    std::puts("PASS independent physical snapshot debt, skipped swaps, publication debt and frontend overwrite");
}
