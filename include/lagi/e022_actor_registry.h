#pragma once
#include <array>
namespace lagi {
// Engine-thread registry of the three native type-1 E022 allocations. Do not
// infer a concrete actor type from a generic scheduler pointer.
class E022ActorRegistry {
    struct Entry{const void* stream{},*actor{},*model{};};
    std::array<Entry,3> entries_{};
public:
    bool available(const void* stream,unsigned slot)const{
        if(!stream||slot<1||slot>3||entries_[slot-1].actor)return false;
        for(const auto& e:entries_)if(e.actor&&e.stream!=stream)return false;
        return true;
    }
    bool publish(const void* stream,unsigned slot,const void* actor,const void* model){
        if(!actor||!model||!available(stream,slot))return false;
        for(const auto& e:entries_)if(e.actor==actor||e.model==model)return false;
        entries_[slot-1]={stream,actor,model};return true;
    }
    bool owns(const void* stream,unsigned slot,const void* actor,const void* model)const{
        if(slot<1||slot>3||!actor||!model||!stream)return false;
        const auto& e=entries_[slot-1];return e.stream==stream&&e.actor==actor&&e.model==model;
    }
    bool forget(const void* actor){
        if(!actor)return false;
        for(auto& e:entries_)if(e.actor==actor){e={};return true;}
        return false;
    }
    bool empty()const{for(const auto& e:entries_)if(e.actor)return false;return true;}
};
inline E022ActorRegistry e022Actors;
}
