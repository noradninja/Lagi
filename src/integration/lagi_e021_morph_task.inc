#include "lagi/e021_morph.h"
#include "lagi/e021_native_playback.h"
#include "lagi/native_e021_stream_actor.h"
#include "kernel/graphicalObject.h"
#include "kernel/fileBundle.h"
#include "processModel.h"
#include "audio/systemSounds.h"
#include <memory>
namespace {
struct E021MorphTask final:s_workAreaTemplate<E021MorphTask>{
    sTownOverlay* overlay{};
    lagi::E021SceneToken token{};
    LagiE021StreamActor actor;
    lagi::E021MorphDescriptor descriptor;
    lagi::E021MorphClock clock;
    lagi::E021MorphLayout layout;
    std::vector<u8> sourceBytes,targetBytes;
    std::array<std::unique_ptr<sProcessed3dModel>,32> meshes;
    std::array<std::array<s32,3>,32> translation{};
    bool ready{};
    ~E021MorphTask(){for(auto& mesh:meshes)if(mesh)lagi::azel_bridge::retire_native_model(mesh.get());}
    lagi::E021Bytes source()const{return {sourceBytes.data(),sourceBytes.size(),0};}
    lagi::E021Bytes targets()const{return {targetBytes.data(),targetBytes.size(),0};}
    bool live(){
        LagiE021StreamActor current;
        return ready&&e021SceneLive(actor.owner,overlay)&&lagiQueryE021StreamActor(actor.entity,current)&&
            e021ActorMatches(actor,current)&&npcData0.m70_npcPointerArray[descriptor.npc].workArea==this;
    }
    bool prepare(const LagiE021StreamActor& receipt,const lagi::E021MorphDescriptor& plan,const u8* templates){
        actor=receipt;descriptor=plan;
        sourceBytes.assign(receipt.bytes,receipt.bytes+receipt.modelBytes);targetBytes.assign(templates,templates+101388);
        // Validate the complete topology and both endpoints before creating a
        // native processed model. The initial actor is not yet morphed.
        lagi::E021MorphFrame checked;
        if(!lagi::blendE021Morph(source(),actor.textureBytes,targets(),descriptor,0,checked)||
           !lagi::decodeE021MorphLayout(source(),4,0x88,actor.textureBytes,layout))return false;
        for(unsigned i=0;i<32;++i){
            const auto& l=layout.meshes[i];auto mesh=std::make_unique<sProcessed3dModel>(sourceBytes.data(),l.radius);
            if(mesh->m8_vertices.size()!=l.vertexCount||mesh->mC_Quads.size()!=l.quads.size())return false;
            for(const auto& q:mesh->mC_Quads)if(q.m14_extraData.size()!=4)return false;
            mesh->patchFilePointers(actor.textureUnits);meshes[i]=std::move(mesh);
            for(unsigned j=0;j<3;++j)translation[i][j]=lagi::e021MorphSigned(source().longword(layout.pose+i*36+j*4));
        }
        return clock.start(townGetCutsceneHalfPosition());
    }
    bool blend(unsigned fraction){
        lagi::E021MorphFrame frame;
        if(!lagi::blendE021Morph(source(),actor.textureBytes,targets(),descriptor,fraction,frame))return false;
        const lagi::E021Bytes result{frame.mesh.data(),frame.mesh.size(),0};
        // Only geometry/normal/radius data changes. All native command and
        // texture fields were patched once from the original actor's bytes.
        for(unsigned i=0;i<32;++i){const auto& l=layout.meshes[i];auto& mesh=*meshes[i];bool changed=false;
            const auto radius=lagi::e021MorphSigned(result.longword(l.radius));
            if(mesh.m0_radius.asS32()!=radius){mesh.m0_radius=radius;changed=true;}
            for(unsigned j=0;j<l.vertexCount;++j)for(unsigned k=0;k<3;++k){
                auto value=lagi::e021MorphWord(result.word(l.vertexOffset+j*6+k*2));auto& dst=mesh.m8_vertices[j][k];if(dst!=value){dst=static_cast<s16>(value);changed=true;}
            }
            for(unsigned j=0;j<l.quads.size();++j)for(unsigned v=0;v<4;++v)for(unsigned k=0;k<3;++k){
                auto value=lagi::e021MorphWord(result.word(l.quads[j]+20+v*6+k*2));auto& dst=mesh.mC_Quads[j].m14_extraData[v].m0_normals[k];if(dst!=value){dst=static_cast<s16>(value);changed=true;}
            }
            if(changed){mesh.m_vertexBuffersDirty=true;lagi::azel_bridge::retire_native_model(&mesh);}
        }
        translation=frame.localTranslation;return true;
    }
    void drawNodes(unsigned& index){
        do{
            const unsigned i=index++;const auto& node=layout.meshes[i];const auto& pose=actor.model->m2C_poseData[i];
            sVec3_FP local;if(i==0)local=pose.m0_translation;else for(unsigned j=0;j<3;++j)local[j]=translation[i][j];
            pushCurrentMatrix();translateCurrentMatrix(&local);rotateCurrentMatrixZYX(&pose.mC_rotation);
            addObjectToDrawList(meshes[i].get());if(node.child)drawNodes(index);popMatrix();
            if(!node.next)return;
        }while(index<32);
    }
    static void Update(E021MorphTask* self){
        if(!self->live()){self->getTask()->markFinished();return;}
        const auto& p=self->descriptor;
        // Original 0605903A reads pose+14: rotation Z, NOT translation.
        const auto axis=self->actor.model->m2C_poseData[p.soundBone].mC_rotation[2].asS32();
        const bool done=townIsCutsceneDone()!=0;
        if(!self->clock.update(p,done,done?0:townGetCutsceneHalfPosition(),axis,[&](unsigned t){return self->blend(t);},[]{playSystemSoundEffect(0x0b);})){
            lagi::e021NativePlayback.reportChildFault(self->token);
            lagi::platform::logging::writef("[E021] streamed morph update rejected\n");self->getTask()->markFinished();
        }
    }
    static void Draw(E021MorphTask* self){
        if(self->getTask()->isFinished()||!self->live())return;
        // 06059160 builds local matrices then submits the hierarchy. The
        // recursive native push/translate/rotate composition is equivalent.
        lagi::azel_bridge::begin_view_relative_submission_scope();
        unsigned index=0;self->drawNodes(index);
        lagi::azel_bridge::end_view_relative_submission_scope();
    }
    static void Delete(E021MorphTask* self){
        lagiReleaseE021StreamDraw(self->actor,self);
        auto& proxy=npcData0.m70_npcPointerArray[self->descriptor.npc];
        if(proxy.workArea==self)proxy={};
    }
    static TypedTaskDefinition* getTypedTaskDefinition(){static TypedTaskDefinition def={nullptr,&Update,&Draw,&Delete};return &def;}
};
s32 e021StartMorph(s32 address){
    auto* overlay=gCurrentTownOverlay;
    if(!overlay||overlay->m_name!="TWN_E021.PRG"||!e021Linked(gCutsceneTask)||townIsCutsceneDone()!=0||dramAllocatorEnd.size()<5)return -1;
    lagi::E021MorphDescriptor p;
    if(!lagi::decodeE021MorphDescriptor({overlay->m_data,overlay->m_dataSize,overlay->m_base},static_cast<u32>(address),p))return -1;
    LagiE021StreamActor actor;if(!lagiQueryE021StreamActor(p.entity,actor)||!e021SceneLive(actor.owner,overlay))return -1;
    auto& proxy=npcData0.m70_npcPointerArray[p.npc];if(proxy.pNPC||e021Linked(proxy.workArea))return -1;
    const auto& slot=dramAllocatorEnd[p.slot];auto* owner=slot.mC_fileBundle;
    if(slot.mFileName!="DRAGONM1.MCB"||slot.m4_fileSize!=101388||!e021Linked(owner)||owner->m8>=0||owner->mA>=0||!owner->m0_fileBundle||owner->m4_vd1Allocation)return -1;
    const auto* raw=owner->m0_fileBundle->getRawBuffer();if(!raw)return -1;
    auto* task=createSubTask<E021MorphTask>(actor.owner);
    if(!task)return -1;
    task->token=lagi::e021NativePlayback.captureForChild();
    task->overlay=overlay;task->descriptor=p;task->actor=actor;
    lagi::tasks::register_work_area_disposer(task,[](void* area){delete static_cast<E021MorphTask*>(area);});
    if(!task->prepare(actor,p,raw)||!lagiClaimE021StreamDraw(actor,task)){task->getTask()->markFinished();return -1;}
    task->ready=true;proxy.workArea=task;proxy.pNPC=nullptr;
    return 0;
}
}
void lagiBindE021MorphScriptFunctions(sKernelScriptFunctions& functions){
    functions.m_oneArg[0x06059258]={&e021StartMorph,"E021 streamed model morph"};
}
