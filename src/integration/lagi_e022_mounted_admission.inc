#include "lagi/e022_mounted_admission.h"
#include "lagi/e021_read_window.h"
#include "lagi/disc_image.h"
bool lagiPreflightE022MountedScene(lagi::E022MountedAdmission& out,std::vector<std::uint8_t>* validatedPrg){
    using namespace lagi;
    if(!disc::mounted()||disc::selected_disc()!=1)return false;
    auto size=[](const char* name){std::uint32_t n=0;return disc::file_size(name,n)?n:0u;};
    if(size("TWN_E022.PRG")!=49208)return false;
    std::vector<std::uint8_t> raw,mesh;
    if(!disc::read_file("TWN_E022.PRG",raw)||raw.size()!=49208)return false;
    E022MountedAdmission candidate;
    E022BackgroundPlan bg;
    if(!preflightE022Startup(raw.data(),raw.size(),size,candidate.startup)||
       !validateE022Script(raw.data(),raw.size())||!decodeE022Background(raw.data(),raw.size(),bg))return false;
    for(unsigned i=0;i<bg.files.size();++i)if(size(bg.files[i])!=bg.fileSize[i])return false;
    if(!disc::read_file("CAMPMP3.MCB",mesh)||!preflightE022Grid(E021Bytes{raw.data(),raw.size(),0x06054000},
        E021Bytes{mesh.data(),mesh.size(),0},size("CAMPMP3.CGB"),candidate.grid))return false;
    struct StreamFile {
        disc::FileHandle handle{};bool open{};
        ~StreamFile(){if(open)disc::close_file(handle);}
    } stream;
    stream.open=disc::open_file("E022.EPK",stream.handle);
    if(!stream.open||stream.handle.size!=3500208)return false;
    E021ReadWindow reader(stream.handle.size,[&](auto at,auto dst,auto n){return disc::read_file_at(stream.handle,at,dst,n);});
    if(!preflightE022Epk(stream.handle.size,[&](auto at,auto dst,auto n){return reader.read(at,dst,n);},candidate.stream))return false;
    if(!disc::mounted()||disc::selected_disc()!=1)return false;
    if(validatedPrg)*validatedPrg=std::move(raw);
    out=candidate;return true;
}
