#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>
namespace lagi {
// A single read-ahead window for the sequential EPK preflight. Its lifetime
// is limited to admission; playback still owns its own native command ring.
template<class Read>class E021ReadWindow {
    Read read_;std::uint64_t size_,begin_{};std::size_t valid_{};
    std::vector<std::uint8_t> buffer_=std::vector<std::uint8_t>(65536);
public:
    E021ReadWindow(std::uint64_t size,Read read):read_(read),size_(size){}
    bool read(std::uint64_t at,void* dst,std::size_t n){
        if(at>size_||n>size_-at||(n&&!dst))return false;
        auto* out=static_cast<std::uint8_t*>(dst);
        while(n){
            if(at<begin_||at-begin_>=valid_){
                valid_=0;const auto start=at-(at%buffer_.size());
                const auto count=static_cast<std::size_t>(std::min<std::uint64_t>(buffer_.size(),size_-start));
                if(!read_(start,buffer_.data(),count))return false;
                begin_=start;valid_=count;
            }
            const auto offset=static_cast<std::size_t>(at-begin_);
            const auto count=std::min(n,valid_-offset);
            std::memcpy(out,buffer_.data()+offset,count);out+=count;at+=count;n-=count;
        }
        return true;
    }
};
}
