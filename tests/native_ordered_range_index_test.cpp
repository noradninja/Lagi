#include "lagi/native_ordered_range_index.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <random>
struct Range {std::size_t first,count;};
int main(){
    std::vector<std::uint8_t> index;
    std::mt19937 rng(1234);
    const auto compare=[&](std::size_t n,const std::vector<Range>& ranges){
        lagi::buildNativeOrderedRangeIndex(index,n,ranges);
        assert(index.size()==n);
        for(std::size_t p=0;p<n;++p){
            bool expected=false;
            for(const auto& r:ranges)
                if(p>=r.first && p-r.first<r.count){expected=true;break;}
            assert((index[p]!=0u)==expected);
        }
    };
    const auto max=std::numeric_limits<std::size_t>::max();
    compare(12,{{8,4},{2,3},{4,4},{0,0},{11,max},{max,8}});
    compare(0,{{0,max}});
    compare(10,{});
    for(unsigned k=0;k<2000;++k){
        std::vector<Range> ranges;
        for(unsigned j=0;j<rng()%80;++j)
            ranges.push_back({rng()%300u,rng()%40u});
        compare(rng()%256u,ranges);
    }
    puts("PASS exact ordered range membership");
}
