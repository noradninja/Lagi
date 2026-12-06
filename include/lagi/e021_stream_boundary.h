#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
namespace lagi {
// E021 subtitles are length-delimited. Three authored records fill the
// entire payload without NUL; never let the renderer read the next command.
using E021Subtitle=std::array<char,249>;
inline bool copyE021Subtitle(const std::uint8_t* bytes,std::size_t length,E021Subtitle& out){
    if(!bytes||!length||length>=out.size())return false;
    E021Subtitle text{};
    for(std::size_t i=0;i<length;++i){
        const auto c=bytes[i];if(c&&(c<32||c>126))return false;
        text[i]=static_cast<char>(c);
    }
    out=text;return true;
}
// E021 is authored at 60Hz with two source frames per command frame.
// Do not advance the script clock beyond successfully consumed frame
// commands while disc reads or the PCM queue apply backpressure.
inline bool e021ClockMayAdvance(unsigned frame,unsigned frontier,unsigned consumed,unsigned fileSize,unsigned total){
    if(total!=6900||fileSize!=5850808||consumed>fileSize||frame>=total||(frame&1)||(frontier&1)||frontier>6898)return false;
    if(frame<frontier)return frontier-frame>=2;
    // The final authored packet ends at 6898, metadata ends at 6900.
    return consumed==fileSize&&frame==6898&&frontier==6898;
}
}
