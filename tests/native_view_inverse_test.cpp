#include "lagi/native_view_inverse.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <map>
#include <string>

using Matrix=std::array<std::int32_t,12>;
static double error(const Matrix& v,const Matrix& c,const Matrix& w,bool translation) {
    double e=0;
    for(unsigned r=0;r<3;++r)
        for(unsigned j=translation?3u:0u;j<(translation?4u:3u);++j) {
            double x=j==3?v[r*4+3]:0.0;
            for(unsigned k=0;k<3;++k)x+=double(v[r*4+k])*w[k*4+j]/65536.0;
            e=std::max(e,std::fabs(x-c[r*4+j]));
        }
    return e;
}
int main(int argc,char** argv) {
    lagi::NativeViewInverse cache;
    Matrix root={28609,86,58959,73660659,29500,56721,-14398,-18751598,51050,-32826,-24723,-31736588};
    Matrix native={-28609,-6502,-58599,-9585,-29500,1583,14305,-174983,-51050,2721,24567,167915};
    Matrix old={-65534,-7,-5,1054429,0,-2,-2,783,1,-7224,-65129,-82393876};
    Matrix out{};
    assert(error(root,native,old,true)>5474.0);
    assert(cache.remove(root.data(),native.data(),out.data()));
    assert(error(root,native,out,true)<1.0 && error(root,native,out,false)<1.0);
    assert(cache.builds()==1);
    root[3]+=12345;
    assert(cache.remove(root.data(),native.data(),out.data()) && cache.builds()==1);
    assert(error(root,native,out,true)<1.0);
    Matrix id={65536,0,0,0,0,65536,0,0,0,0,65536,0};
    assert(cache.remove(id.data(),native.data(),out.data()) && out==native);
    assert(cache.remove(root.data(),native.data(),out.data()) && cache.builds()==2);
    Matrix zero{};const auto before=out;
    assert(!cache.remove(zero.data(),native.data(),out.data()) && out==before);
    id[3]=INT32_MIN; native[3]=INT32_MAX;
    assert(!cache.remove(id.data(),native.data(),out.data()) && out==before);
    // Optional hardware capture replay. No game/disc data is required.
    if(argc>1) {
        struct Sample {Matrix root{},native{},world{};unsigned mask=0;};
        std::map<unsigned long long,Sample> samples;
        std::ifstream f(argv[1]);assert(f);
        std::string line;
        while(std::getline(f,line)) {
            unsigned long long frame=0;char kind[16]{};int offset=0;
            if(std::sscanf(line.c_str(),"[BattleMatrixWords] frame=%llu kind=%15s m=%n",&frame,kind,&offset)!=2 || !offset)continue;
            Matrix words{};const char* p=line.c_str()+offset;
            int used=0;
            for(unsigned n=0;n<12;++n){assert(std::sscanf(p,"%d%n",&words[n],&used)==1);p+=used;if(n<11){assert(*p==',');++p;}}
            auto& s=samples[frame];const std::string type(kind);
            if(type=="root"){s.root=words;s.mask|=1;}
            if(type=="native"){s.native=words;s.mask|=2;}
            if(type=="world"){s.world=words;s.mask|=4;}
        }
        unsigned count=0;double oldMax=0,newMax=0,newBasis=0;
        for(const auto& item:samples) {
            const auto& s=item.second;if(s.mask!=7)continue;
            assert(cache.remove(s.root.data(),s.native.data(),out.data()));
            oldMax=std::max(oldMax,error(s.root,s.native,s.world,true));
            newMax=std::max(newMax,error(s.root,s.native,out,true));
            newBasis=std::max(newBasis,error(s.root,s.native,out,false));
            assert(error(s.root,s.native,out,true)<1.5);
            assert(error(s.root,s.native,out,false)<1.5);
            ++count;
        }
        assert(count);std::printf("capture samples=%u legacyMax=%.6f correctedMax=%.6f basisMax=%.6f\n",count,oldMax,newMax,newBasis);
    }
    std::puts("native view inverse PASS");
}
