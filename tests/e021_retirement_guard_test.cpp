#include "lagi/e021_native_playback.h"
#include <cassert>
using s32=int;
struct Task{bool finished{};void markFinished(){finished=true;}};
struct sStreamingFile{struct {int m0=4;} m28;} stream;
struct sCutsceneTask{
    sStreamingFile* m0{};Task task;
    Task* getTask(){return &task;}
    static void Draw(sCutsceneTask*);
    static void Delete(sCutsceneTask*);
    static void cutsceneDrawSub0(sCutsceneTask*,int);
} cutscene;
static int owner;static int* townDebugTask2=&owner;
static sCutsceneTask* gCutsceneTask=&cutscene;
static bool e021=true,linked=true,retireReady=true,natural=false;
static unsigned stops{},deletes{},updates{},inputs{};
static struct{struct{int m20_stopped=1;}m0_fade0;}g_fadeControls;
static struct{struct{struct{struct{unsigned m8_newButtonDown{};}m0_current;}m0_inputDevices[2];}m4514;}graphicEngineStatus;
static struct{int mF0{},mF4=1;}npcData0;
static int gCutsceneFlags{},KEY_CODE_F12{};
static int readKeyboardToggle(int){return 0;}
static bool e021TownCurrent(){return e021;}
static bool e021OwnsStream(sStreamingFile* s){return linked&&gCutsceneTask&&s==gCutsceneTask->m0;}
static bool e021StreamRetirementReady(){return retireReady;}
namespace lagi::tasks{static Task* find_linked_work_area_task(const void* p){return linked&&p==&cutscene?&cutscene.task:nullptr;}}
static s32 scriptFunction_605861eSub0Sub0(sStreamingFile* s){assert(s);return s->m28.m0;}
static void stopPCMStreaming(sStreamingFile* s){assert(s);++stops;s->m28.m0=5;}
static void updateCutsceneStreaming(sStreamingFile* s){assert(s);++updates;if(natural)s->m28.m0=5;}
void sCutsceneTask::cutsceneDrawSub0(sCutsceneTask*,int){++inputs;}
void sCutsceneTask::Delete(sCutsceneTask*){++deletes;}
#include "callbacks.inc"
int main(){
    using namespace lagi;
    cutscene.m0=&stream;
    auto token=e021NativePlayback.begin(&owner);assert(token.owner&&e021NativePlayback.attach(&owner,&stream,2));
    assert(!townIsCutsceneDone());
    linked=false;assert(townIsCutsceneDone()&&e021NativePlayback.hasChildFault(token));linked=true;
    e021NativePlayback.beforeStop(&stream);assert(e021NativePlayback.retire(token));
    token=e021NativePlayback.begin(&owner);assert(token.owner);
    // Natural completion must not retire a task whose font still borrows it.
    retireReady=false;natural=true;sCutsceneTask::Draw(&cutscene);
    assert(updates==1&&inputs==1&&!cutscene.task.finished&&stream.m28.m0==5);
    sCutsceneTask::Draw(&cutscene);assert(stops==1&&updates==1&&!cutscene.task.finished);
    assert(townDeleteCutscene()==-1&&stops==2&&!deletes&&!cutscene.task.finished);
    retireReady=true;assert(townDeleteCutscene()==0&&stops==3&&cutscene.task.finished&&!deletes);
    cutscene.task.finished=false;stream.m28.m0=-1;retireReady=false;
    sCutsceneTask::Draw(&cutscene);assert(stops==4&&!cutscene.task.finished);
    retireReady=true;sCutsceneTask::Draw(&cutscene);assert(stops==5&&cutscene.task.finished);
    cutscene.task.finished=false;cutscene.m0=nullptr;assert(townIsCutsceneDone());
    sCutsceneTask::Draw(&cutscene);assert(cutscene.task.finished&&stops==5);
    assert(e021NativePlayback.cancel(token)&&e021NativePlayback.retire(token));
    // Ordinary town path retains its original delete behavior.
    e021=false;cutscene.m0=&stream;stream.m28.m0=4;cutscene.task.finished=false;
    assert(!townIsCutsceneDone()&&townDeleteCutscene()==0&&deletes==1&&cutscene.task.finished);
}
