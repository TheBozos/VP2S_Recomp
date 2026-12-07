#include "native_asset_pack.h"
#include "bozo/app/frame_waits.h"
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace vp2s {
namespace {
bool seekTo(std::FILE *f,uint64_t at){
#ifdef _WIN32
    return _fseeki64(f,int64_t(at),SEEK_SET)==0;
#else
    return fseeko(f,off_t(at),SEEK_SET)==0;
#endif
}
}

AssetPack::AssetPack(std::filesystem::path directory):root(std::move(directory)){
    if(root.empty())return;
    auto path=root;path+=".pack";
    std::error_code error;
    if(!std::filesystem::is_regular_file(path,error))return;
    fileSize=std::filesystem::file_size(path,error);
    if(error)return;
#ifdef _WIN32
    file=_wfopen(path.wstring().c_str(),L"rb");
#else
    file=std::fopen(path.string().c_str(),"rb");
#endif
    if(!file)return;
    // "VPAK", version 1, count; per entry: name length, name, offset, size (little endian); the files' bytes follow.
    const auto fail=[&](const char *why){std::fclose(file);file=nullptr;index.clear();throw std::runtime_error(std::string("asset pack ")+path.string()+": "+why);};
    const auto take=[&](void *to,size_t n){if(std::fread(to,1,n,file)!=n)fail("truncated index");};
    char magic[4];uint32_t version=0,count=0;take(magic,4);take(&version,4);take(&count,4);
    if(std::memcmp(magic,"VPAK",4)!=0 || version!=1)fail("not a version 1 pack (tools/vp2_asset_pack.py)");
    if(count>1000000)fail("entry count outside bounds");
    index.reserve(count);
    for(uint32_t i=0;i<count;++i){
        uint32_t length=0;take(&length,4);if(!length || length>255)fail("entry name length outside bounds");
        std::string name(length,'\0');take(name.data(),length);
        Entry e;take(&e.offset,8);take(&e.size,8);
        if(e.offset>fileSize || e.size>fileSize-e.offset)fail("entry outside the file");
        if(!index.emplace(std::move(name),e).second)fail("duplicate entry");
    }
}

AssetPack::~AssetPack(){if(file)std::fclose(file);}

std::optional<std::vector<uint8_t>> AssetPack::read(const std::string &name)const{
    const bozo::app::FrameWait wait(bozo::app::FrameWait::Files);   // the frame stats: a slow frame's file reads
    if(file)if(const auto found=index.find(name);found!=index.end()){
        std::vector<uint8_t> bytes(found->second.size);
        std::lock_guard lock(reading);
        if(!seekTo(file,found->second.offset) || std::fread(bytes.data(),1,bytes.size(),file)!=bytes.size())
            throw std::runtime_error("asset pack read failed: "+name);
        return bytes;
    }
    std::ifstream in(root/name,std::ios::binary);
    if(!in)return std::nullopt;
    return std::vector<uint8_t>{std::istreambuf_iterator<char>(in),{}};
}

}
