#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <vector>
using s32=std::int32_t;
struct s_task {bool finished=false,deleting=false;bool isFinished(){return finished;}bool isDeleting(){return deleting;}void markFinished(){finished=true;}};
struct WorkArea {s_task task;s_task* getTask(){return &task;}};
using p_workArea=WorkArea*;
template<class T>struct s_workAreaTemplate:WorkArea {
    struct TypedTaskDefinition {void(*init)(T*);void(*update)(T*);void(*draw)(T*);void(*del)(T*);};
};
struct sSaturnMemoryFile;
struct sSaturnPtr {sSaturnMemoryFile* file;std::uint32_t address;};
struct sSaturnMemoryFile {
    std::array<std::uint8_t,2048> data{};
    std::uint32_t m_base=0x6054000,m_dataSize=data.size();
    sSaturnPtr getSaturnPtr(std::uint32_t a){return {this,a};}
};
sSaturnMemoryFile* gCurrentTownOverlay=nullptr;
WorkArea* townVar0=nullptr;
WorkArea* created=nullptr;
void(*disposer)(void*)=nullptr;
bool ownerLinked=true;
int done=0,pos=100;
int townIsCutsceneDone(){return done;}
int townGetCutsceneHalfPosition(){return pos;}
std::uint8_t readSaturnU8(sSaturnPtr p){return p.file->data.at(p.address-p.file->m_base);}
std::uint16_t readSaturnU16(sSaturnPtr p){return readSaturnU8(p)*256u+readSaturnU8({p.file,p.address+1});}
std::uint32_t readSaturnU32(sSaturnPtr p){return (std::uint32_t(readSaturnU16(p))<<16)|readSaturnU16({p.file,p.address+2});}
std::array<std::uint8_t,4096> cram{};
std::vector<unsigned> writes;
void* getVdp2Cram(unsigned offset){return cram.data()+offset;}
void asyncDmaCopy(sSaturnPtr p,void* target,unsigned size,unsigned flag){
    assert(target==cram.data()+0x800&&size==32&&flag==0);writes.push_back(p.address);
}
template<class T>T* createSubTask(WorkArea* parent){assert(parent==townVar0&&!created);auto* p=new T;created=p;return p;}
namespace lagi::tasks {
s_task* find_linked_work_area_task(const void* area){return ownerLinked&&area==townVar0?townVar0->getTask():nullptr;}
void register_work_area_disposer(void* area,void(*fn)(void*)){assert(area==created);disposer=fn;}
}
#include "lagi_town_palette_track.inc"
static void destroy(){assert(created&&disposer);disposer(created);created=nullptr;disposer=nullptr;}
int main(){
    sSaturnMemoryFile file,other;
    auto w16=[&](unsigned a,unsigned v){file.data[a]=v>>8;file.data[a+1]=v;};
    auto w32=[&](unsigned a,unsigned v){w16(a,v>>16);w16(a+2,v);};
    w16(16,64);w32(20,file.m_base+32);file.data[24]=1;
    w32(32,file.m_base+512);w16(36,2);w32(40,file.m_base+544);w16(44,2);
    gCurrentTownOverlay=&file;
    WorkArea town,replacement;townVar0=&town;
    done=1;lagiStartTownPaletteTrack(file.m_base+16,true);assert(!created);
    done=0;town.task.finished=true;lagiStartTownPaletteTrack(file.m_base+16,true);assert(!created);
    town.task.finished=false;town.task.deleting=true;lagiStartTownPaletteTrack(file.m_base+16,true);assert(!created);
    town.task.deleting=false;ownerLinked=false;lagiStartTownPaletteTrack(file.m_base+16,true);assert(!created);
    ownerLinked=true;lagiStartTownPaletteTrack(file.m_base+16,true);assert(created);
    auto* t=static_cast<s_lagiTownPaletteTrack*>(created);
    t->Draw(t);assert(writes.size()==1&&writes.back()==file.m_base+512);
    t->Draw(t);assert(writes.size()==1);
    pos=98;t->Draw(t);assert(writes.size()==2&&writes.back()==file.m_base+544);
    done=1;t->Draw(t);assert(!t->task.finished);t->Draw(t);assert(t->task.finished);destroy();
    done=0;lagiStartTownPaletteTrack(file.m_base+16,true);t=static_cast<s_lagiTownPaletteTrack*>(created);
    gCurrentTownOverlay=&other;t->Draw(t);assert(t->task.finished&&writes.size()==2);destroy();
    gCurrentTownOverlay=&file;done=1;lagiStartTownPaletteTrack(file.m_base+16,false);t=static_cast<s_lagiTownPaletteTrack*>(created);
    t->Draw(t);t->Draw(t);t->Draw(t);assert(writes.size()==4);destroy();
    // A stale track cannot write into a successor subscene sharing the overlay.
    for(unsigned mode=0;mode<4;++mode){
        lagiStartTownPaletteTrack(file.m_base+16,false);assert(created);
        t=static_cast<s_lagiTownPaletteTrack*>(created);
        if(mode==0)townVar0=&replacement;
        if(mode==1)ownerLinked=false;
        if(mode==2)town.task.finished=true;
        if(mode==3)town.task.deleting=true;
        t->Draw(t);assert(t->task.finished&&writes.size()==4);destroy();
        townVar0=&town;ownerLinked=true;town.task.finished=town.task.deleting=false;
    }
    puts("PASS native town palette task owner, EPK clock, ordinary draw and retirement");
}
