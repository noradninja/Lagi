#include "lagi/streamed_pcm.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <deque>
#include <random>

// Scalar oracle: original general-rate integer interpolation, phase, and
// queue rules, independent of the production ring storage/fast paths.
struct Reference {
    std::deque<std::array<int,2>> samples;
    unsigned rate=0,phase=0;
    bool paused=false;
    void begin(unsigned hz){samples.clear();rate=hz;phase=0;paused=false;}
    int enqueue(const std::uint8_t* data,unsigned bytes,unsigned channels,unsigned bits){
        const unsigned width=bits/8,count=bytes/(channels*width);
        if(count>64-samples.size())return 1;
        for(unsigned i=0;i<count;++i){
            std::array<int,2> s{};
            for(unsigned ch=0;ch<2;++ch){
                const auto at=((channels==2?ch:0)*count+i)*width;
                s[ch]=bits==16?int(std::int16_t(unsigned(data[at])*256+data[at+1])):
                    int(std::int8_t(data[at]))*256;
            }
            samples.push_back(s);
        }
        return 0;
    }
    void mix(std::int16_t* output,unsigned frames,unsigned outputRate){
        if(paused || !rate || !outputRate)return;
        for(unsigned i=0;i<frames && !samples.empty();++i){
            const auto& a=samples.front();const auto& b=samples[samples.size()>1?1:0];
            for(unsigned ch=0;ch<2;++ch){
                const int pcm=a[ch]+int((std::int64_t(b[ch]-a[ch])*phase)/outputRate);
                output[i*2+ch]=std::int16_t(std::clamp(int(output[i*2+ch])+pcm,-32768,32767));
            }
            auto advance=(std::uint64_t(phase)+rate)/outputRate;
            phase=unsigned((std::uint64_t(phase)+rate)%outputRate);
            while(advance && !samples.empty()){samples.pop_front();--advance;}
        }
    }
};
int main(){
    lagi::StreamedPCM<64> q;
    Reference ref;
    std::mt19937 rng(0xC0FFEEu);
    constexpr unsigned rates[]={22050,44100,18000,32000,96000,11025};
    for(bool changeOutputRate:{false,true})for(unsigned rate:rates){
        q.begin(rate);q.service();ref.begin(rate);
        for(unsigned iteration=0;iteration<10000;++iteration){
            const unsigned count=1+rng()%64,channels=1+rng()%2,bits=(1+rng()%2)*8;
            const unsigned bytes=count*channels*(bits/8);
            std::array<std::uint8_t,256> data{};
            for(unsigned i=0;i<bytes;++i)data[i]=std::uint8_t(rng());
            const unsigned split=rng()%(bytes+1);
            const auto a=q.enqueue(data.data(),bytes,channels,bits,data.data()+split,split);
            const auto b=ref.enqueue(data.data(),bytes,channels,bits);
            assert(int(a)==b);
            const bool paused=iteration%13==0;q.pause(paused);ref.paused=paused;
            std::array<std::int16_t,256> x{},y{};
            for(auto& s:x)s=std::int16_t(rng());
            y=x;
            const unsigned n=rng()%129;
            const unsigned outRate=changeOutputRate && iteration%19==0?48000u:44100u;
            q.mix(x.data(),n,outRate);ref.mix(y.data(),n,outRate);
            assert(x==y&&q.queued()==ref.samples.size());
            if(iteration%101==0){q.begin(rate);q.service();ref.begin(rate);}
        }
    }
    puts("PASS 120000 PCM enqueue/mix iterations against scalar reference");
}
