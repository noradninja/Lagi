#include "lagi/battle_sky.h"
#include <cassert>
#include <initializer_list>
int main(){
    for(int end:{254,255,495}) for(int h=-32768;h<=32767;++h) {
        const int origin=lagi::battleSkyScroll(end,h)/65536;
        if(h>=0 && h<=end) assert(origin+h==end);
        const int visible=h<0 || h>224 ? 224 : h;
        assert(origin>=0 && origin+visible<=end);
    }
}
