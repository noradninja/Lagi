#include "lagi/vita_clocks.h"
#include <array>
#include <cassert>
#include <vector>
using namespace lagi::platform;

static std::array<int,4> mhz;
static std::vector<int> writes;
static int ceiling;
static bool ignoreCpu, badGpuRead;
template<int I> int readClock() {
    if (I == 1 && badGpuRead && mhz[I] == 222) return -1;
    return mhz[I];
}
template<int I> int setClock(int value) {
    writes.push_back(1000*I + value);
    if (I == 0 && value > ceiling) return -1;
    if (I != 0 || !ignoreCpu) mhz[I] = value;
    return 0;
}
static void logLine(const char*, ...) {}
static const ClockControl controls[] = {
    {"arm",500,readClock<0>,setClock<0>}, {"gpu",222,readClock<1>,setClock<1>},
    {"bus",222,readClock<2>,setClock<2>}, {"xbar",166,readClock<3>,setClock<3>}
};

int main() {
    const std::array<int,4> stock{333,111,166,111}, max{500,222,222,166};
    ClockSession clocks;
    auto start = [&]{writes.clear(); clocks.start(controls,logLine);};
    auto stop = [&]{clocks.stop(controls,logLine);};
    ceiling=500;
    mhz=stock; start(); assert(mhz==max);
    clocks.start(controls,logLine);
    stop(); stop(); assert(mhz==stock);
    assert((writes==std::vector<int>{500,1222,2222,3166,3111,2166,1111,333}));
    mhz=max; start(); stop(); assert(writes.empty());
    ceiling=444; mhz=stock; start(); assert(mhz[0]==444);
    mhz[1]=166; stop(); assert(mhz[1]==166 && mhz[0]==333);
    mhz=stock; ceiling=333; start(); assert(mhz[0]==333); stop(); assert(mhz==stock);
    mhz=stock; ceiling=500; ignoreCpu=true; start();
    assert(writes[0]==500 && writes[1]==444 && mhz[0]==333); stop();
    ignoreCpu=false; mhz=stock; mhz[2]=-1; badGpuRead=true; start();
    assert(mhz[2]==-1 && mhz[1]==111); stop(); assert(mhz[2]==-1);
    mhz=max; mhz[0]=444; ceiling=444; start(); stop();
    assert(writes.size()==1 && mhz[0]==444);
}
