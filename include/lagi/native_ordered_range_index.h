#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace lagi {
// Exact membership of the original range predicate:
// p >= first && p - first < count. Clip without first+count overflow.
// Range order, overlap, and zero-length entries are immaterial.
template<class Ranges>
inline void buildNativeOrderedRangeIndex(std::vector<std::uint8_t>& index,
    std::size_t polygonCount,const Ranges& ranges) {
    index.assign(polygonCount,0u);
    for(const auto& range:ranges) {
        if(range.first>=polygonCount || !range.count)continue;
        const auto count=std::min(range.count,polygonCount-range.first);
        std::fill_n(index.begin()+range.first,count,std::uint8_t{1});
    }
}
} // namespace lagi
