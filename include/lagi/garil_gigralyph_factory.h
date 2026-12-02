#pragma once
#include <cstdint>

struct s_workAreaCopy;
s_workAreaCopy* lagiCreateGigralyphFormation(s_workAreaCopy* owner,
    std::uint32_t argument,std::uint32_t rowIndex);

namespace lagi {
// 060AEEC4 points to the only authored formation row in BTL_A5_2.
// Azel passes the row's long argument and row index (NOT its mask).
// 060540AC stores R5 at +64, 060540B4 stores the low R6 byte at +18.
template<class Read32>
bool gigralyphFactoryArgumentsValid(std::uint32_t argument,std::uint32_t rowIndex,Read32 lng) {
    if(rowIndex!=0 || argument!=0)return false;
    return lng(0x060AEEC4)==0x060AEDC8 &&
        lng(0x060AEDC8)==0x06054078 && lng(0x060AEDCC)==argument &&
        lng(0x060AEDD0)==1 && lng(0x060AEDD4)==0;
}
}
