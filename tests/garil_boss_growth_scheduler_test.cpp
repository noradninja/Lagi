// Use the production task host, with only work-area/heap/VDP declarations stubbed.
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <unordered_map>
#include <vector>
#include "lagi/garil_boss_growth_effect_lifetime.h"
#include "lagi/native_task_disposal.h"
#include "lagi/native_linked_task_lookup.h"
using u8=std::uint8_t;using u32=std::uint32_t;
struct s_task;
struct s_workArea {
    s_task* m_pTask{};
    s_task* getTask(){return m_pTask;}
    virtual void Update()=0;virtual void Draw()=0;virtual void Delete()=0;
};
using p_workArea=s_workArea*;
constexpr u32 TASK_FLAGS_DELETING=4;
struct s_task {
    s_task* m0_pNextTask{},*m4_pSubTask{};u32 m14_flags{};s_workArea* m_workArea{};const char* m_taskName{};
    s_workArea* getWorkArea(){return m_workArea;}
    bool isFinished(){return m14_flags&1;}bool isPaused(){return m14_flags&2;}bool isDeleting(){return m14_flags&4;}
    void markFinished(){m14_flags|=1;}
};
std::array<u8,3> pauseEngine{};
#include "scheduler.inc"
using Lifetime=lagi::BossGrowthEffectLifetime;
struct Owner;
struct Emitter;
static std::vector<int> disposed;
struct Particle final:s_workArea {
    Emitter* owner{};unsigned updates{};
    void Update()override;void Draw()override{};void Delete()override{}
    ~Particle(){disposed.push_back(3);}
};
struct Emitter final:s_workArea {
    Owner* owner{};unsigned ticks{},scroll{};
    void Update()override;void Draw()override{};void Delete()override{}
    ~Emitter(){assert(!getTask()->m4_pSubTask);disposed.push_back(2);}
};
struct Owner final:s_workArea {
    Lifetime lifetime;Emitter* effect{};bool committed{},fault{};unsigned ticks{};
    void Update()override{
        ++ticks;
        auto* linked=lagi::tasks::find_linked_work_area_task(effect);
        if(!lifetime.observe(linked!=nullptr,linked && linked->isFinished()))fault=true;
        if(lifetime.replacementAllowed()){assert(!getTask()->m4_pSubTask);committed=true;effect=nullptr;}
    }
    void Draw()override{};void Delete()override{}
    ~Owner(){assert(!getTask()->m4_pSubTask);disposed.push_back(1);}
};
void Emitter::Update(){
    assert(owner->effect==this);++ticks;scroll=ticks;
    if(ticks==63){assert(owner->lifetime.complete());getTask()->markFinished();}
}
void Particle::Update(){assert(owner && owner->scroll==owner->ticks);++updates;}
template<class T> T* registerOwner(T* p){lagi::tasks::register_work_area_disposer(p,[](void* q){delete static_cast<T*>(q);});return p;}
static Owner* start(){
    assert(!taskListHead && !numActiveTask && lagi::tasks::workAreaDisposers.empty());
    auto* p=new Owner;createRootTask(p);registerOwner(p);assert(p->lifetime.start());
    auto* e=new Emitter;createSubTask(p,e);registerOwner(e);e->owner=p;p->effect=e;
    auto* c=new Particle;createSubTask(e,c);registerOwner(c);c->owner=e;
    assert(numActiveTask==3);disposed.clear();return p;
}
static void finish(Owner* p){
    p->getTask()->markFinished();runTasks();runTasks();
    assert(!taskListHead && !numActiveTask && lagi::tasks::workAreaDisposers.empty());
    assert((disposed==std::vector<int>{3,2,1}));
}
int main(){
    // Natural retirement: parent runs before child, first pass marks children
    // and calls Delete, second pass unlinks/disposes children before emitter.
    auto* p=start();for(unsigned i=0;i<62;++i){runTasks();assert(!p->fault&&!p->committed);}
    runTasks();assert(p->lifetime.state==Lifetime::State::Completed&&!p->committed&&disposed.empty());
    runTasks();assert(!p->committed&&(disposed==std::vector<int>{3,2}));
    runTasks();assert(p->committed&&!p->fault);finish(p);
    // Externally finished emitter, at every update before its authored finish.
    for(unsigned tick=0;tick<63;++tick){
        p=start();for(unsigned i=0;i<tick;++i)runTasks();p->effect->getTask()->markFinished();
        runTasks();assert(p->fault&&!p->committed&&disposed.empty());
        runTasks();assert(p->fault&&!p->committed&&(disposed==std::vector<int>{3,2}));
        finish(p);
    }
    // Cascade overlay/parent teardown while emitter and child are still live.
    for(unsigned tick=0;tick<63;++tick){
        p=start();for(unsigned i=0;i<tick;++i)runTasks();finish(p);
    }
    // Paused emitter cannot publish a false completion or permit replacement.
    p=start();p->effect->getTask()->m14_flags|=2;
    for(unsigned i=0;i<80;++i){runTasks();assert(!p->fault&&!p->committed&&p->effect->ticks==0);}
    finish(p);
    puts("PASS production scheduler: natural completion, 63 cancellations, 63 cascades, paused emitter; concrete disposal child first");
}
