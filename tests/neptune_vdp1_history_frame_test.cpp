#include "lagi/native_vdp1_publication.h"
#include "lagi/native_vdp1_render_history.h"
#include <cassert>
#include <cstdio>
#include <utility>
struct NeptuneVdp1ColorBank {unsigned id{};unsigned pixel{};bool allocated{};};
static NeptuneVdp1ColorBank g_vdp1ColorBanks[2]{};
static bool failStorage=false,failReplayPrepare=false,failReplayDraw=false;
static unsigned nextId=0,replayCalls=0;
static NeptuneVdp1ColorBank* ensureVdp1ColorStorage(NeptuneVdp1ColorBank& bank,unsigned) {
    if(bank.allocated)return &bank;
    if(failStorage)return nullptr;
    bank={++nextId,0,true};return &bank;
}
static NeptuneVdp1ColorBank* ensureVdp1ColorBank(unsigned index) {
    assert(index<2);return ensureVdp1ColorStorage(g_vdp1ColorBanks[index],index);
}
static void releaseVdp1ColorBank(NeptuneVdp1ColorBank& bank){bank={};}
static bool prepareVdp1Replay(){return !failReplayPrepare;}
static bool drawVdp1Replay(const NeptuneVdp1ColorBank& source,NeptuneVdp1ColorBank& destination) {
    assert(source.allocated&&destination.allocated&&source.id!=destination.id);
    ++replayCalls;if(failReplayDraw)return false;
    destination.pixel=source.pixel;return true;
}
#include "../src/platform/vita/neptune_vdp1_history_frame.inc"
static lagi::NativeVdp1PublishedControl frame(unsigned epoch,unsigned pub) {
    return {{epoch,1,1},pub}; // observed bytes must never authorize retention
}
static void normal(unsigned epoch,unsigned pub,unsigned bank,unsigned pixel){
    NeptuneVdp1FrameScope s;
    assert(s.begin(frame(epoch,pub),3,false));assert(g_spriteLayerBank==&g_vdp1ColorBanks[bank]);
    assert(!s.willReplay());assert(s.replay());g_spriteLayerBank->pixel=pixel;assert(!s.accept());
}
int main(){
    normal(1,1,0,0x81123456u);normal(1,2,1,0xFFABCDEFu);
    assert(replayCalls==0 && nextId==2);
    const auto old0=g_vdp1ColorBanks[0].id;
    {
        NeptuneVdp1FrameScope s;assert(s.begin(frame(1,3),3,true));
        assert(g_spriteLayerBank==&g_vdp1ReplayScratch&&nextId==3);
        assert(s.willReplay());assert(s.replay()&&g_spriteLayerBank->pixel==0x81123456u);
        assert(!s.willReplay());
        g_spriteLayerBank->pixel=0x80223344u;assert(s.accept());assert(!s.accept());
    }
    assert(g_vdp1ColorBanks[0].pixel==0x80223344u&&g_vdp1ReplayScratch.id==old0);
    assert(g_vdp1ColorBanks[1].pixel==0xFFABCDEFu&&replayCalls==1);
    {NeptuneVdp1FrameScope s;assert(s.begin(frame(1,4),3,true));failReplayDraw=true;
     assert(s.willReplay());assert(!s.replay());assert(!s.willReplay());failReplayDraw=false;} // abort before present
    assert(g_vdp1ColorBanks[1].pixel==0xFFABCDEFu);
    {NeptuneVdp1FrameScope s;assert(!s.begin(frame(1,5),3,true));}
    normal(1,5,0,3);normal(1,6,1,4);
    {NeptuneVdp1FrameScope s;assert(!s.begin(frame(1,8),3,true));} // gap
    normal(1,8,0,5);normal(1,9,1,6);
    {NeptuneVdp1FrameScope s;assert(!s.begin(frame(2,10),3,true));} // new overlay
    normal(2,10,0,7);normal(2,11,1,8);
    {NeptuneVdp1FrameScope s;assert(!s.begin(frame(2,12),0,true));} // new metadata layout
    releaseVdp1HistoryFrameResources();assert(!g_vdp1ReplayScratch.allocated);
    normal(3,1,0,9);normal(3,2,1,10);
    failStorage=true;
    {NeptuneVdp1FrameScope s;assert(!s.begin(frame(3,3),3,true));}
    failStorage=false;
    {NeptuneVdp1FrameScope s;assert(!s.begin(frame(3,4),3,false));} // blocked epoch
    normal(4,5,0,11);normal(4,6,1,12);
    failReplayPrepare=true;
    {NeptuneVdp1FrameScope s;assert(!s.begin(frame(4,7),3,true));}
    failReplayPrepare=false;
    releaseVdp1HistoryFrameResources();
    normal(5,1,0,0x80112233u);normal(5,2,1,0xFF556677u);
    {NeptuneVdp1FrameScope s;assert(s.begin(frame(5,3),3,true));
     assert(!s.accept());} // a store without replay is not retention
    assert(g_vdp1ColorBanks[0].pixel==0x80112233u);
    {NeptuneVdp1FrameScope s;assert(!s.begin(frame(5,4),3,true));}
    releaseVdp1HistoryFrameResources();
    assert(g_spriteLayerBank==&g_vdp1ColorBanks[0]);
    // Generic in-place mode: no scratch resources, no replay invocation,
    // both physical bank identities remain stable across retained frames.
    normal(6,1,0,0x80112233u);normal(6,2,1,0xff556677u);
    const unsigned id0=g_vdp1ColorBanks[0].id,id1=g_vdp1ColorBanks[1].id;
    const unsigned calls=replayCalls,allocations=nextId;
    failReplayPrepare=true;failReplayDraw=true;failStorage=true;
    for(unsigned pub=3;pub<=6;++pub){
        const unsigned b=(pub-1)&1u;
        NeptuneVdp1FrameScope s;assert(s.begin(frame(6,pub),3,true,true));
        assert(g_spriteLayerBank==&g_vdp1ColorBanks[b]);
        assert(s.preservesInPlace() && !s.willReplay() && !s.directRetained());
        assert(s.replay());assert(!s.replay());
        const unsigned previous=g_spriteLayerBank->pixel;
        assert(previous==(pub<=4?(b?0xff556677u:0x80112233u):pub-2));
        g_spriteLayerBank->pixel=pub;
        assert(s.accept()&&s.directRetained()&&s.retained()&&!s.replayed());
        assert(!s.accept());
    }
    assert(!g_vdp1ReplayScratch.allocated && replayCalls==calls && nextId==allocations);
    assert(g_vdp1ColorBanks[0].id==id0&&g_vdp1ColorBanks[1].id==id1);
    failReplayPrepare=failReplayDraw=failStorage=false;
    {NeptuneVdp1FrameScope s;assert(s.begin(frame(6,7),3,true,true));assert(s.replay());
     g_spriteLayerBank->pixel=0xdeadbeefu;} // in-place abort invalidates both histories
    {NeptuneVdp1FrameScope s;assert(!s.begin(frame(6,8),3,true,true));}
    normal(6,8,0,20);normal(6,9,1,21);
    {NeptuneVdp1FrameScope s;assert(s.begin(frame(6,10),3,true,true));assert(!s.accept());}
    {NeptuneVdp1FrameScope s;assert(!s.begin(frame(6,11),3,true,true));}
    normal(7,1,0,22);normal(7,2,1,23);
    {NeptuneVdp1FrameScope s;assert(s.begin(frame(7,3),3,true,false));assert(s.willReplay());
     assert(s.replay()&&s.accept()&&s.retained()&&!s.directRetained());}
    releaseVdp1HistoryFrameResources();
    std::puts("PASS live bank selection, replay/direct retention, stable descriptors, failure/reset containment");
}
