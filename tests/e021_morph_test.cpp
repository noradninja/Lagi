#include "lagi/e021_morph.h"
#include <cassert>
#include <fstream>
#include <iterator>
using namespace lagi;
using Bytes=std::vector<std::uint8_t>;
static Bytes read(const char* p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char** argv){
    assert(argc==4);auto prg=read(argv[1]),dragon=read(argv[2]),epk=read(argv[3]);
    E021Bytes p{prg.data(),prg.size(),0x06054000},d{dragon.data(),dragon.size(),0},e{epk.data(),epk.size(),0};
    constexpr unsigned offsets[]={0x2bc,0x2323bc,0x3557d8,0x4182f8},starts[]={0,2778,4238,5438},ends[]={2778,4238,5438,6896};
    unsigned cursor=24,frame=0,creates=0,deletes=0;
    while(cursor<epk.size()){
        assert(e.span(cursor,16));auto length=e.longword(cursor),op=e.longword(cursor+4),arg=e.longword(cursor+8);
        assert(length>=16&&e.span(cursor,length));
        if(op==16||op==17){assert(creates<4&&cursor==offsets[creates]&&frame==starts[creates]&&op==16+creates%2);++creates;}
        if(op==0){for(unsigned q=cursor+16;q<cursor+length;){assert(e.span(q,8));auto len=e.longword(q),type=e.longword(q+4);assert(len>=8&&len<=cursor+length-q);if(type==32||type==33){assert(deletes<4&&frame==ends[deletes]&&type==32+deletes%2);++deletes;}q+=len;}frame+=arg;}
        cursor+=length;
    }
    assert(cursor==epk.size()&&creates==4&&deletes==4&&frame==6898);
    for(unsigned i=0;i<4;++i){
        E021MorphDescriptor desc;assert(decodeE021MorphDescriptor(p,0x06060d40+24*i,desc));auto off=offsets[i],length=e.longword(off),header=e.longword(off+8);
        E021Bytes actor{epk.data()+off+16,header-16,0};const unsigned tex=length-header;
        E021MorphLayout s,a,b;assert(decodeE021MorphLayout(actor,4,0x88,tex,s));assert(decodeE021MorphLayout(d,desc.fromMesh,desc.fromPose,0,a)&&decodeE021MorphLayout(d,desc.toMesh,desc.toPose,0,b));
        for(unsigned t:{0u,1u,3u,4u,0x4000u,0x8000u,0xfffdu,0xffffu,0x10000u}){
            E021MorphFrame out;assert(blendE021Morph(actor,tex,d,desc,t,out));E021Bytes result{out.mesh.data(),out.mesh.size(),0};
            E021MorphLayout layout;assert(decodeE021MorphLayout(result,4,0x88,tex,layout));assert(sameE021MorphTopology(result,layout,actor,s));
            for(unsigned n=0;n<32;++n){const auto& m=s.meshes[n];const auto& x=a.meshes[n];const auto& y=b.meshes[n];
                for(unsigned j=0;j<m.vertexCount*3;++j){auto av=e021MorphWord(d.word(x.vertexOffset+2*j)),bv=e021MorphWord(d.word(y.vertexOffset+2*j));auto v=av*std::int64_t((65536-t)/4)+bv*std::int64_t(t/4);auto expected=v>=0?v/16384:-((-v+16383)/16384);assert(e021MorphWord(result.word(m.vertexOffset+2*j))==expected);}
                for(unsigned j=0;j<m.quads.size();++j){for(unsigned k=0;k<20;++k)assert(result.byte(m.quads[j]+k)==actor.byte(m.quads[j]+k));for(unsigned k=0;k<12;++k){auto av=e021MorphWord(d.word(x.quads[j]+20+2*k)),bv=e021MorphWord(d.word(y.quads[j]+20+2*k));auto v=av*std::int64_t((65536-t)/4)+bv*std::int64_t(t/4);assert(e021MorphWord(result.word(m.quads[j]+20+2*k))==(v>=0?v/16384:-((-v+16383)/16384)));}}
                for(unsigned k=0;k<3;++k){auto av=e021MorphSigned(d.longword(a.pose+n*36+k*4)),bv=e021MorphSigned(d.longword(b.pose+n*36+k*4));auto v=av*std::int64_t(65536-t)+bv*std::int64_t(t);assert(out.localTranslation[n][k]==(n?(v>=0?v/65536:-((-v+65535)/65536)):0));}
            }
        }
        // Each successive EPK actor starts at the authored template shape.
        E021MorphFrame initial;assert(blendE021Morph(actor,tex,d,desc,0,initial)&&initial.mesh==Bytes(actor.data,actor.data+actor.size));
        // A nominal 30Hz schedule ends at the EPK deletion boundary, not at
        // an invented final blend tick. The incoming actor owns the endpoint.
        E021MorphClock lifetime;const unsigned callback=starts[i]+2;
        assert(lifetime.start((6900-callback)/2));std::vector<unsigned> liveWeights;
        for(unsigned f=callback;f<ends[i];f+=2)assert(lifetime.update(desc,false,(6900-f)/2,0,[&](unsigned t){liveWeights.push_back(t);return true;},[]{}));
        constexpr unsigned count[]={48,38,38,0},last[]={61603,60620,60620,0};
        assert(liveWeights.size()==count[i]);if(!liveWeights.empty())assert(liveWeights.back()==last[i]);
        // Actual threshold and duration: no blend in threshold-crossing update,
        // then initial zero, inclusive endpoint and hold. Final descriptor stays phase0.
        E021MorphClock clock;assert(clock.start(i==3?730:desc.threshold+1));unsigned sounds=0;std::vector<unsigned> blends;auto blend=[&](unsigned t){blends.push_back(t);return true;};auto sound=[&]{++sounds;};
        int half=i==3?730:desc.threshold+1;
        for(;half>=0;--half)assert(clock.update(desc,false,half,0,blend,sound));
        if(i==3)assert(blends.empty()&&clock.phase==0);else assert(blends.size()==unsigned(desc.duration/65536+1)&&blends.front()==0&&blends.back()==65536&&clock.phase==2);
        assert(clock.update(desc,true,0,desc.soundMax,blend,sound));
    }
    E021MorphDescriptor desc;assert(decodeE021MorphDescriptor(p,0x06060d40,desc));E021MorphFrame result;
    const auto off=offsets[0],header=e.longword(off+8);E021Bytes actor{epk.data()+off+16,header-16,0};const unsigned tex=e.longword(off)-header;
    assert(blendE021Morph(actor,tex,d,desc,0,result));auto saved=result.mesh;
    for(unsigned at:{4u,8u,0x52cu}){auto old=dragon[at];dragon[at]=0xff;assert(!blendE021Morph(actor,tex,d,desc,0,result)&&result.mesh==saved);dragon[at]=old;}
    assert(!blendE021Morph(actor,tex,d,desc,65537,result)&&result.mesh==saved);assert(!blendE021Morph(actor,1,d,desc,0,result));
    auto old=prg[0x06060d40-p.base];prg[0x06060d40-p.base]=0xff;assert(!decodeE021MorphDescriptor(p,0x06060d40,desc));prg[0x06060d40-p.base]=old;
    E021MorphClock clock;assert(clock.start(2500));unsigned sounds=0;auto blend=[](unsigned){return true;};auto sound=[&]{++sounds;};
    assert(clock.update(desc,false,2500,desc.soundMax,blend,sound));assert(clock.update(desc,false,2499,desc.soundMin,blend,sound));assert(sounds==2); // initial INT_MIN subtraction wraps, then negative delta
    assert(!clock.update(desc,false,2501,desc.soundMin,blend,sound));
}
