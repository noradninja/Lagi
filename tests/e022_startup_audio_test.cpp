#include "lagi/e021_dispatch_gate.h"
#include "lagi/native_task_disposal.h"
#include "lagi/native_e022_audio.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <unordered_map>
#include <vector>
struct s_task{bool finished{};s_task* m4_pSubTask{},*m0_pNextTask{};bool isFinished(){return finished;}void markFinished(){finished=true;}};
struct s_workArea{s_task task; s_task* getTask(){return &task;}static void* operator new(std::size_t n){return ::operator new(n);}static void operator delete(void* p){::operator delete(p);}};
template<class T>struct s_workAreaTemplate:s_workArea{struct TypedTaskDefinition{void(*init)(T*);void(*update)(T*);void(*draw)(T*);void(*del)(T*);};};
struct sTownOverlay{std::string m_name="TWN_E022.PRG";};
static sTownOverlay overlay;static auto* gCurrentTownOverlay=&overlay;
static s_workArea manager,owner,foreign;static auto* gModuleManager=&manager;static auto* townDebugTask2=&owner;
static std::unordered_map<const void*,s_task*> linked;
static std::unordered_map<void*,lagi::tasks::WorkAreaDisposer> disposers;
namespace lagi::tasks{
s_task* find_linked_work_area_task(const void* p){auto i=linked.find(p);return i==linked.end()?nullptr:i->second;}
void register_work_area_disposer(void* p,WorkAreaDisposer d){assert(disposers.emplace(p,d).second);}
}
static void attach(s_workArea* a,s_workArea* p=nullptr){linked[a]=&a->task;if(p){a->task.m0_pNextTask=p->task.m4_pSubTask;p->task.m4_pSubTask=&a->task;}}
template<class T>T* createSubTask(s_workArea* p){auto* t=new T;attach(t,p);return t;}
static std::string directory,missing;static int discNumber=1;
namespace lagi::disc{
bool mounted(){return true;}int selected_disc(){return discNumber;}
bool read_file(const char* name,std::vector<std::uint8_t>& out){std::ifstream f(directory+name,std::ios::binary);if(!f)return false;out.assign(std::istreambuf_iterator<char>(f),{});return true;}
bool file_size(const char* name,std::uint32_t& n){if(missing==name)return false;std::ifstream f(directory+name,std::ios::binary|std::ios::ate);if(!f)return false;n=static_cast<std::uint32_t>(f.tellg());return true;}
}
using P=lagi::E021AudioPhase;static P phase=P::Idle;static std::uint32_t generation{};static bool worker=true,acceptPrepare=true,acceptStart=true;static unsigned starts{},retires{};
bool lagiE021AudioWorkerAvailable(){return worker;}
bool lagiQueueE022PrepareAudio(std::uint32_t g){assert(g>generation);generation=g;phase=acceptPrepare?P::Preparing:P::Failed;return acceptPrepare;}
P lagiE022AudioPhase(std::uint32_t g){return g==generation?phase:P::Idle;}
bool lagiQueueE022StartAudio(std::uint32_t g){assert(g==generation&&phase==P::Ready);if(!acceptStart)return false;++starts;phase=P::Starting;return true;}
bool lagiQueueE022RetireAudio(std::uint32_t g,bool completed){assert(g==generation);assert(!completed||phase==P::Started);++retires;phase=P::Retiring;return true;}
#include "../src/integration/lagi_e022_startup_audio.inc"
static void dispose(){auto* p=e022AudioOwner.task;assert(p&&p->task.finished&&owner.task.m4_pSubTask==&p->task);owner.task.m4_pSubTask=p->task.m0_pNextTask;linked.erase(p);auto d=disposers.at(p);disposers.erase(p);d(p);}
int main(int argc,char** argv){assert(argc==2);directory=std::string(argv[1])+"/";attach(&manager);attach(&owner,&manager);attach(&foreign,&manager);
    assert(!lagiPrepareE022StartupAudio(&owner,&overlay));auto& g=lagi::e021DispatchGate;assert(g.queue(&manager)&&g.release(&manager,true,true,true,true)&&g.enter(&manager,9,0,"TWN_E021.PRG")&&g.retire(&manager)&&g.following(&manager)&&g.releaseE022(&manager,0xc,0xd,true,true)&&g.enterE022(&manager,0xd,10,0,"TWN_E022.PRG")&&g.bindE022Owner(&manager,&owner,true,true));
    assert(!lagiPrepareE022StartupAudio(&foreign,&overlay));discNumber=2;assert(!lagiPrepareE022StartupAudio(&owner,&overlay));discNumber=1;missing="E22SE.BIN";assert(!lagiPrepareE022StartupAudio(&owner,&overlay));missing.clear();
    assert(lagiPrepareE022StartupAudio(&owner,&overlay)&&generation==1&&!lagiE022StartupAudioReady(&owner));assert(!lagiPrepareE022StartupAudio(&owner,&overlay));auto tick=[](){E022StartupSound::Update(e022AudioOwner.task);};tick();assert(!starts);phase=P::Ready;acceptStart=false;tick();assert(!starts);acceptStart=true;tick();assert(starts==1&&phase==P::Starting);tick();phase=P::Started;tick();assert(!lagiE022StartupAudioReady(&owner));dispose();assert(lagiE022StartupAudioReady(&owner)&&!lagiE022StartupAudioFault(&owner));
    bool fault=true;assert(!lagiRetireE022StartupAudio(&owner,true,fault)&&retires==1);phase=P::Retired;assert(lagiRetireE022StartupAudio(&owner,true,fault)&&!fault);
    assert(lagiPrepareE022StartupAudio(&owner,&overlay)&&generation==2);assert(!lagiRetireE022StartupAudio(&owner,false,fault));dispose();assert(!lagiRetireE022StartupAudio(&owner,false,fault)&&retires==1);phase=P::Ready;assert(!lagiRetireE022StartupAudio(&owner,false,fault)&&retires==2);phase=P::Retired;assert(lagiRetireE022StartupAudio(&owner,false,fault)&&fault);
    acceptPrepare=false;assert(!lagiPrepareE022StartupAudio(&owner,&overlay)&&generation==3&&lagiE022StartupAudioFault(&owner));dispose();assert(!lagiRetireE022StartupAudio(&owner,false,fault));phase=P::Retired;assert(lagiRetireE022StartupAudio(&owner,false,fault)&&fault);
    assert(disposers.empty());std::cout<<"E022 native startup audio task lifecycle: PASS\n";
}
