#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include "../src/integration/lagi_e022_mounted_admission.inc"
static std::string directory,missing;
static int discNumber=1;
static bool isMounted=true,wrongSize=false;
static unsigned opens{},closes{},reads{},failAt{};
namespace lagi::disc {
int selected_disc(){return discNumber;}bool mounted(){return isMounted;}
bool file_size(const char* name,std::uint32_t& n){if(missing==name)return false;std::ifstream f(directory+name,std::ios::binary|std::ios::ate);if(!f)return false;n=static_cast<std::uint32_t>(f.tellg());if(wrongSize&&std::string(name)=="CAMPSCR2.PNB")++n;return true;}
bool read_file(const char* name,std::vector<std::uint8_t>& out){if(missing==name)return false;std::ifstream f(directory+name,std::ios::binary);if(!f)return false;out.assign(std::istreambuf_iterator<char>(f),{});return true;}
bool open_file(const char* name,FileHandle& h){std::uint32_t size;if(!file_size(name,size))return false;auto* file=new std::ifstream(directory+name,std::ios::binary);assert(*file);h={file,0,size};++opens;return true;}
void close_file(FileHandle& h){assert(h.native);delete static_cast<std::ifstream*>(h.native);h={};++closes;}
bool read_file_at(FileHandle& h,std::uint64_t at,void* dst,std::size_t n){assert(h.native&&at<=h.size&&n<=h.size-at&&n<=65536&&at%65536==0);if(++reads==failAt)return false;auto& f=*static_cast<std::ifstream*>(h.native);f.seekg(at);f.read(static_cast<char*>(dst),n);return f.gcount()==static_cast<std::streamsize>(n);}
}
int main(int argc,char** argv){
    assert(argc==2);directory=std::string(argv[1])+"/";lagi::E022MountedAdmission p;std::vector<std::uint8_t> raw;
    assert(lagiPreflightE022MountedScene(p,&raw)&&opens==1&&closes==1&&reads==54);
    assert(p.grid.placements==19&&p.stream.packets==2257&&p.stream.pcmFrames==856872&&raw.size()==49208);
    auto reject=[&]{auto copy=raw;assert(!lagiPreflightE022MountedScene(p,&raw)&&opens==closes&&p.grid.placements==19&&p.stream.packets==2257&&raw==copy);};
    discNumber=2;reject();discNumber=1;isMounted=false;reject();isMounted=true;
    for(const char* name:{"TWN_E022.PRG","COMMON3.MCB","COMMON3.CGB","CAMPMP3.MCB","CAMPMP3.CGB","CAMPSCR2.SCB","CAMPSCR2.PNB","E022.EPK"}){missing=name;reject();}missing.clear();
    wrongSize=true;reject();wrongSize=false;
    for(unsigned block=1;block<=54;++block){reads=0;failAt=block;reject();assert(reads==block);}failAt=0;
    reads=0;assert(lagiPreflightE022MountedScene(p)&&reads==54&&opens==closes);
    std::cout<<"E022 mounted scene preflight and 54 read-failure paths: PASS\n";
}
