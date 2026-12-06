#include "lagi/e021_mounted_admission.h"
#include "lagi/e021_read_window.h"
#include "lagi/disc_image.h"
bool lagiPreflightE021MountedScene(lagi::E021MountedAdmission& out,std::vector<std::uint8_t>* validatedPrg){
    using namespace lagi;
    if(!disc::mounted()||disc::selected_disc()!=1)return false;
    std::uint32_t prgSize=0;
    if(!disc::file_size("TWN_E021.PRG",prgSize)||prgSize!=67540)return false;
    std::vector<std::uint8_t> raw,mesh;
    if(!disc::read_file("TWN_E021.PRG",raw)||raw.size()!=prgSize)return false;
    E021Bytes prg{raw.data(),raw.size(),0x06054000};
    if(!preflightE021Dram(prg,disc::file_size))return false;
    E021BackgroundPlan background;
    if(!decodeE021Background(prg,background))return false;
    constexpr std::array<const char*,3> names{"EVT021.SCB","EVT021.PNB","SPACE.PNB"};
    constexpr std::array<unsigned,3> sizes{116736,4096,2048};
    for(unsigned i=0;i<names.size();++i){
        std::uint32_t size=0;
        if(background.files[i].name!=names[i]||!disc::file_size(names[i],size)||size!=sizes[i])return false;
    }
    E021MountedAdmission candidate;
    if(!disc::read_file("EVT021MP.MCB",mesh)||!preflightE021TownGrid(prg,E021Bytes{mesh.data(),mesh.size(),0},e021DramSizes[3],candidate.grid))return false;
    struct StreamFile {
        disc::FileHandle handle{};bool open{};
        ~StreamFile(){if(open)disc::close_file(handle);}
    } stream;
    stream.open=disc::open_file("E021.EPK",stream.handle);
    if(!stream.open||stream.handle.size!=5850808)return false;
    E021ReadWindow reader(stream.handle.size,[&](auto at,auto dst,auto n){return disc::read_file_at(stream.handle,at,dst,n);});
    std::array<std::uint8_t,24> header{};
    E021ScenePlan scene;
    if(!reader.read(0,header.data(),header.size())||!decodeE021Scene(prg,{header.data(),header.size(),0},stream.handle.size,scene)||scene.stream!="E021.EPK")return false;
    if(!preflightE021Epk(stream.handle.size,[&](auto at,auto dst,auto n){return reader.read(at,dst,n);},candidate.stream))return false;
    if(!disc::mounted()||disc::selected_disc()!=1)return false;
    if(validatedPrg)*validatedPrg=std::move(raw);
    out=candidate;return true;
}
