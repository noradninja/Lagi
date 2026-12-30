#include "field/fieldCutsceneTask3.h"

// Observation only: the request service logs independently of the field
// counter, so correlate the actual owner and value at the existing call site.
static void lagiTraceFieldSoundOwner(const char* event, const void* owner,
    const void* field, unsigned state, unsigned counter, unsigned before,
    unsigned after, unsigned sound)
{
    static unsigned remaining = 192;
    if (!remaining) return;
    --remaining;
    lagi::platform::logging::writef(
        "[FieldSoundOwner] event=%s owner=%p field=%p state=%u counter=%u before=%u after=%u sound=%u\n",
        event, owner, field, state, counter, before, after, sound);
}

// FLD_A7 06066404 adjusts the starting and ending yaw. 06069106
// tracks the moving segment with the existing angular camera task.
static void skyTransporterSegment_contextCallback_0605c9b4(s_skyTransporterSegment* pThis)
{
    pThis->m30_modelCtx.m18_visibilityFlags |= 1;
    auto* pFieldData=getFieldSpecificData_A7();
    const int counter=pFieldData->m276;
    if(counter==7)startFieldScript(0xD,0x5D5);
    auto* script=getFieldTaskPtr()->m8_pSubFieldData->m34C_ptrToE;
    lagi::platform::logging::writef("[A7TransportCamera] stage=request counter=%d script=%p storage=%p selected=%u\n",
        counter, static_cast<void*>(script), static_cast<void*>(script ? script->m8C : nullptr),
        unsigned(counter==0 || counter==7));
    if((counter==0 || counter==7) && script && script->m8C) {
        const int count=counter==0?5:6;
        auto ea=gFLD_A7->getSaturnPtr(counter==0?0x06081258:0x06081330);
        const u32 yaw=u32(u16(pThis->m2A_angle))<<16;
        std::vector<s_scriptData2> path;
        for(int i=0;i<count;++i,ea=ea+36) {
            const auto ticks=readSaturnU32(ea);
            if(!ticks || ticks>600)break;
            path.push_back({ticks,readSaturnU32(ea+4),readSaturnU32(ea+8)+yaw,
                readSaturnU32(ea+12),readSaturnU32(ea+16),readSaturnU32(ea+20),
                readSaturnU32(ea+24)+yaw,readSaturnU32(ea+28),readSaturnU32(ea+32)});
        }
        const auto terminal=readSaturnU32(ea);
        lagi::platform::logging::writef("[A7TransportCamera] stage=decode counter=%d expected=%d actual=%u terminal=%u\n",
            counter,count,unsigned(path.size()),unsigned(terminal));
        if(int(path.size())==count && !terminal) {
            path.push_back({});
            // The sibling retains the reference. Use field-owned storage.
            script->m8C->swap(path);
            cutsceneTaskInitSub3(pThis,*script->m8C,0,&pThis->mC_pos,1);
            lagi::platform::logging::writef("[A7Transport] camera=%d keys=%d\n",counter,count);
        }
    }
