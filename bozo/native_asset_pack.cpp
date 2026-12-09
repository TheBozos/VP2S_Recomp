#include "native_asset_pack.h"
#include "bozo/app/frame_waits.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <io.h>
#include <memoryapi.h>
#endif

namespace vp2s {
namespace {
bool seekTo(std::FILE *f,uint64_t at){
#ifdef _WIN32
    return _fseeki64(f,int64_t(at),SEEK_SET)==0;
#else
    return fseeko(f,off_t(at),SEEK_SET)==0;
#endif
}
// {disc:010x}_... : the disc byte position a converted file was made from.
std::optional<uint64_t> discOf(const std::string &name){
    if(name.size()<11 || name[10]!='_')return std::nullopt;
    uint64_t v=0;
    for(unsigned i=0;i<10;++i){const char c=name[i];
        if(c>='0' && c<='9')v=v*16+uint64_t(c-'0');else if(c>='a' && c<='f')v=v*16+uint64_t(c-'a'+10);else return std::nullopt;}
    return v;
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
        if(const auto disc=discOf(name))byDisc.push_back({*disc,e});
        if(!index.emplace(std::move(name),e).second)fail("duplicate entry");
    }
    std::sort(byDisc.begin(),byDisc.end(),[](const Placed &a,const Placed &b){return a.disc<b.disc;});
#ifdef _WIN32
    // The mapping replaces the stream when Windows gives it (a 64-bit process maps the 2.2 GB mesh pack whole).
    if(sizeof(void *)==8 && fileSize>0){
        const HANDLE handle=reinterpret_cast<HANDLE>(_get_osfhandle(_fileno(file)));
        if(const HANDLE m=CreateFileMappingW(handle,nullptr,PAGE_READONLY,0,0,nullptr)){
            if(const void *v=MapViewOfFile(m,FILE_MAP_READ,0,0,0)){mapping=m;view=static_cast<const uint8_t *>(v);std::fclose(file);file=nullptr;}
            else CloseHandle(m);
        }
    }
#endif
}

AssetPack::~AssetPack(){
#ifdef _WIN32
    if(view)UnmapViewOfFile(view);
    if(mapping)CloseHandle(static_cast<HANDLE>(mapping));
#endif
    if(file)std::fclose(file);
}

std::optional<std::vector<uint8_t>> AssetPack::read(const std::string &name)const{
    const bozo::app::FrameWait wait(bozo::app::FrameWait::Files);   // the frame stats: a slow frame's file reads
    if(view)if(const auto found=index.find(name);found!=index.end()){
        const uint8_t *from=view+found->second.offset;
        return std::vector<uint8_t>(from,from+found->second.size);
    }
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

uint64_t AssetPack::prefetchAll()const{
#ifdef _WIN32
    if(!view)return 0;
    WIN32_MEMORY_RANGE_ENTRY range{const_cast<uint8_t *>(view),size_t(fileSize)};
    if(PrefetchVirtualMemory(GetCurrentProcess(),1,&range,0))return fileSize;
#endif
    return 0;
}

uint64_t AssetPack::prefetchDisc(uint64_t from,uint64_t to)const{
#ifdef _WIN32
    if(!view || from>=to)return 0;
    std::vector<WIN32_MEMORY_RANGE_ENTRY> ranges;uint64_t bytes=0;
    auto it=std::lower_bound(byDisc.begin(),byDisc.end(),from,[](const Placed &p,uint64_t d){return p.disc<d;});
    for(;it!=byDisc.end() && it->disc<to;++it){
        if(!it->entry.size)continue;
        auto *begin=const_cast<uint8_t *>(view+it->entry.offset);
        // Files next to each other in the pack go as one range.
        if(!ranges.empty() && static_cast<uint8_t *>(ranges.back().VirtualAddress)+ranges.back().NumberOfBytes==begin)
            ranges.back().NumberOfBytes+=size_t(it->entry.size);
        else ranges.push_back({begin,size_t(it->entry.size)});
        bytes+=it->entry.size;
    }
    if(!ranges.empty() && PrefetchVirtualMemory(GetCurrentProcess(),ranges.size(),ranges.data(),0))return bytes;
#else
    (void)from;(void)to;
#endif
    return 0;
}

AssetPrefetcher::AssetPrefetcher():worker([this]{
    std::unique_lock held(lock);
    for(;;){
        wake.wait(held,[this]{return stopping || !jobs.empty();});
        if(stopping)return;
        auto job=std::move(jobs.front());jobs.pop_front();
        held.unlock();job();held.lock();
    }
}){}

AssetPrefetcher::~AssetPrefetcher(){
    {std::lock_guard held(lock);stopping=true;jobs.clear();}
    wake.notify_one();worker.join();
}

void AssetPrefetcher::post(std::function<void()> job){
    {std::lock_guard held(lock);jobs.push_back(std::move(job));}
    wake.notify_one();
}

}
