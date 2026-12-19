#pragma once
// Included inside the renderer namespace and by the standalone fixture.
// Coordinates are in framebuffer pixels, +Y down, at the native viewport.
namespace raster_probe {
enum class Cull { None, CW, CCW };
enum class Test { LE, LT };
constexpr unsigned background=0xff112233u, first=0xff00ff00u, second=0xff0000ffu;
constexpr int width=960, height=544, size=48, top=48, count=15;
constexpr int left(int i) { return 16+62*i; }
struct Draw {
    int cell;
    float z;
    unsigned color;
    Cull cull=Cull::None;
    bool flip=false;
    Test test=Test::LE;
    bool write=true;
    float offset=0;
};
constexpr Draw draws[]={
    {-1,.9999f,background},
    {0,.5f,first}, {1,.5f,first,Cull::None,true},
    {2,.5f,first,Cull::CW}, {3,.5f,first,Cull::CW,true},
    {4,.5f,first,Cull::CCW}, {5,.5f,first,Cull::CCW,true},
    {6,.25f,first}, {6,.75f,second},
    {7,.75f,first}, {7,.25f,second},
    {8,.5f,first}, {8,.5f,second},
    {9,.5f,first}, {9,.5f,second,Cull::None,false,Test::LT},
    {10,.25f,first,Cull::None,false,Test::LE,false}, {10,.75f,second},
    // Test both directions at one audit depth guard near the far plane.
    {13,.999f,first}, {13,.9991f,second},
    {14,.9991f,first}, {14,.999f,second},
    {11,.5f,first,Cull::None,false,Test::LE,true,.25f},
    {12,.5f,first,Cull::None,false,Test::LE,true,.75f}
};
constexpr unsigned drawCount=sizeof(draws)/sizeof(draws[0]);
constexpr float x(const Draw& d,int i) {
    int col=d.flip?2-i%3:i%3;
    return d.cell<0 ? col*width*.5f : left(d.cell)+d.offset+col*size*.5f;
}
constexpr float y(const Draw& d,int i) {
    return d.cell<0 ? (i/3)*height*.5f : top+d.offset+(i/3)*size*.5f;
}
struct Result {
    unsigned plus[6]{}, badColor=0, depthErrors=0, edgeErrors=0, guardErrors=0;
    int survivor(int pair) const {
        if(plus[pair]==size*size && !plus[pair+1])return 1;
        if(!plus[pair] && plus[pair+1]==size*size)return -1;
        return 0;
    }
    bool ok() const {
        return plus[0]==size*size && plus[1]==size*size &&
            survivor(2)!=0 && survivor(2)==-survivor(4) &&
            !badColor && !depthErrors && !edgeErrors && !guardErrors;
    }
};
template<class Read> Result inspect(Read pixel) {
    Result r{};
    for(int i=0;i<count;++i)for(int v=-1;v<=size+1;++v)for(int u=-1;u<=size+1;++u) {
        const unsigned actual=pixel(left(i)+u,top+v);
        const int shift=i==12?1:0;
        const bool inside=u>=shift && v>=shift && u<size+shift && v<size+shift;
        if(i==11 || i==12)r.edgeErrors+=actual!=(inside?first:background);
        else if(!inside)r.guardErrors+=actual!=background;
        else if(i<6) {
            r.plus[i]+=actual==first;
            r.badColor+=actual!=first && actual!=background;
        } else r.depthErrors+=actual!=((i==6||i==9||i==13)?first:second);
    }
    return r;
}
} // namespace raster_probe
