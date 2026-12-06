#include <cassert>
#include <fstream>
#include <iterator>
#include <string>
#include "../src/integration/lagi_e021_mounted_admission.inc"
static std::string directory,missing;
static int discNumber=1;
static bool isMounted=true;
static unsigned opens{},closes{},reads{},failAt{},wrongSize{};
namespace lagi::disc {
int selected_disc(){return discNumber;}bool mounted(){return isMounted;}
bool file_size(const char* name,std::uint32_t& n){if(missing==name)return false;std::ifstream f(directory+name,std::ios::binary|std::ios::ate);if(!f)return false;n=static_cast<std::uint32_t>(f.tellg());if(wrongSize&&std::string(name)=="SPACE.PNB")++n;return true;}
bool read_file(const char* name,std::vector<std::uint8_t>& out){if(missing==name)return false;std::ifstream f(directory+name,std::ios::binary);if(!f)return false;out.assign(std::istreambuf_iterator<char>(f),{});return true;}
bool open_file(const char* name,FileHandle& h){std::uint32_t size;if(!file_size(name,size))return false;auto* file=new std::ifstream(directory+name,std::ios::binary);assert(*file);h={file,0,size};++opens;return true;}
void close_file(FileHandle& h){assert(h.native);delete static_cast<std::ifstream*>(h.native);h={};++closes;}
bool read_file_at(FileHandle& h,std::uint64_t at,void* dst,std::size_t n){assert(h.native&&at<=h.size&&n<=h.size-at&&n<=65536&&at%65536==0);if(++reads==failAt)return false;auto& f=*static_cast<std::ifstream*>(h.native);f.seekg(at);f.read(static_cast<char*>(dst),n);return f.gcount()==static_cast<std::streamsize>(n);}
}
int main(int argc,char** argv){
    assert(argc==2);directory=std::string(argv[1])+"/";lagi::E021MountedAdmission p;
    assert(lagiPreflightE021MountedScene(p)&&opens==1&&closes==1&&reads==90);
    assert(p.grid.placements==19&&p.stream.packets==3714&&p.stream.pcmFrames==690074);
    auto reject=[&]{assert(!lagiPreflightE021MountedScene(p)&&opens==closes&&p.grid.placements==19&&p.stream.packets==3714);};
    discNumber=2;reject();discNumber=1;isMounted=false;reject();isMounted=true;
    for(const char* name:{"TWN_E021.PRG","COMMON3.MCB","COMMON3.CGB","EVT021MP.MCB","EVT021MP.CGB","DRAGONM1.MCB","EVT021.SCB","EVT021.PNB","SPACE.PNB","E021.EPK"}){missing=name;reject();}missing.clear();
    wrongSize=1;reject();wrongSize=0;
    for(unsigned block=1;block<=90;++block){reads=0;failAt=block;reject();assert(reads==block);}failAt=0;
    reads=0;assert(lagiPreflightE021MountedScene(p)&&reads==90&&opens==closes);
}
