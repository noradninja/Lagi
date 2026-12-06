#include "lagi/streamed_pcm.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <memory>
#include <vector>
using PCM=lagi::StreamedPCM<>;
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<std::uint8_t> epk(std::istreambuf_iterator<char>(f),{});
    auto word=[&](std::size_t p){return (std::uint32_t(epk.at(p))<<24)|(std::uint32_t(epk.at(p+1))<<16)|(std::uint32_t(epk.at(p+2))<<8)|epk.at(p+3);};
    assert(word(0)==24&&epk[4]==1&&epk[5]==16&&word(8)==0x56220000&&word(12)==60);
    auto pcm=std::make_unique<PCM>();unsigned packets=0;std::size_t frames=0;
    pcm->begin(22050);pcm->service();assert(pcm->active());
    for(std::size_t p=24;p<epk.size();){
        assert(epk.size()-p>=16);const auto len=word(p),op=word(p+4);assert(len>=16&&len<=epk.size()-p);
        if(op==1){
            const auto size=len-16;assert(size&&size%2==0);const auto n=size/2;const auto* data=epk.data()+p+16;
            auto sample=[&](std::size_t i){const unsigned v=unsigned(data[i*2])*256+data[i*2+1];return v<32768?int(v):int(v)-65536;};
            // Every packet decoded twice: contiguous and an odd byte split.
            for(bool wrap:{false,true}){
                const std::size_t split=wrap?size/2|1u:size;
                std::vector<std::uint8_t> a(data,data+split),b(data+split,data+size);
                assert(pcm->enqueue(a.data(),size,1,16,wrap?b.data():nullptr,split)==PCM::Result::accepted&&pcm->queued()==n);
                std::fill(a.begin(),a.end(),0);std::fill(b.begin(),b.end(),0); // no retained input pointers
                std::vector<std::int16_t> out(n*2);
                pcm->mix(out.data(),n,22050);assert(!pcm->queued());
                for(std::size_t i=0;i<n;++i)assert(out[2*i]==sample(i)&&out[2*i+1]==sample(i));
            }
            // Production 44.1 kHz output path; retain the original linear interpolation.
            assert(pcm->enqueue(data,size,1,16)==PCM::Result::accepted);
            std::vector<std::int16_t> out(n*4);
            pcm->pause(true);pcm->mix(out.data(),n*2,44100);assert(pcm->queued()==n&&std::all_of(out.begin(),out.end(),[](auto x){return x==0;}));
            pcm->pause(false);pcm->mix(out.data(),n*2,44100);assert(!pcm->queued());
            for(std::size_t i=0;i<n;++i){const int a=sample(i),b=sample(std::min<std::size_t>(i+1,n-1));assert(out[4*i]==a&&out[4*i+1]==a&&out[4*i+2]==a+(b-a)/2&&out[4*i+3]==out[4*i+2]);}
            ++packets;frames+=n;
        }
        p+=len;
    }
    assert(packets==247&&frames==690074);
    const std::uint8_t data[]{0x12,0x34};assert(pcm->enqueue(data,2,1,16)==PCM::Result::accepted);
    pcm->begin(0);assert(pcm->enqueue(data,2,1,16)==PCM::Result::busy);pcm->service();assert(!pcm->active()&&!pcm->queued());
}
