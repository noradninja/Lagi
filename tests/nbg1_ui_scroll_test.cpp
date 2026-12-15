#include "lagi/nbg1_ui_scroll.h"
#include <initializer_list>
#include <cassert>
#include <cstdio>
int main() {
    using namespace lagi;
    const std::uint32_t planes[4]={0x1000,0x2000,0x3000,0x4000};
    for(unsigned scroll=0;scroll<1024;++scroll)for(unsigned extent:{352u,224u}) {
        const auto count=nbg1UiTileCount(extent,scroll);
        unsigned next=0;
        for(unsigned i=0;i<count;++i){
            const auto tile=nbg1UiClipTile(extent,scroll,i);
            assert(tile.screenStart==int(next)&&tile.screenEnd>tile.screenStart);
            for(int pixel=tile.screenStart;pixel<tile.screenEnd;++pixel){
                const unsigned expected=(scroll+unsigned(pixel))&1023u;
                assert(tile.tile==expected/16u);
                assert(tile.localStart+unsigned(pixel-tile.screenStart)==expected%16u);
            }
            next=unsigned(tile.screenEnd);
        }
        assert(next==extent);
    }
    assert(nbg1UiTileCount(224,16)==14);
    assert(nbg1UiClipTile(224,16,0).tile==1);
    assert(nbg1UiClipTile(224,16,13).tile==14);
    assert(nbg1UiPatternAddress(planes,0,0)==0x1000);
    assert(nbg1UiPatternAddress(planes,32,0)==0x2000);
    assert(nbg1UiPatternAddress(planes,0,32)==0x3000);
    assert(nbg1UiPatternAddress(planes,63,63)==0x47fe);
    puts("PASS all 1024 integer NBG1 origins and plane addresses");
}
