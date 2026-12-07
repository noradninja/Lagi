"""Exercise exact retirement and successor receipt sites with controlled services.
Not a complete native scheduler or Vita link test.
"""
from pathlib import Path
import os
import subprocess
import tempfile

repo = Path(__file__).resolve().parents[1]
owner = (repo/'src/integration/lagi_e021_owner.inc').read_text()
a = owner.index('void disposeE021Owner(void* area){')
b = owner.index('\n}', a) + 2
owner = owner[a:b]
dispatch = (repo/'cmake/native_e021_dispatch.cmake').read_text()
a = dispatch.index('        if(gGameStatus.m4_gameStatus==0x0c){')
b = dispatch.index('}]=] 1 source)', a) + 1
dispatch = dispatch[a:b]
fixture = r'''
#include "lagi/e021_dispatch_gate.h"
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>
struct s_workArea{static void operator delete(void* p){std::free(p);}};
struct townDebugTask2Function:s_workArea{};
struct s_moduleManager{townDebugTask2Function* m8{};} manager,foreign;
static s_moduleManager* gModuleManager=&manager;
static townDebugTask2Function* townDebugTask2{};
static struct{int m4_gameStatus=0xc,m2{},m8_nextGameStatus{};} gGameStatus;
static struct{townDebugTask2Function* parent{};s_moduleManager* manager{};
    struct{struct{std::uint64_t generation{};}token;}entry;
    bool authorized{},deleted{},held{};} e021Owner;
static bool linked{};
namespace lagi::tasks{bool find_linked_work_area_task(const void*){return linked;}}
static std::vector<std::string> messages;
namespace lagi::platform::logging{
    template<class... Args>void writef(const char* f,Args... args){char buf[256];
        if constexpr(sizeof...(args)>0)std::snprintf(buf,sizeof buf,f,args...);
        else std::snprintf(buf,sizeof buf,"%s",f);
        messages.emplace_back(buf);}
}
static void e021OwnerHold(const char*){e021Owner.held=true;lagi::e021DispatchGate.fail(e021Owner.manager);}
static unsigned requests{};
static void exitMenuTaskSub1TaskDrawSub1(s_moduleManager* m,unsigned status){
    assert(m==&manager&&status==0xc);++requests;gGameStatus.m8_nextGameStatus=0xd;
}
#include "dispose.inc"
static void tick(s_moduleManager* pWorkArea){
#include "dispatch.inc"
}
int main(){
    using namespace lagi;
    for(int scenario=0;scenario<7;++scenario){
        e021DispatchGate={};gGameStatus={};e021Owner={};messages.clear();requests=0;linked=false;
        assert(e021DispatchGate.queue(&manager)&&e021DispatchGate.release(&manager,true,true,true,true));
        assert(e021DispatchGate.enter(&manager,9,0,"TWN_E021.PRG"));
        auto* p=static_cast<townDebugTask2Function*>(std::malloc(sizeof(townDebugTask2Function)));
        assert(p);new(p) townDebugTask2Function;
        e021Owner.parent=p;e021Owner.manager=&manager;e021Owner.entry.token.generation=42;
        e021Owner.authorized=scenario!=1;e021Owner.deleted=scenario!=2;e021Owner.held=scenario==3;
        linked=scenario==4;gGameStatus.m8_nextGameStatus=scenario==5?0x49:0;
        if(scenario==6)assert(e021DispatchGate.fail(&manager));
        manager.m8=nullptr;townDebugTask2=nullptr;
        tick(&manager);assert(!requests&&messages.empty());
        disposeE021Owner(p);
        if(scenario){assert(messages.empty());tick(&manager);assert(!requests);continue;}
        assert(messages.size()==1&&messages[0]=="[E021] owner retired generation=42\n");
        assert(!e021Owner.parent&&e021DispatchGate.retired(&manager));
        tick(&foreign);assert(!requests);
        gGameStatus.m2=1;tick(&manager);assert(!requests);gGameStatus.m2=0;
        tick(&manager);assert(requests==1&&e021DispatchGate.phase()==E021DispatchPhase::Following);
        assert(messages.size()==2&&messages[1]=="[E021] following status queued current=0C next=0D; E022 loader held\n");
        for(int i=0;i<100;++i)tick(&manager);
        assert(requests==1&&messages.size()==2);
    }
}
'''
with tempfile.TemporaryDirectory() as temp:
    p = Path(temp)
    (p/'dispose.inc').write_text(owner)
    (p/'dispatch.inc').write_text(dispatch)
    (p/'test.cpp').write_text(fixture)
    exe = p/'test'
    subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-O1','-g','-fsanitize=address,undefined','-no-pie',
        '-DLAGI_E021_ACTIVATE=1','-I'+str(repo/'include'),str(p/'test.cpp'),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True,env={**os.environ,'ASAN_OPTIONS':'halt_on_error=1','UBSAN_OPTIONS':'halt_on_error=1'})
print('PASS: retirement and following receipts; seven scenarios; 100 repeated ticks')
