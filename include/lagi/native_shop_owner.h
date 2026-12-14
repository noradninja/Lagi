#pragma once
#include "lagi/native_linked_task_lookup.h"

namespace lagi::shop {
// The native shop is a sibling of currentResTask. Keep a borrowed identity
// for the root/script/subscene; resolve linked task nodes before any use.
struct OwnerContext {
    const void* root=nullptr;
    const void* script=nullptr;
    const void* subscene=nullptr;
    const void* overlay=nullptr;
};
template<class Task>
class ScriptLease {
    OwnerContext owner{};
    Task* rootNode=nullptr;
    Task* scriptNode=nullptr;
    Task* subsceneNode=nullptr;
    bool held=false;
    static bool live(Task* t){return t&&!t->isFinished()&&!t->isDeleting();}
    static Task* direct_child(Task* parent,const void* area){
        if(!parent||!area)return nullptr;
        for(auto* t=parent->m4_pSubTask;t;t=t->m0_pNextTask)
            if(static_cast<const void*>(t->getWorkArea())==area)return t;
        return nullptr;
    }
    template<class Lookup>
    Task* resolve_script(const OwnerContext& current,Lookup lookup) const {
        if(!held || !current.overlay || current.overlay!=owner.overlay ||
           current.root!=owner.root || current.script!=owner.script)return nullptr;
        auto* root=lookup(owner.root);
        if(root!=rootNode || !live(root))return nullptr;
        auto* script=direct_child(root,owner.script);
        return script==scriptNode&&live(script)?script:nullptr;
    }
public:
    ScriptLease()=default;
    ScriptLease(const ScriptLease&)=delete;
    ScriptLease& operator=(const ScriptLease&)=delete;
    bool active()const{return held;}
    // Call only after validating the catalog and acquiring presentation
    // resources. Never take over a pause owned by another task.
    template<class Lookup>
    bool acquire(const OwnerContext& current,Lookup lookup){
        if(held||!current.root||!current.script||!current.subscene||!current.overlay)return false;
        auto* root=lookup(current.root);
        if(!live(root))return false;
        auto* script=direct_child(root,current.script);
        if(!live(script)||script->isPaused())return false;
        auto* subscene=lagi::tasks::findLinkedWorkArea(script->m4_pSubTask,current.subscene);
        if(!live(subscene))return false;
        owner=current;rootNode=root;scriptNode=script;subsceneNode=subscene;held=true;
        script->markPaused();return true;
    }
    template<class Lookup>
    bool valid(const OwnerContext& current,Lookup lookup)const{
        auto* script=resolve_script(current,lookup);
        if(!script||!script->isPaused()||current.subscene!=owner.subscene)return false;
        auto* subscene=lagi::tasks::findLinkedWorkArea(script->m4_pSubTask,owner.subscene);
        return subscene==subsceneNode&&live(subscene);
    }
    // A replaced subscene may invalidate drawing without replacing its
    // script. Release our pause only on that same still-linked script.
    // Call after presentation cleanup; never unpause a successor script.
    template<class Lookup>
    void release(const OwnerContext& current,Lookup lookup){
        if(auto* script=resolve_script(current,lookup))script->clearPaused();
        held=false;owner={};rootNode=scriptNode=subsceneNode=nullptr;
    }
};
} // namespace lagi::shop
