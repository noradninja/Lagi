#include <array>
#include <cassert>
#include <unordered_map>
#include <vector>
#include <string>
#include "lagi/native_e021_stream_actor.h"
struct s_task{bool finished{};s_task* m4_pSubTask{},*m0_pNextTask{};bool isFinished(){return finished;}};
struct s_workArea{s_task task;};
static std::unordered_map<const void*,s_task*> linked;
namespace lagi::tasks{s_task* find_linked_work_area_task(const void* p){auto i=linked.find(p);return i==linked.end()?nullptr:i->second;}}
struct Bundle{std::array<std::uint8_t,15964> bytes;std::uint8_t* getRawBuffer(){return bytes.data();}};
struct s_3dModel{s_workArea* m0_pOwnerTask;unsigned m12_numBones=32,mC_modelIndexOffset=4;std::vector<int> m2C_poseData=std::vector<int>(32);Bundle* m4_pModelFile;};
struct sStreamingFile{struct Entry{unsigned m0_compressionType;s_workArea* m4_pOwner;s_3dModel* m8_p3dModel;};std::array<Entry,16> mC8_cutsceneEntities;};
struct Cutscene:s_workArea{sStreamingFile* m0;};
static Cutscene stream,otherStream;static sStreamingFile data,otherData;static Cutscene* gCutsceneTask=&stream;
struct Overlay{std::string m_name="TWN_E021.PRG";};static Overlay overlay;static Overlay* gCurrentTownOverlay=&overlay;
static bool e021Linked(const void* p){auto* t=lagi::tasks::find_linked_work_area_task(p);return t&&!t->finished;}
#include "../src/integration/lagi_e021_stream_actor.inc"
int main(){
    s_workArea actor,child,foreign,replacement,newChild;Bundle bundle{},nextBundle{};
    s_3dModel model{&actor,32,4,std::vector<int>(32),&bundle},nextModel{&replacement,32,4,std::vector<int>(32),&nextBundle};
    for(auto* p:{static_cast<s_workArea*>(&stream),static_cast<s_workArea*>(&otherStream),&actor,&child,&foreign,&replacement,&newChild})linked[p]=&p->task;
    stream.m0=&data;otherStream.m0=&otherData;data.mC8_cutsceneEntities[0]={1,&actor,&model};actor.task.m4_pSubTask=&child.task;
    auto publish=[&](unsigned e=0,std::size_t size=15964,unsigned units=0x4000){return lagiPublishE021StreamActor(&data,e,&actor,&model,bundle.bytes.data(),size,13472,units);};
    LagiE021StreamActor receipt;assert(!publish(2)&&!publish(0,15963)&&!publish(0,15964,0xffff));assert(!lagiQueryE021StreamActor(0,receipt));
    overlay.m_name="TWN_E011.PRG";assert(!publish());assert(!lagiQueryE021StreamActor(0,receipt));overlay.m_name="TWN_E021.PRG";
    assert(publish());assert(lagiQueryE021StreamActor(0,receipt)&&receipt.owner==&actor&&receipt.model==&model);
    assert(!lagiClaimE021StreamDraw(receipt,&foreign));assert(lagiClaimE021StreamDraw(receipt,&child));assert(!lagiClaimE021StreamDraw(receipt,&child)&&lagiE021StreamDrawClaimed(&actor));
    child.task.finished=true;assert(!lagiE021StreamDrawClaimed(&actor));child.task.finished=false;
    lagiReleaseE021StreamDraw(receipt,&foreign);assert(lagiE021StreamDrawClaimed(&actor));
    gCutsceneTask=&otherStream;assert(!lagiQueryE021StreamActor(0,receipt)&&!lagiE021StreamDrawClaimed(&actor));gCutsceneTask=&stream;
    // Reuse entity slot before old owner disposal; stale receipt cannot claim
    // or release the replacement actor, nor erase its publication.
    data.mC8_cutsceneEntities[0]={1,&replacement,&nextModel};replacement.task.m4_pSubTask=&newChild.task;
    assert(lagiPublishE021StreamActor(&data,0,&replacement,&nextModel,nextBundle.bytes.data(),15964,13440,0x4000));
    LagiE021StreamActor next;assert(lagiQueryE021StreamActor(0,next)&&next.serial!=receipt.serial);assert(!lagiClaimE021StreamDraw(receipt,&child));
    assert(lagiClaimE021StreamDraw(next,&newChild));lagiReleaseE021StreamDraw(receipt,&newChild);lagiForgetE021StreamActor(&actor);assert(lagiE021StreamDrawClaimed(&replacement));
    linked.erase(&replacement);assert(!lagiQueryE021StreamActor(0,next)&&!lagiE021StreamDrawClaimed(&replacement));linked[&replacement]=&replacement.task;
    lagiReleaseE021StreamDraw(next,&newChild);assert(!lagiE021StreamDrawClaimed(&replacement));lagiForgetE021StreamActor(&replacement);assert(!lagiQueryE021StreamActor(0,next));
}
