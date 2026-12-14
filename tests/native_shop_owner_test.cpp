#include "lagi/native_shop_owner.h"
#include <cassert>
#include <cstdio>
using namespace lagi::shop;
struct Task {
    const void* area;
    Task *m0_pNextTask=nullptr,*m4_pSubTask=nullptr;
    bool finished=false,deleting=false,paused=false;
    unsigned pauses=0,resumes=0;
    const void* getWorkArea(){return area;}
    bool isFinished(){return finished;}bool isDeleting(){return deleting;}bool isPaused(){return paused;}
    void markPaused(){paused=true;++pauses;}void clearPaused(){paused=false;++resumes;}
};
int main(){
    int r,s,u,v,o,other;
    Task root{&r},script{&s},subscene{&u},replacement{&v},newScript{&s},nested{&other};
    root.m4_pSubTask=&script;script.m4_pSubTask=&subscene;
    Task* head=&root;
    auto lookup=[&](const void* a){return lagi::tasks::findLinkedWorkArea(head,a);};
    OwnerContext current{&r,&s,&u,&o};ScriptLease<Task> lease;
    script.paused=true;assert(!lease.acquire(current,lookup));script.paused=false;
    assert(lease.acquire(current,lookup)&&script.paused&&lease.valid(current,lookup));
    assert(!lease.acquire(current,lookup)&&script.pauses==1);
    lease.release(current,lookup);lease.release(current,lookup);assert(!script.paused&&script.resumes==1);
    assert(lease.acquire(current,lookup));subscene.finished=true;assert(!lease.valid(current,lookup));
    script.m4_pSubTask=&replacement;current.subscene=&v;
    lease.release(current,lookup);assert(!script.paused&&script.resumes==2);
    assert(lease.acquire(current,lookup));root.m4_pSubTask=&newScript;newScript.m4_pSubTask=&replacement;newScript.paused=true;
    assert(!lease.valid(current,lookup));lease.release(current,lookup);assert(newScript.paused&&newScript.resumes==0);
    newScript.paused=false;assert(lease.acquire(current,lookup));root.deleting=true;
    assert(!lease.valid(current,lookup));lease.release(current,lookup);assert(newScript.resumes==0);
    root.deleting=false;newScript.paused=false;assert(lease.acquire(current,lookup));head=nullptr;
    assert(!lease.valid(current,lookup));lease.release(current,lookup);assert(newScript.resumes==0);
    head=&root;newScript.paused=false;root.m4_pSubTask=&nested;nested.m4_pSubTask=&newScript;
    assert(!lease.acquire(current,lookup)); // not a direct sibling anchor
    root.m4_pSubTask=&newScript;assert(lease.acquire(current,lookup));current.overlay=&other;
    assert(!lease.valid(current,lookup));lease.release(current,lookup);assert(newScript.resumes==0);
    puts("PASS shop script pause lease, direct sibling anchor, owner replacement and unlink guards");
}
