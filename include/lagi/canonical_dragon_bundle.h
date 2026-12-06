#pragma once
#include <algorithm>
#include <cstdint>
#include <memory>
#include <vector>

namespace lagi {
// Opt-in ownership of all decoder cache misses, including those made after
// initial factory preparation. Other s_fileBundle users remain unchanged.
// Engine-thread only. Owners must outlive all raw bundle/model borrowers.
template<class Bundle,class Model,class Node,class Pose,class Animation,class Retire>
class CanonicalDragonBundle {
public:
    CanonicalDragonBundle()=default;
    CanonicalDragonBundle(const CanonicalDragonBundle&)=delete;
    CanonicalDragonBundle& operator=(const CanonicalDragonBundle&)=delete;
    ~CanonicalDragonBundle(){reset();}
    bool prepare(const std::vector<std::uint8_t>& bytes,unsigned textureUnits){
        if(get() || bytes.empty())return false;
        raw_=bytes;
        bundle_.reset(new Bundle(raw_.data()));
        if(textureUnits)bundle_->setPatchFilePointers(textureUnits);
        next_=head_;head_=this;return true;
    }
    // Adopt only a fresh loadFile allocation before ANY decoder cache miss.
    // Lagi's native file loader allocates its backing bytes with new u8[].
    bool adoptFresh(Bundle* bundle){
        if(get() || !bundle || find(bundle) || !bundle->getRawBuffer())return false;
        adoptedRaw_.reset(bundle->getRawBuffer());bundle_.reset(bundle);
        next_=head_;head_=this;return true;
    }
    // Track decoder allocations without taking the bundle or backing bytes.
    // Register before the first decode; reset only immediately before the
    // external owner destroys the wrapper (its cache keys become invalid).
    bool borrowFresh(Bundle* bundle){
        if(get() || !bundle || find(bundle) || !bundle->getRawBuffer())return false;
        borrowed_=bundle;next_=head_;head_=this;return true;
    }
    Bundle* get()const{return bundle_?bundle_.get():borrowed_;}
    static void recordModel(Bundle* b,Model* m){if(auto* o=find(b))remember(o->models_,m);}
    static void recordHierarchy(Bundle* b,Node* n){if(auto* o=find(b))remember(o->roots_,n);}
    static void recordPose(Bundle* b,Pose* p){if(auto* o=find(b))remember(o->poses_,p);}
    static void recordAnimation(Bundle* b,Animation* a){if(auto* o=find(b))remember(o->animations_,a);}
    // Only call at a proven consumer-lifetime boundary. The native caches
    // contain non-owning pointer values and must not be read during reset.
    void reset(){
        if(!get())return;
        auto** link=&head_;while(*link && *link!=this)link=&(*link)->next_;
        if(*link)*link=next_;
        next_=nullptr;
        for(auto* a:animations_)delete a;
        for(auto* p:poses_)delete p;
        for(auto* m:models_)destroyModel(m);
        for(auto* n:roots_)destroyTree(n);
        animations_.clear();poses_.clear();models_.clear();roots_.clear();
        bundle_.reset();raw_.clear();adoptedRaw_.reset();borrowed_=nullptr;
    }
private:
    static CanonicalDragonBundle* find(Bundle* b){
        for(auto* o=head_;o;o=o->next_)if(o->get()==b)return o;
        return nullptr;
    }
    template<class T>static void remember(std::vector<T*>& entries,T* p){
        if(p && std::find(entries.begin(),entries.end(),p)==entries.end())entries.push_back(p);
    }
    static void destroyModel(Model* m){Retire{}(m);delete m;}
    // readNode creates independent nodes and model objects for every tree.
    static void destroyTree(Node* n){
        while(n){auto* next=n->m8_nextNode;destroyTree(n->m4_subNode);
            if(n->m0_3dModel)destroyModel(n->m0_3dModel);
            delete n;n=next;
        }
    }
    inline static CanonicalDragonBundle* head_{};
    CanonicalDragonBundle* next_{};
    std::vector<std::uint8_t> raw_;
    std::unique_ptr<std::uint8_t[]> adoptedRaw_;
    std::unique_ptr<Bundle> bundle_;
    Bundle* borrowed_{};
    std::vector<Model*> models_;
    std::vector<Node*> roots_;
    std::vector<Pose*> poses_;
    std::vector<Animation*> animations_;
};
}
