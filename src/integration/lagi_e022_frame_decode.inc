// Included after the shared native camera and animation functions.
#include "lagi/e022_packet_view.h"
#include "lagi/e022_actor_registry.h"
namespace {
bool e022FrameView(sStreamingFile* s,lagi::E022PacketView& out){
    const auto& m=s->m28;
    if(!s->m0_buffer||!m.m3C||!m.m38||!m.m34_pBufferRead||s->m4_bufferSize!=0x20000)return false;
    const auto base=reinterpret_cast<std::uintptr_t>(s->m0_buffer),begin=reinterpret_cast<std::uintptr_t>(m.m3C),
        end=reinterpret_cast<std::uintptr_t>(m.m38),cursor=reinterpret_cast<std::uintptr_t>(m.m34_pBufferRead);
    if(begin<base||end<=begin||end-base>s->m4_bufferSize||cursor<begin||cursor>=end)return false;
    lagi::E022PacketView view{m.m3C,end-begin,cursor-begin,16};
    if(!view.valid())return false;
    const auto n=view.u32(0),readable=std::min(m.m24_currentPositionInFile,s->m198.m18_fileSize);
    if(n<16||n>view.capacity||m.m28>readable||n>readable-m.m28)return false;
    view.bytes=n;out=view;return true;
}
bool e022FrameActor(sStreamingFile* s,unsigned slot){
    const auto& e=s->mC8_cutsceneEntities[slot];
    auto* root=lagi::tasks::find_linked_work_area_task(currentResTask);
    auto* task=lagi::tasks::find_linked_work_area_task(e.m4_pOwner);
    if(!root||root->isFinished()||!task||task->isFinished()||!e.m8_p3dModel)return false;
    bool direct=false;for(auto* c=root->m4_pSubTask;c;c=c->m0_pNextTask)if(c==task)direct=true;
    if(!direct)return false;
    if(slot==0){
        auto* d=lagi::tasks::find_linked_work_area_task(gDragonState);
        if(!d||d->isFinished()||e.m0_compressionType!=3||e.m8_p3dModel!=&gDragonState->m28_dragon3dModel||
           npcData0.m70_npcPointerArray[8].workArea!=e.m4_pOwner)return false;
    }else if(e.m0_compressionType!=1||!lagi::e022Actors.owns(s,slot,e.m4_pOwner,e.m8_p3dModel))return false;
    const auto n=e.m8_p3dModel->m12_numBones;
    constexpr unsigned bones[]={32,17,17,1};
    return n&&n<=bones[slot]&&(slot==0||n==bones[slot])&&e.m8_p3dModel->m2C_poseData.size()>=n;
}
s32 e022DecodeNativeFrame(sStreamingFile* s){
    auto& m=s->m28;
    if(m.m0!=4||m.m88>m.m84_frameIndex)return -1; // ordinary parser retry
    auto reject=[&](){m.m0=-1;return -1;};
    lagi::E022PacketView view;lagi::E022FramePlan plan;
    if(m.m88>=3888||!e022FrameView(s,view)||!lagi::decodeE022Frame(view,plan))return reject();
    for(unsigned slot=0;slot<4;++slot)if(!e022FrameActor(s,slot))return reject();
    // Every command has been validated before modifying camera or poses.
    if(!m.m88)cutsceneCommand0Sub0(s);
    if(m.m14){cutsceneCommand0Sub1(s);m.m14=0;}
    m.m88+=2;
    for(unsigned i=0;i<plan.count;++i){
        const auto& c=plan.commands[i];
        std::array<u8,385> payload{}; // largest payload 384, plus safe text terminator
        if(!view.copy(c.offset+8,payload.data(),c.length-8))return reject();
        switch(c.opcode){
        case 0:cutsceneCommand0Sub2_updateCamera(payload.data());break;
        case 1:setupVDP2StringRendering(3,0x19,0x26,2);VDP2DrawString(reinterpret_cast<char*>(payload.data()));m.m1C=1;break;
        case 2:clearVdp2TextArea();m.m1C=0;break;
        default:cutsceneCommand0Sub3_updateAnimation(s,c.opcode-16,payload.data());break;
        }
    }
    return 0;
}
}
