#include "lagi/e021_dispatch_gate.h"
#include "lagi/native_task_disposal.h"
#include <array>
#include <cstdint>
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>
using s32=int;
struct s_task{bool finished{};s_task* m4_pSubTask{};s_task* m0_pNextTask{};bool isFinished(){return finished;}void markFinished(){finished=true;}};
struct s_workArea{s_task* task{};s_task* getTask(){return task;}static void* operator new(std::size_t n){return ::operator new(n);}static void operator delete(void* p){::operator delete(p);}};
template<class T>struct s_workAreaTemplate:s_workArea{struct TypedTaskDefinition{void(*init)(T*);void(*update)(T*);void(*draw)(T*);void(*del)(T*);};};
static std::unordered_map<const void*,s_task*> linked;
static std::unordered_map<void*,lagi::tasks::WorkAreaDisposer> disposers;
namespace lagi::tasks{
s_task* find_linked_work_area_task(const void* p){auto i=linked.find(p);return i==linked.end()?nullptr:i->second;}
void register_work_area_disposer(void* p,WorkAreaDisposer d){assert(disposers.emplace(p,d).second);}
}
static void attach(s_workArea* p,s_workArea* parent=nullptr){p->task=new s_task;linked.emplace(p,p->task);if(parent){p->task->m0_pNextTask=parent->task->m4_pSubTask;parent->task->m4_pSubTask=p->task;}}
static void unlink(s_workArea* p,s_workArea* parent){if(parent){auto** at=&parent->task->m4_pSubTask;while(*at&&*at!=p->task)at=&(*at)->m0_pNextTask;assert(*at);*at=p->task->m0_pNextTask;}delete p->task;linked.erase(p);}
template<class T>T* createSubTask(s_workArea* parent){auto* t=new T;attach(t,parent);return t;}
struct sTownOverlay{std::string m_name="TWN_E022.PRG";unsigned m_base=0x06054000,m_dataSize=49208;const std::uint8_t* m_data{};};
using sVec3_FP=std::array<int,3>;
struct Pose{sVec3_FP m0_translation{},mC_rotation{};};
struct DefaultPose{std::vector<Pose> m0_bones=std::vector<Pose>(32);};
struct Model{unsigned m12_numBones=32;std::vector<Pose> m2C_poseData=std::vector<Pose>(32);std::vector<int> m3C_boneMatrices=std::vector<int>(32);DefaultPose* m34_pDefaultPose{};};
struct s_dragonState:s_workArea{Model m28_dragon3dModel;unsigned mC_dragonType=1,m14_modelIndex=4,m18_shadowModelIndex=5;};
struct Slot{unsigned m0_compressionType{};s_workArea* m4_pOwner{};Model* m8_p3dModel{};};
struct sStreamingFile{std::array<Slot,16> mC8_cutsceneEntities{};};
struct sCutsceneTask:s_workArea{sStreamingFile* m0{};};
struct Npc{s_workArea* workArea{};};
static struct{std::array<Npc,16> m70_npcPointerArray;}npcData0;
static sTownOverlay overlay;static auto* gCurrentTownOverlay=&overlay;
static s_workArea manager,owner,resource,mainLogic;
static auto* gModuleManager=&manager;static auto* townDebugTask2=&owner;static auto* currentResTask=&resource;static auto* twnMainLogicTask=&mainLogic;
static sCutsceneTask cutscene;static auto* gCutsceneTask=&cutscene;static sStreamingFile stream,foreignStream;
static s_dragonState dragon;static auto* gDragonState=&dragon;static DefaultPose defaults;
static int sounds{},submits{},animations{},matrices{};
static int townIsCutsceneDone(){return 0;}
static void playSystemSoundEffect(int s){assert(s==11);++sounds;}
static void initMatrixToIdentity(int* m){*m=1;}
static void translateMatrix(const sVec3_FP&,int* m){assert(*m==1);*m=2;}
static void rotateMatrixZYX(const sVec3_FP*,int* m){assert(*m==2);*m=3;++matrices;}
static void submitModelAndShadowModelToRendering(Model* m,unsigned i,unsigned j,sVec3_FP*,sVec3_FP*,int){assert(m==&dragon.m28_dragon3dModel&&i==4&&j==5);++submits;}
static void setupModelAnimation(Model*,void*){++animations;}
struct sKernelScriptFunctions{std::map<unsigned,std::pair<int(*)(int),const char*>> m_oneArg;};
#include "../src/integration/lagi_e022_dragon_task.inc"
static void dispose(E022DragonTask* p){assert(p->task->finished);E022DragonTask::Delete(p);unlink(p,&resource);auto d=disposers.at(p);disposers.erase(p);d(p);}
int main(int argc,char** argv){assert(argc==2);std::ifstream f(argv[1],std::ios::binary);assert(f);std::vector<std::uint8_t> data{std::istreambuf_iterator<char>(f),{}};assert(data.size()==49208);overlay.m_data=data.data();attach(&manager);attach(&owner,&manager);attach(&resource,&owner);attach(&mainLogic,&owner);attach(&cutscene,&mainLogic);attach(&dragon,&manager);cutscene.m0=&stream;dragon.m28_dragon3dModel.m34_pDefaultPose=&defaults;
    sKernelScriptFunctions funcs;lagiBindE022DragonScriptFunctions(funcs);auto setup=funcs.m_oneArg.at(0x060586b2).first;assert(setup(0x0605e044)==-1);
    auto& g=lagi::e021DispatchGate;assert(g.queue(&manager)&&g.release(&manager,true,true,true,true)&&g.enter(&manager,9,0,"TWN_E021.PRG")&&g.retire(&manager)&&g.following(&manager)&&g.releaseE022(&manager,0xc,0xd,true,true)&&g.enterE022(&manager,0xd,10,0,"TWN_E022.PRG")&&g.bindE022Owner(&manager,&owner,true,true));
    assert(setup(0)==-1);assert(setup(0x0605e044)==0);auto* task=e022Dragon.child;assert(task&&animations==1);assert(setup(0x0605e044)==-1);assert(lagiE022DragonCanDecode(&stream,384)&&!lagiE022DragonCanDecode(&foreignStream,384)&&!lagiE022DragonCanDecode(&stream,383));
    auto& model=dragon.m28_dragon3dModel;model.m2C_poseData[8].mC_rotation[2]=0xee68f3;E022DragonTask::Update(task);model.m2C_poseData[8].mC_rotation[2]=0xaa24ae;E022DragonTask::Update(task);assert(sounds==1);E022DragonTask::Draw(task);assert(matrices==32&&submits==1);
    bool fault=true;assert(!lagiE022DragonRetired(&owner,fault));assert(!lagiDetachE022Dragon(&foreignStream));assert(lagiDetachE022Dragon(&stream));assert(!lagiE022DragonCanDecode(&stream,384));assert(!stream.mC8_cutsceneEntities[0].m4_pOwner);model.m2C_poseData[0].m0_translation={9,9,9};defaults.m0_bones[0].m0_translation={1,2,3};dispose(task);assert(model.m2C_poseData[0].m0_translation==defaults.m0_bones[0].m0_translation);assert(!npcData0.m70_npcPointerArray[8].workArea);assert(lagiE022DragonRetired(&owner,fault)&&!fault);
    assert(setup(0x0605e044)==0);task=e022Dragon.child;task->task->markFinished();dispose(task);assert(lagiE022DragonRetired(&owner,fault)&&fault);assert(!stream.mC8_cutsceneEntities[0].m4_pOwner);
    unlink(&dragon,&manager);unlink(&cutscene,&mainLogic);unlink(&mainLogic,&owner);unlink(&resource,&owner);unlink(&owner,&manager);unlink(&manager,nullptr);assert(linked.empty()&&disposers.empty());std::cout<<"E022 dragon scheduler task lifecycle: PASS\n";
}
