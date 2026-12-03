// AssetPack (bozo/native_asset_pack.h): files read by name from <directory>.pack, the loose file when the pack lacks
// it or there is none, and a damaged index refused.
#include "../bozo/native_asset_pack.h"
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
int failures=0;
void check(bool ok,const char *what){if(!ok){std::fprintf(stderr,"FAIL: %s\n",what);++failures;}}
void put(std::vector<uint8_t> &out,const void *p,size_t n){const auto *b=static_cast<const uint8_t *>(p);out.insert(out.end(),b,b+n);}
void write(const std::filesystem::path &path,const std::vector<uint8_t> &bytes){
    std::ofstream(path,std::ios::binary).write(reinterpret_cast<const char *>(bytes.data()),std::streamsize(bytes.size()));}
// The tool's layout: "VPAK", 1, count; per entry length, name, offset, size; then the bytes.
std::vector<uint8_t> pack(const std::vector<std::pair<std::string,std::string>> &files){
    std::vector<uint8_t> out;const uint32_t version=1,count=uint32_t(files.size());put(out,"VPAK",4);put(out,&version,4);put(out,&count,4);
    uint64_t at=12;for(const auto &[name,data]:files)at+=4+name.size()+16;
    for(const auto &[name,data]:files){const uint32_t n=uint32_t(name.size());const uint64_t size=data.size();
        put(out,&n,4);put(out,name.data(),n);put(out,&at,8);put(out,&size,8);at+=size;}
    for(const auto &[name,data]:files)put(out,data.data(),data.size());
    return out;
}
std::string text(const std::optional<std::vector<uint8_t>> &bytes){return bytes?std::string(bytes->begin(),bytes->end()):std::string("<none>");}
}

int main(){
    const auto root=std::filesystem::temp_directory_path()/"vp2s_asset_pack_check";
    std::filesystem::remove_all(root);
    const auto dir=root/"meshes";std::filesystem::create_directories(dir);
    write(dir/"loose.mesh",{'L','O','O','S','E'});
    write(dir/"a.mesh",{'o','l','d'});

    {   // No pack: the loose files.
        vp2s::AssetPack files(dir);
        check(!files.packed(),"no pack is not packed");
        check(text(files.read("loose.mesh"))=="LOOSE","loose file without a pack");
        check(!files.read("missing.mesh"),"missing file without a pack");
    }
    write(root/"meshes.pack",pack({{"a.mesh","first"},{"b.tex",std::string("se\0cond",7)},{"empty",""}}));
    {   // The pack wins over a loose file of the same name; names it lacks come from the directory.
        vp2s::AssetPack files(dir);
        check(files.packed() && files.entries()==3,"pack opened with its three entries");
        check(text(files.read("a.mesh"))=="first","packed bytes, not the loose file's");
        check(text(files.read("b.tex"))==std::string("se\0cond",7),"packed bytes with a zero byte");
        check(files.read("empty") && files.read("empty")->empty(),"empty packed file");
        check(text(files.read("loose.mesh"))=="LOOSE","loose fallback beside a pack");
        check(!files.read("missing.mesh"),"missing in both");
    }
    const auto refused=[&](std::vector<uint8_t> bytes,const char *what){
        write(root/"meshes.pack",bytes);bool threw=false;
        try{vp2s::AssetPack files(dir);}catch(const std::runtime_error &){threw=true;}
        check(threw,what);};
    auto good=pack({{"a.mesh","first"}});
    {auto b=good;b[0]='X';refused(b,"wrong magic refused");}
    {auto b=good;b[4]=2;refused(b,"wrong version refused");}
    {auto b=good;b.resize(20);refused(b,"truncated index refused");}
    {auto b=good;const uint64_t size=1000;std::memcpy(b.data()+12+4+6+8,&size,8);refused(b,"entry past the end refused");}
    refused(pack({{"a.mesh","x"},{"a.mesh","y"}}),"duplicate name refused");
    std::filesystem::remove_all(root);
    if(failures)return 1;
    std::puts("asset pack: ok");
    return 0;
}
