#include "lagi/battle_dragon_texture_return.h"
#include <algorithm>
#include <cassert>
#include <fstream>
#include <iterator>
#include <map>
using namespace lagi::resident_video;
using Bytes=std::vector<std::uint8_t>;
static Bytes read(const std::string& p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char** argv){
    assert(argc==2);std::string dir=std::string(argv[1])+"/";
    std::map<std::string,Bytes> files;
    std::vector<std::string> names;
    for(unsigned l=0;l<6;++l){auto name="DRAGON"+std::to_string(l)+".CGB";auto data=read(dir+name);assert(!data.empty());files.emplace(name,std::move(data));names.push_back(name);}
    files["RIDER.CGB"]=Bytes(0x2800,0x5a);files["FIELD.CGB"]=Bytes(0x100,0x6b);files["BG.SCB"]=Bytes(64,0x7c);
    for(unsigned level=0;level<5;++level){
        const auto& old=files.at(names[level]);const auto& next=files.at(names[level+1]);
        Snapshot saved;saved.disc=1;saved.prepared=true;saved.files.push_back({names[level],old});
        saved.spans={{names[level],Space::vdp1,0x12000,0,old.size(),old.size()}, {"RIDER.CGB",Space::vdp1,0x16000,0,0x2800,0x2800},{"FIELD.CGB",Space::vdp1,0x18800,0,0x100,0x100},{"BG.SCB",Space::vdp2,0x12000,0,64,64}};
        assert(!retainCanonicalDragonTexture(saved,2,names[level+1].c_str(),next.size()));assert(saved.prepared&&saved.spans.size()==4&&saved.files.size()==1);
        assert(!retainCanonicalDragonTexture(saved,1,nullptr,next.size()));assert(!retainCanonicalDragonTexture(saved,1,names[level+1].c_str(),0x4001));assert(saved.prepared);
        assert(retainCanonicalDragonTexture(saved,1,names[level+1].c_str(),next.size()));assert(!saved.prepared&&saved.files.empty());
        Bytes vram(0x80000,0xa5),expected=vram;
        std::copy(old.begin(),old.end(),expected.begin()+0x12000);std::copy(next.begin(),next.end(),expected.begin()+0x12000);
        std::fill(expected.begin()+0x16000,expected.begin()+0x18800,0x5a);std::fill(expected.begin()+0x18800,expected.begin()+0x18900,0x6b);
        for(const auto& span:saved.spans){
            const auto& data=files.at(span.filename);assert(data.size()==span.fileSize&&span.source+span.length<=data.size());
            if(span.space==Space::vdp1)std::copy_n(data.begin()+span.source,span.length,vram.begin()+span.destination);
            else assert(span.filename=="BG.SCB"&&span.destination==0x12000&&span.length==64);
        }
        assert(vram==expected);
        for(std::size_t i=0;i<saved.spans.size();++i)for(std::size_t j=i+1;j<saved.spans.size();++j){const auto& a=saved.spans[i];const auto& b=saved.spans[j];assert(a.space!=b.space||a.destination+a.length<=b.destination||b.destination+b.length<=a.destination);}
    }
}
