// The texture pack converter's parts (bozo/native_texture_pack.h). Everything here is made up: no game data.
#include "../bozo/native_texture_pack.h"
#include "bozo/render/png_read.h"
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <stdexcept>
namespace tp=vp2s::texturepack;
namespace {
int failures=0;
void check(bool ok,const char *what){if(!ok){std::fprintf(stderr,"FAIL %s\n",what);++failures;}}
std::vector<uint8_t> bytes(size_t n){std::vector<uint8_t> b(n);for(size_t i=0;i<n;++i)b[i]=uint8_t(i*7+(i>>8)*13+3);return b;}
void put(std::vector<uint8_t> &b,uint64_t v,unsigned n){while(n--){b.push_back(uint8_t(v));v>>=8;}}
}
int main(){
    // XXH3-64 values from the reference library (python xxhash) on the same bytes.
    const auto b=bytes(70000);
    for(const auto &[n,h]:std::initializer_list<std::pair<size_t,uint64_t>>{{17,0x714a04408e79b80f},{64,0x287eb1fa9e4be2c1},{100,0xb5937857f0d78c9f},
        {128,0x67425a03650261bf},{241,0x8beadd3a8874fe17},{256,0x3c38817f6d79c0da},{1024,0xa6f1a01606138456},{1088,0xc7d84b42188f514f},
        {4096,0xd9d53865f3518d6b},{65536,0xede6b1ff51bf8916},{70000,0x1f654d7341ac59ae}})check(tp::xxh3(b.data(),n)==h,"xxh3");
    // deflate and inflate, on noise, runs, nothing and more than one block; a cut stream throws.
    std::vector<uint8_t> noise(300000);uint32_t x=1;for(auto &v:noise){x=x*1664525u+1013904223u;v=uint8_t(x>>24);}
    for(const auto &in:{b,noise,std::vector<uint8_t>(200000,7),std::vector<uint8_t>{},std::vector<uint8_t>{1,2,3}}){
        const auto packed=tp::deflate(in);check(tp::inflate(packed.data(),packed.size(),in.size())==in,"deflate round trip");
        bool threw=false;if(in.size()>10){try{tp::inflate(packed.data(),packed.size()/2,in.size());}catch(const std::runtime_error &){threw=true;}check(threw,"cut stream refused");}}
    // A PNG the engine reads back.
    {std::vector<uint32_t> px(64*48);for(size_t i=0;i<px.size();++i)px[i]=uint32_t(i*2654435761u);for(size_t i=0;i<1000;++i)px[i]=0x80102030u+uint32_t(i/64);
     const auto png=tp::encodePng(px,64,48);uint32_t w=0,h=0;std::vector<uint32_t> back;std::string why;
     check(bozo::render::decodePng(png.data(),png.size(),w,h,back,&why) && w==64 && h==48 && back==px,"png round trip");}
    // Names.
    {const auto n=tp::imageName("textures/SLUS-21452/replacements/ab12-CD-00005a93.dds");check(n && n->first==0xab12 && n->second==0xcd,"indexed name");
     const auto d=tp::imageName("replacements/ab12-00005a80.dds");check(d && d->first==0xab12 && !d->second,"direct name");
     const auto r=tp::imageName("replacements/ab12-cd-r64x32-00005a93.dds");check(r && r->second==0xcd,"region name");
     check(!tp::imageName("textures/dumps/ab12-cd-00005a93.dds") && !tp::imageName("readme.txt") && !tp::imageName("x-y-z.dds"),"other names");}
    // Memory layout: every texel lands once (a texture of distinct bytes keeps its bytes), and T4 keeps its nibbles.
    {std::vector<uint8_t> t(256);for(size_t i=0;i<256;++i)t[i]=uint8_t(i);auto m=tp::memoryBlocks(0x13,16,16,t.data());check(m.size()==256,"T8 block");
     std::vector<int> seen(256);for(auto v:m)++seen[v];bool once=true;for(int n:seen)once=once && n==1;check(once && m[0]==0 && m[4]==1,"T8 texels once");
     std::vector<uint8_t> t4(32*16);for(size_t i=0;i<t4.size();++i)t4[i]=uint8_t(i&15);m=tp::memoryBlocks(0x14,32,16,t4.data());std::vector<int> n4(16);
     for(auto v:m){++n4[v&15];++n4[v>>4];}bool even=m.size()==256;for(int n:n4)even=even && n==32;check(even,"T4 texels once");
     std::vector<uint8_t> t32(8*8*4);for(size_t i=0;i<64;++i)t32[4*i]=uint8_t(i);m=tp::memoryBlocks(0,8,8,t32.data());check(m.size()==256 && m[4]==1 && m[8]==8,"CT32 block");}
    // DXT5: one block, colours white and black, alpha 255 and 0.
    {std::vector<uint8_t> d(128+16);std::memcpy(d.data(),"DDS ",4);d[12]=d[16]=4;std::memcpy(&d[84],"DXT5",4);d[128]=255;d[136]=d[137]=0xff;d[140]=1;
     uint32_t w=0,h=0;std::vector<uint32_t> px;check(tp::decodeDds(d,w,h,px).empty() && w==4 && h==4 && px[0]==0xff000000u && px[1]==0xffffffffu,"DXT5 block");
     std::memcpy(&d[84],"DX10",4);check(!tp::decodeDds(d,w,h,px).empty(),"other DDS refused");}
    // A zip with one image (ZIP64 sizes in the directory) and a file that is no zip.
    {std::vector<uint8_t> z;const std::string name="replacements/ab12-cd-00005a93.dds";
     put(z,0x04034b50,4);put(z,0,22);put(z,name.size(),2);put(z,0,2);z.insert(z.end(),name.begin(),name.end());put(z,0x11223344,4);const auto at=z.size();
     put(z,0x02014b50,4);put(z,0,16);put(z,0xffffffff,4);put(z,0xffffffff,4);put(z,name.size(),2);put(z,20,2);put(z,0,10);put(z,0,4);
     z.insert(z.end(),name.begin(),name.end());put(z,1,2);put(z,16,2);put(z,4,8);put(z,4,8);const auto end=z.size();
     put(z,0x06054b50,4);put(z,0,8);put(z,end-at,4);put(z,at,4);put(z,0,2);
     const auto file=(std::filesystem::temp_directory_path()/"vp2s_texture_pack_check.zip").string();
     const auto write=[&](const std::vector<uint8_t> &v){std::ofstream o(file,std::ios::binary);o.write(reinterpret_cast<const char *>(v.data()),std::streamsize(v.size()));};
     write(z);try{const auto i=tp::images(file);check(i.size()==1 && i.begin()->second.size==4 && i.begin()->second.packed==4 && i.begin()->second.header==0,"zip entry");}
     catch(const std::exception &e){std::fprintf(stderr,"%s\n",e.what());check(false,"zip read");}
     bool threw=false;write(b);try{tp::images(file);}catch(const std::runtime_error &){threw=true;}check(threw,"not a zip");
     threw=false;z.resize(z.size()/2);write(z);try{tp::images(file);}catch(const std::runtime_error &){threw=true;}check(threw,"cut zip");
     std::filesystem::remove(file);}
    if(!failures)std::puts("texture pack: ok");return failures!=0;
}
