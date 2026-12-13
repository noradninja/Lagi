#include "lagi/native_morph_audio.h"
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <vector>
using u32=std::uint32_t;
struct s_task {bool finished=false;void markFinished(){finished=true;}bool isFinished()const{return finished;}};
struct s_workArea {s_task task;s_task* getTask(){return &task;}};
template<class T> struct s_workAreaTemplate:s_workArea {
    struct TypedTaskDefinition{void(*init)(T*);void(*update)(T*);void(*draw)(T*);void(*del)(T*);};
};
template<class T,class Arg> struct s_workAreaTemplateWithArg:s_workArea {
    struct TypedTaskDefinition{void(*init)(T*,Arg);void(*update)(T*);void(*draw)(T*);void(*del)(T*);};
};
struct {struct {int m1A_dragonCursorX=0,m1C_dragonCursorY=0;} gameStats;} mainGameState;
struct {struct {s_workArea* mC=nullptr;} m40AC;} graphicEngineStatus;
struct Call {char type;std::uint32_t owner;int x=0,y=0;};
std::vector<Call> calls;
std::uint32_t nextOwner=0;
std::uint32_t lagiBeginMorphSound(){calls.push_back({'b',++nextOwner});return nextOwner;}
void lagiTriggerMorphSound(std::uint32_t owner,int x,int y){calls.push_back({'t',owner,x,y});}
void lagiUpdateMorphSound(std::uint32_t owner,int x,int y){calls.push_back({'u',owner,x,y});}
void lagiReleaseMorphSound(std::uint32_t owner){calls.push_back({'r',owner});}
void lagiRestoreMorphSound(std::uint32_t owner){calls.push_back({'s',owner});}
s_workArea* created=nullptr;
s_workArea* createdUnder=nullptr;
void(*disposer)(void*)=nullptr;
bool linked=true;
namespace lagi::tasks {
s_task* find_linked_work_area_task(const void* area){return linked&&area==graphicEngineStatus.m40AC.mC?graphicEngineStatus.m40AC.mC->getTask():nullptr;}
void register_work_area_disposer(void* area,void(*fn)(void*)){assert(area==created);disposer=fn;}
}
template<class T,class Arg> T* createSubTaskWithArg(s_workArea* parent,Arg arg){auto* p=new T;T::getTypedTaskDefinition()->init(p,arg);created=p;createdUnder=parent;return p;}
#include "generated_morph_task.inc"
static void destroyRestore(){assert(created&&disposer);disposer(static_cast<s_lagiMorphVolumeRestore*>(created));created=nullptr;disposer=nullptr;}
int main(){
    s_workArea menuGraphics;
    graphicEngineStatus.m40AC.mC=&menuGraphics;
    s_dragonMenuSubTask1WorkArea sound;
    auto* def=sound.getTypedTaskDefinition();
    def->init(&sound);assert(calls.size()==1&&calls.back().type=='b'&&sound.status==0);
    mainGameState.gameStats.m1A_dragonCursorX=-123;
    mainGameState.gameStats.m1C_dragonCursorY=987;
    for(int i=0;i<20;++i)def->draw(&sound);
    assert(calls.size()==1&&sound.status==20);
    def->draw(&sound);assert(calls.size()==2&&calls.back().type=='t'&&calls.back().x==-123&&calls.back().y==987);
    for(int i=0;i<9;++i)def->draw(&sound);
    assert(calls.size()==2&&sound.status==30);
    mainGameState.gameStats.m1A_dragonCursorX=2048;
    def->draw(&sound);def->draw(&sound);
    assert(calls.size()==4&&calls.back().type=='u'&&calls.back().x==2048&&sound.status==30);
    def->del(&sound);assert(calls.size()==5&&calls.back().type=='r'&&createdUnder==&menuGraphics);
    def->del(&sound);assert(calls.size()==5);
    auto* restore=static_cast<s_lagiMorphVolumeRestore*>(created);
    for(int i=0;i<4;++i)s_lagiMorphVolumeRestore::Draw(restore);
    assert(calls.size()==5&&!restore->getTask()->isFinished());
    s_lagiMorphVolumeRestore::Draw(restore);
    assert(calls.size()==6&&calls.back().type=='s'&&calls.back().owner==1&&restore->getTask()->isFinished());
    s_lagiMorphVolumeRestore::Delete(restore);assert(calls.size()==6);destroyRestore();
    // Early submenu exit, then graphics owner destroys restore before fifth draw.
    def->init(&sound);def->del(&sound);
    restore=static_cast<s_lagiMorphVolumeRestore*>(created);
    s_lagiMorphVolumeRestore::Delete(restore);assert(calls.back().type=='s'&&calls.back().owner==2);destroyRestore();
    // Whole graphics owner is finishing, absent or unlinked: no orphan child.
    for(int mode=0;mode<3;++mode){
        menuGraphics.task.finished=mode==0;
        graphicEngineStatus.m40AC.mC=mode==1?nullptr:&menuGraphics;
        linked=mode!=2;
        def->init(&sound);def->del(&sound);
        assert(!created&&calls[calls.size()-2].type=='r'&&calls.back().type=='s');
        assert(calls.back().owner==static_cast<unsigned>(3+mode));
    }
    puts("PASS native morph menu task: authored trigger/update, five draws, early teardown");
}
