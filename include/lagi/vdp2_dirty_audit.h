#pragma once
#include <cstddef>
#include <cstdint>
#include <limits>
namespace lagi::vdp2_dirty {
constexpr unsigned blockBytes=4096, vramBlocks=128, blockCount=129;
struct Mask {
    std::uint64_t words[3]{};
    void clear(){words[0]=words[1]=words[2]=0;}
    void all(){words[0]=words[1]=~std::uint64_t{0};words[2]=1;}
    bool isAll()const{return words[0]==~std::uint64_t{0} && words[1]==~std::uint64_t{0} && words[2]==1;}
    void set(unsigned b){if(b<blockCount)words[b/64]|=std::uint64_t{1}<<(b%64);}
    bool has(unsigned b)const{return b<blockCount && (words[b/64]&(std::uint64_t{1}<<(b%64)));}
    // Scalar setters use the native 512 KiB address domain. The Saturn
    // alias base 0x25E00000 and uint32 rollover are both multiples of it.
    template<unsigned Bytes> void vramScalar(std::uint32_t offset){
        static_assert(Bytes==1 || Bytes==2 || Bytes==4,"scalar write size");
        const unsigned first=(offset>>12)&127u;
        set(first);
        if constexpr(Bytes>1){
            const unsigned last=((offset+Bytes-1u)>>12)&127u;
            if(last!=first)set(last);
        }
    }
    unsigned count()const{unsigned n=0;for(unsigned b=0;b<blockCount;++b)n+=has(b);return n;}
    void wrapped(unsigned first,unsigned blocks,std::size_t offset,std::size_t bytes){
        if(!bytes)return;
        if(!blocks||first>=blockCount||blocks>blockCount-first){all();return;}
        const std::size_t size=std::size_t(blocks)*blockBytes;
        if(bytes>=size){for(unsigned i=0;i<blocks;++i)set(first+i);return;}
        offset%=size;
        while(bytes){
            set(first+static_cast<unsigned>(offset/blockBytes));
            const auto step=std::size_t(blockBytes)-offset%blockBytes;
            const auto n=bytes<step?bytes:step;
            bytes-=n;offset=(offset+n)%size;
        }
    }
    // Contiguous copies cannot wrap. Uncertain overlap fails closed.
    void intersection(std::uintptr_t address,std::size_t bytes,std::uintptr_t base,
                      unsigned first,unsigned blocks){
        if(!bytes)return;
        if(!blocks||first>=blockCount||blocks>blockCount-first){all();return;}
        const auto max=(std::numeric_limits<std::uintptr_t>::max)();
        const std::size_t size=std::size_t(blocks)*blockBytes;
        if(bytes>max-address||size>max-base){all();return;}
        const auto end=address+bytes,limit=base+size;
        if(end<=base||address>=limit)return;
        if(address<base||end>limit){all();return;}
        wrapped(first,blocks,address-base,bytes);
    }
};
struct Observation {
    unsigned touched=0,changed=0,uncovered=0,conservative=0;
    Mask misses{};
    void observe(const Mask& c,unsigned b,bool different){
        const bool marked=c.has(b);
        touched+=marked;changed+=different;
        if(different&&!marked){++uncovered;misses.set(b);}
        if(marked&&!different)++conservative;
    }
};
// Stage policy is producer-owned. Scope 0 is never admitted; nonzero scope
// identities must describe a reviewed native producer configuration.
struct ScanPolicy {
    unsigned previousScope=0;
    unsigned sinceFull=0;
    std::uint32_t previousFrame=0;
    bool frameValid=false,latched=false;
    static constexpr unsigned interval=120;
    bool begin(unsigned scope,bool initialized,bool verify){
        const bool full=verify || latched || !initialized || !scope ||
                        scope!=previousScope || sinceFull>=interval-1;
        previousScope=scope;
        if(full)sinceFull=0;else ++sinceFull;
        return full;
    }
    void noteFrame(std::uint32_t frame){
        if(!frameValid || (frame!=previousFrame && frame!=previousFrame+1u))skipped();
        previousFrame=frame;frameValid=true;
    }
    void skipped(){previousScope=0;sinceFull=0;frameValid=false;}
    void mismatch(){latched=true;}
};
constexpr unsigned battleScope(int mode,int overlay,int sub,bool ready){
    if(mode!=4 || !ready)return 0;
    if(overlay==1 && sub==12)return 1;
    if(overlay==17 && sub==0)return 2;
    return 0;
}
inline bool shouldCompare(const Mask& candidates,unsigned block,bool full){
    return full || candidates.has(block);
}
inline std::uint32_t nextGeneration(std::uint32_t old){
    ++old;return old?old:1u;
}
#if LAGI_VDP2_DIRTY_AUDIT
// Engine producer only; never consume from text snapshot or GPU worker.
inline Mask candidates{{~std::uint64_t{0},~std::uint64_t{0},1}};
#if LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY
inline Mask textCandidates{{~std::uint64_t{0},~std::uint64_t{0},1}};
#endif
void markDestination(const void* destination,std::size_t bytes);
template<unsigned Bytes> inline void markVramScalar(std::uint32_t offset){
    candidates.vramScalar<Bytes>(offset);
#if LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY
    textCandidates.vramScalar<Bytes>(offset);
#endif
}
inline void invalidate(){candidates.all();
#if LAGI_VDP2_INCREMENTAL_SNAPSHOT_COPY
    textCandidates.all();
#endif
}
#else
inline void markDestination(const void*,std::size_t){}
template<unsigned Bytes> inline void markVramScalar(std::uint32_t){}
inline void invalidate(){}
#endif
}
