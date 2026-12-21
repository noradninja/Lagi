#include "lagi/field_horizon_clip.h"
#include <cassert>

int main() {
    std::array<std::array<short,2>,4> q{};
    auto unused=[](int){ assert(false); return 0; };
    auto zero=[](int){ return 0; };
    assert(!lagi::clipFieldHorizon(q,112,0,0,unused,unused));
    assert(lagi::clipFieldHorizon(q,112,1,0,zero,unused));
    assert(q[0][0]==-184 && q[1][0]==184 && q[2][1]==-2 && q[3][1]==-2);
    assert(lagi::clipFieldHorizon(q,112,0,1,unused,zero));
    assert(q[0][1]==120 && q[1][1]==-120 && q[0][0]==-q[3][0]);
    auto y=[](int x){ return x-176+64; };
    auto x=[](int row){ return 48-row; };
    assert(lagi::clipFieldHorizon(q,112,1,1,y,x));
    assert(q[0][0]==-184 && q[1][1]==120 && q[2][0]==58 && q[3][1]==-122);
    assert(!lagi::clipFieldHorizon(q,112,1,1,
        [](int col){return col+128;},[](int row){return -192-row;}));
    assert(!lagi::clipFieldHorizon(q,112,1,0,[](int){return 121;},unused));
}
