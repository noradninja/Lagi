#pragma once
#include "lagi/resident_video.h"
#include <utility>

namespace lagi::resident_video {
// A successful native evolution permanently changes this part of VRAM.
// Replace ONLY its overwritten byte range in the prebattle field snapshot,
// preserving original field/rider spans and untouched dragon tail bytes.
// The normal resident prepare/restore path reads the new disc file later.
inline bool retainCanonicalDragonTexture(Snapshot& saved,int disc,const char* filename,std::size_t bytes){
    constexpr std::size_t begin=0x12000,capacity=0x4000;
    if(saved.disc!=disc || !filename || !*filename || !bytes || bytes>capacity)return false;
    const auto end=begin+bytes;
    std::string name(filename);
    for(auto& c:name)if(c>='a' && c<='z')c=static_cast<char>(c-'a'+'A');
    std::vector<Span> next;next.reserve(saved.spans.size()+2);
    for(const auto& span:saved.spans){
        if(span.space!=Space::vdp1){next.push_back(span);continue;}
        if(span.destination>0x80000 || span.length>0x80000-span.destination ||
           span.source>span.fileSize || span.length>span.fileSize-span.source)return false;
        const auto oldEnd=span.destination+span.length;
        if(oldEnd<=begin || span.destination>=end){next.push_back(span);continue;}
        if(span.destination<begin){auto left=span;left.length=begin-span.destination;next.push_back(std::move(left));}
        if(oldEnd>end){auto right=span;right.source+=end-span.destination;right.destination=end;right.length=oldEnd-end;next.push_back(std::move(right));}
    }
    next.push_back({std::move(name),Space::vdp1,begin,0,bytes,bytes});
    saved.spans=std::move(next);saved.files.clear();saved.prepared=false;saved.error.clear();
    return true;
}
}
