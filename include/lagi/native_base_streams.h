#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace lagi {
// One render-thread-owned mapped allocation. Never retain CPU mesh pointers.
class NativeBaseStreams {
    std::size_t identityCount=0;
    bool pending=false;
public:
    void reset() { pending=false; identityCount=0; }
    void scratchIndices() { identityCount=0; }
    bool deferred() const { return pending; }

    // Only exact live Full candidates. Cold or alternate preparations stay eager.
    static constexpr bool eligible(bool full, bool native, bool resident,
                                   bool reusedSubdivision, bool liveSource) {
        return full && native && resident && reusedSubdivision && liveSource;
    }
    // A prefix retained by the CPU may never have reached the mapped buffer.
    std::size_t prepare(bool defer, std::size_t prefix) {
        const auto valid=pending ? 0u : prefix;
        pending=defer;
        return valid;
    }
    template<class Vertex>
    bool restore(Vertex* dst,const Vertex* current,std::size_t count,std::size_t capacity) {
        if(!pending)return true;
        if(!dst || !current || !count || count>capacity)return false;
        std::memcpy(dst,current,count*sizeof(Vertex));
        pending=false;
        return true;
    }
    // Identity survives shrinking and regrowing within the initialized span.
    // Any arbitrary index writer must first call scratchIndices().
    bool identity(std::uint16_t* dst,std::size_t count,std::size_t capacity) {
        if(!dst || count>capacity || count>65535u)return false;
        for(;identityCount<count;++identityCount)
            dst[identityCount]=static_cast<std::uint16_t>(identityCount);
        return true;
    }
};
}
