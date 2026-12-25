#include "native_texture_pack.h"
#include "native_asset_pack.h"
#include "bozo/hash.h"
#include "bozo/render/worker_priority.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <queue>
#include <set>
#include <sstream>
#include <stdexcept>
#include <thread>

namespace vp2s {
namespace fs=std::filesystem;
namespace texturepack {
namespace {
uint64_t rd64(const uint8_t *p){uint64_t v;std::memcpy(&v,p,8);return v;}
uint32_t rd32(const uint8_t *p){uint32_t v;std::memcpy(&v,p,4);return v;}
uint16_t rd16(const uint8_t *p){uint16_t v;std::memcpy(&v,p,2);return v;}

// XXH3-64 (the public xxHash specification): the default secret, seed 0.
constexpr uint8_t kSecret[192]={
    0xb8,0xfe,0x6c,0x39,0x23,0xa4,0x4b,0xbe,0x7c,0x01,0x81,0x2c,0xf7,0x21,0xad,0x1c,0xde,0xd4,0x6d,0xe9,0x83,0x90,0x97,0xdb,0x72,0x40,0xa4,0xa4,0xb7,0xb3,0x67,0x1f,
    0xcb,0x79,0xe6,0x4e,0xcc,0xc0,0xe5,0x78,0x82,0x5a,0xd0,0x7d,0xcc,0xff,0x72,0x21,0xb8,0x08,0x46,0x74,0xf7,0x43,0x24,0x8e,0xe0,0x35,0x90,0xe6,0x81,0x3a,0x26,0x4c,
    0x3c,0x28,0x52,0xbb,0x91,0xc3,0x00,0xcb,0x88,0xd0,0x65,0x8b,0x1b,0x53,0x2e,0xa3,0x71,0x64,0x48,0x97,0xa2,0x0d,0xf9,0x4e,0x38,0x19,0xef,0x46,0xa9,0xde,0xac,0xd8,
    0xa8,0xfa,0x76,0x3f,0xe3,0x9c,0x34,0x3f,0xf9,0xdc,0xbb,0xc7,0xc7,0x0b,0x4f,0x1d,0x8a,0x51,0xe0,0x4b,0xcd,0xb4,0x59,0x31,0xc8,0x9f,0x7e,0xc9,0xd9,0x78,0x73,0x64,
    0xea,0xc5,0xac,0x83,0x34,0xd3,0xeb,0xc3,0xc5,0x81,0xa0,0xff,0xfa,0x13,0x63,0xeb,0x17,0x0d,0xdd,0x51,0xb7,0xf0,0xda,0x49,0xd3,0x16,0x55,0x26,0x29,0xd4,0x68,0x9e,
    0x2b,0x16,0xbe,0x58,0x7d,0x47,0xa1,0xfc,0x8f,0xf8,0xb8,0xd1,0x7a,0xd0,0x31,0xce,0x45,0xcb,0x3a,0x8f,0x95,0x16,0x04,0x28,0xaf,0xd7,0xfb,0xca,0xbb,0x4b,0x40,0x7e};
constexpr uint64_t P1=0x9E3779B185EBCA87ull,P2=0xC2B2AE3D27D4EB4Full,P3=0x165667B19E3779F9ull,P4=0x85EBCA77C2B2AE63ull,P5=0x27D4EB2F165667C5ull;
constexpr uint32_t Q1=0x9E3779B1u,Q2=0x85EBCA77u,Q3=0xC2B2AE3Du;
uint64_t fold(uint64_t a,uint64_t b){const auto r=static_cast<unsigned __int128>(a)*b;return uint64_t(r)^uint64_t(r>>64);}
uint64_t avalanche(uint64_t h){h^=h>>37;h*=0x165667919E3779F9ull;return h^(h>>32);}
uint64_t mix(const uint8_t *p,const uint8_t *s){return fold(rd64(p)^rd64(s),rd64(p+8)^rd64(s+8));}
void stripe(uint64_t (&acc)[8],const uint8_t *p,const uint8_t *s){
    for(unsigned i=0;i<8;++i){const uint64_t v=rd64(p+8*i),k=v^rd64(s+8*i);acc[i^1]+=v;acc[i]+=(k&0xffffffffu)*(k>>32);}}
}
uint64_t xxh3(const uint8_t *p,size_t n){
    if(n<17 || (n>128 && n<=240))throw std::invalid_argument("xxh3: a length this file does not use");
    if(n<=128){
        uint64_t acc=n*P1;
        if(n>32){if(n>64){if(n>96)acc+=mix(p+48,kSecret+96)+mix(p+n-64,kSecret+112);
                acc+=mix(p+32,kSecret+64)+mix(p+n-48,kSecret+80);}
            acc+=mix(p+16,kSecret+32)+mix(p+n-32,kSecret+48);}
        return avalanche(acc+mix(p,kSecret)+mix(p+n-16,kSecret+16));
    }
    uint64_t acc[8]={Q3,P1,P2,P3,P4,Q2,P5,Q1};
    const size_t blocks=(n-1)/1024;
    for(size_t b=0;b<blocks;++b){for(unsigned s=0;s<16;++s)stripe(acc,p+b*1024+s*64,kSecret+8*s);
        for(unsigned i=0;i<8;++i)acc[i]=(acc[i]^(acc[i]>>47)^rd64(kSecret+128+8*i))*Q1;}
    for(size_t s=0,e=(n-1-blocks*1024)/64;s<e;++s)stripe(acc,p+blocks*1024+s*64,kSecret+8*s);
    stripe(acc,p+n-64,kSecret+121);
    uint64_t r=n*P1;for(unsigned i=0;i<4;++i)r+=fold(acc[2*i]^rd64(kSecret+11+16*i),acc[2*i+1]^rd64(kSecret+19+16*i));
    return avalanche(r);
}

namespace {
struct Huffman{   // canonical codes, decoded through a 10-bit table then bit by bit
    std::array<uint16_t,16> count{};std::vector<uint16_t> symbols;std::array<uint16_t,1024> quick{};   // length << 12 is too wide: length*512+symbol
    void build(const uint8_t *lengths,size_t n){
        count={};for(size_t i=0;i<n;++i)++count[lengths[i]];count[0]=0;
        std::array<uint16_t,16> at{};for(unsigned l=1;l<15;++l)at[l+1]=at[l]+count[l];
        symbols.assign(n,0);auto next=at;for(size_t i=0;i<n;++i)if(lengths[i])symbols[next[lengths[i]]++]=uint16_t(i);
        quick.fill(0);uint32_t code=0;size_t index=0;int left=1;
        for(unsigned l=1;l<16;++l){left=left*2-count[l];if(left<0)throw std::runtime_error("bad compressed data (codes)");
            for(unsigned k=0;k<count[l];++k,++code,++index)if(l<=10){uint32_t r=0;for(unsigned b=0;b<l;++b)r|=(code>>b&1)<<(l-1-b);
                for(;r<1024;r+=1u<<l)quick[r]=uint16_t(l*512+symbols[index]);}
            code<<=1;}
    }
};
struct Bits{
    const uint8_t *p,*end;uint64_t hold=0;unsigned n=0;
    void fill(){while(n<=56 && p<end){hold|=uint64_t(*p++)<<n;n+=8;}}
    uint32_t get(unsigned c){fill();if(n<c)throw std::runtime_error("bad compressed data (cut short)");
        const auto v=uint32_t(hold&((1ull<<c)-1));hold>>=c;n-=c;return v;}
    unsigned decode(const Huffman &h){fill();const auto q=h.quick[hold&1023];if(q){const unsigned l=q/512;if(l>n)throw std::runtime_error("bad compressed data (cut short)");
            hold>>=l;n-=l;return q&511;}
        int code=0,first=0,index=0;
        for(unsigned l=1;l<16;++l){code|=int(get(1));const int c=h.count[l];if(code-c<first)return h.symbols[size_t(index+code-first)];
            index+=c;first=(first+c)<<1;code<<=1;}
        throw std::runtime_error("bad compressed data (code)");}
};
}
std::vector<uint8_t> inflate(const uint8_t *data,size_t size,size_t expected){
    static constexpr uint16_t lb[]={3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
    static constexpr uint8_t lx[]={0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
    static constexpr uint16_t db[]={1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
    Bits in{data,data+size};std::vector<uint8_t> out(expected);size_t at=0;
    const auto room=[&](size_t n){if(n>expected-at)throw std::runtime_error("bad compressed data (longer than its size)");};
    for(bool last=false;!last;){
        last=in.get(1);const unsigned type=in.get(2);
        if(type==0){in.get(in.n&7);const unsigned n=in.get(16),m=in.get(16);if((n^m)!=0xffff)throw std::runtime_error("bad compressed data (stored)");
            room(n);for(unsigned i=0;i<n;++i)out[at++]=uint8_t(in.get(8));continue;}
        if(type==3)throw std::runtime_error("bad compressed data (block)");
        uint8_t lengths[320]={};unsigned nl=288,nd=30;Huffman lit,dist;
        if(type==1){std::fill(lengths,lengths+144,8);std::fill(lengths+144,lengths+256,9);std::fill(lengths+256,lengths+280,7);std::fill(lengths+280,lengths+288,8);std::fill(lengths+288,lengths+318,5);}
        else{
            static constexpr uint8_t order[]={16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
            nl=in.get(5)+257;nd=in.get(5)+1;const unsigned nc=in.get(4)+4;if(nl>286 || nd>30)throw std::runtime_error("bad compressed data (counts)");
            uint8_t cl[19]={};for(unsigned i=0;i<nc;++i)cl[order[i]]=uint8_t(in.get(3));
            Huffman h;h.build(cl,19);
            for(unsigned i=0;i<nl+nd;){const unsigned s=in.decode(h);if(s<16){lengths[i++]=uint8_t(s);continue;}
                if(s==16 && !i)throw std::runtime_error("bad compressed data (repeat)");
                const uint8_t v=s==16?lengths[i-1]:0;unsigned k=s==16?3+in.get(2):s==17?3+in.get(3):11+in.get(7);
                if(i+k>nl+nd)throw std::runtime_error("bad compressed data (repeat)");while(k--)lengths[i++]=v;}
        }
        lit.build(lengths,nl);dist.build(lengths+nl,nd);
        for(;;){const unsigned s=in.decode(lit);if(s<256){room(1);out[at++]=uint8_t(s);continue;}if(s==256)break;
            if(s>285)throw std::runtime_error("bad compressed data (length)");
            const size_t n=lb[s-257]+in.get(lx[s-257]);const unsigned d=in.decode(dist);if(d>29)throw std::runtime_error("bad compressed data (distance)");
            const size_t back=db[d]+in.get(d<4?0:d/2-1);if(back>at)throw std::runtime_error("bad compressed data (distance)");
            room(n);for(size_t i=0;i<n;++i,++at)out[at]=out[at-back];}
    }
    if(at!=expected)throw std::runtime_error("bad compressed data (shorter than its size)");
    return out;
}

namespace {
// Code lengths (at most `limit`) for the symbols' counts.
std::vector<uint8_t> codeLengths(std::vector<uint32_t> count,unsigned limit){
    const size_t n=count.size();std::vector<uint8_t> lengths(n,0);
    for(;;){
        using Node=std::pair<uint64_t,int>;std::priority_queue<Node,std::vector<Node>,std::greater<>> heap;
        std::vector<int> parent(2*n,-1);for(size_t i=0;i<n;++i)if(count[i])heap.push({count[i],int(i)});
        if(heap.empty())return lengths;
        if(heap.size()==1){lengths[size_t(heap.top().second)]=1;return lengths;}
        int next=int(n);while(heap.size()>1){const auto a=heap.top();heap.pop();const auto b=heap.top();heap.pop();
            parent[size_t(a.second)]=parent[size_t(b.second)]=next;heap.push({a.first+b.first,next++});}
        std::vector<uint8_t> depth(size_t(next),0);unsigned most=0;
        for(int i=next-2;i>=0;--i)if(parent[size_t(i)]>=0){depth[size_t(i)]=uint8_t(depth[size_t(parent[size_t(i)])]+1);if(i<int(n))most=std::max<unsigned>(most,depth[size_t(i)]);}
        if(most<=limit){std::copy_n(depth.begin(),n,lengths.begin());return lengths;}
        for(auto &c:count)if(c)c=(c+3)/4+1;   // flatter counts, shorter longest code
    }
}
std::vector<uint16_t> codes(const std::vector<uint8_t> &lengths){   // bit-reversed, as deflate packs them
    std::array<uint32_t,17> count{},next{};for(auto l:lengths)++count[l];count[0]=0;for(unsigned l=1;l<16;++l)next[l+1]=(next[l]+count[l])<<1;
    std::vector<uint16_t> out(lengths.size());for(size_t i=0;i<out.size();++i)if(const unsigned l=lengths[i]){uint32_t c=next[l]++,v=0;for(unsigned b=0;b<l;++b)v|=(c>>b&1)<<(l-1-b);out[i]=uint16_t(v);}
    return out;}
struct Output{std::vector<uint8_t> bytes;uint64_t hold=0;unsigned n=0;
    void put(uint32_t v,unsigned c){hold|=uint64_t(v)<<n;n+=c;while(n>=8){bytes.push_back(uint8_t(hold));hold>>=8;n-=8;}}
    void flush(){if(n){bytes.push_back(uint8_t(hold));hold=0;n=0;}}};
constexpr uint16_t kLengthBase[]={3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
constexpr uint8_t kLengthExtra[]={0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
constexpr uint16_t kDistanceBase[]={1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
}
// Raw deflate: one match looked up per position, blocks of 64K symbols with codes of their own.
std::vector<uint8_t> deflate(const std::vector<uint8_t> &in){
    struct Symbol{uint16_t length,value;};   // length 0: a byte; else a match and its distance
    Output out;std::vector<uint32_t> table(1u<<15,0);std::vector<Symbol> run;run.reserve(65536);
    static const auto lengthCode=[]{std::array<uint8_t,259> t{};for(unsigned l=3,c=0;l<259;++l){while(c<28 && l>=kLengthBase[c+1])++c;t[l]=uint8_t(c);}return t;}();
    const auto distanceCode=[](unsigned d){unsigned c=0;for(unsigned step=16;step;step>>=1)if(c+step<30 && d>=kDistanceBase[c+step])c+=step;return c;};
    size_t at=0;const size_t size=in.size();
    do{
        run.clear();std::vector<uint32_t> lit(286,0),dist(30,0);lit[256]=1;
        while(at<size && run.size()<65535){
            unsigned length=0,back=0;
            if(at+4<=size){const uint32_t v=rd32(&in[at]);auto &slot=table[(v*2654435761u)>>17];const size_t from=slot;slot=uint32_t(at+1);
                if(from && at+1-from<=32768 && rd32(&in[from-1])==v){const size_t most=std::min<size_t>(258,size-at);length=4;
                    while(length<most && in[from-1+length]==in[at+length])++length;back=unsigned(at+1-from);}}
            if(length){run.push_back({uint16_t(length),uint16_t(back-1)});++lit[257u+lengthCode[length]];++dist[distanceCode(back)];at+=length;}
            else{run.push_back({0,in[at]});++lit[in[at++]];}
        }
        if(std::ranges::count(dist,0u)==30)dist[0]=1;
        const auto ll=codeLengths(lit,15),dl=codeLengths(dist,15);const auto lc=codes(ll),dc=codes(dl);
        out.put(at==size,1);out.put(2,2);out.put(286-257,5);out.put(30-1,5);
        std::vector<uint8_t> all(ll);all.insert(all.end(),dl.begin(),dl.end());std::vector<uint32_t> used(19,0);for(auto l:all)++used[l];
        const auto cl=codeLengths(used,7);const auto cc=codes(cl);
        static constexpr uint8_t order[]={16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
        out.put(15,4);for(auto o:order)out.put(cl[o],3);for(auto l:all)out.put(cc[l],cl[l]);
        for(const auto &s:run)if(!s.length)out.put(lc[s.value],ll[s.value]);
            else{const unsigned c=lengthCode[s.length],d=s.value+1u,e=distanceCode(d);out.put(lc[257+c],ll[257+c]);out.put(s.length-kLengthBase[c],kLengthExtra[c]);
                out.put(dc[e],dl[e]);out.put(d-kDistanceBase[e],e<4?0:e/2-1);}
        out.put(lc[256],ll[256]);
    }while(at<size);
    out.flush();return std::move(out.bytes);
}
std::vector<uint8_t> encodePng(const std::vector<uint32_t> &rgba,uint32_t width,uint32_t height){
    const size_t row=size_t(width)*4;const auto *px=reinterpret_cast<const uint8_t *>(rgba.data());
    std::vector<uint8_t> data;data.reserve((row+1)*height);std::vector<uint8_t> line[5];for(auto &l:line)l.resize(row);
    const std::vector<uint8_t> none(row,0);uint32_t s1=1,s2=0;
    for(uint32_t y=0;y<height;++y){   // the filter whose bytes are smallest, as the PNG specification advises
        const uint8_t *p=px+y*row,*up=y?p-row:none.data();unsigned best=0;uint64_t least=~0ull;
        for(unsigned f=0;f<5;++f){uint64_t sum=0;
            for(size_t i=0;i<row;++i){const int a=i<4?0:p[i-4],b=up[i],c=i<4?0:up[i-4];int guess=0;
                if(f==1)guess=a;else if(f==2)guess=b;else if(f==3)guess=(a+b)/2;
                else if(f==4){const int pa=std::abs(b-c),pb=std::abs(a-c),pc=std::abs(a+b-2*c);guess=pa<=pb && pa<=pc?a:pb<=pc?b:c;}
                const auto v=uint8_t(p[i]-guess);line[f][i]=v;sum+=v<128?v:256u-v;}
            if(sum<least){least=sum;best=f;}}
        data.push_back(uint8_t(best));data.insert(data.end(),line[best].begin(),line[best].end());}
    for(auto v:data){s1+=v;if(s1>=65521)s1-=65521;s2+=s1;if(s2>=65521)s2-=65521;}
    static const auto table=[]{std::array<uint32_t,256> t{};for(uint32_t i=0;i<256;++i){uint32_t c=i;for(int k=0;k<8;++k)c=c&1?0xedb88320u^(c>>1):c>>1;t[i]=c;}return t;}();
    std::vector<uint8_t> out{0x89,'P','N','G',13,10,26,10};
    const auto big=[](std::vector<uint8_t> &to,uint32_t v){for(int s=24;s>=0;s-=8)to.push_back(uint8_t(v>>s));};
    const auto chunk=[&](const char *type,const std::vector<uint8_t> &body){big(out,uint32_t(body.size()));const size_t from=out.size();
        out.insert(out.end(),type,type+4);out.insert(out.end(),body.begin(),body.end());uint32_t c=~0u;for(size_t i=from;i<out.size();++i)c=table[(c^out[i])&255]^(c>>8);big(out,~c);};
    std::vector<uint8_t> head;big(head,width);big(head,height);head.insert(head.end(),{8,6,0,0,0});chunk("IHDR",head);
    std::vector<uint8_t> body{0x78,0x01};const auto packed=deflate(data);body.insert(body.end(),packed.begin(),packed.end());big(body,s2<<16|s1);
    chunk("IDAT",body);chunk("IEND",{});return out;
}

// <texture hash>-<palette hash>-[r<w>x<h>-]<TEX0 bits>.dds, the palette hash only for indexed formats; hex.
std::optional<std::pair<uint64_t,std::optional<uint64_t>>> imageName(std::string name){
    std::ranges::transform(name,name.begin(),[](char c){return c=='\\'?'/':c>='A' && c<='Z'?char(c+32):c;});
    if(!name.ends_with(".dds") || name.find("dumps/")!=std::string::npos)return std::nullopt;
    name=name.substr(name.rfind('/')+1);name.resize(name.size()-4);
    std::vector<std::string> parts;std::stringstream in(name);for(std::string p;std::getline(in,p,'-');)parts.push_back(p);
    if(parts.size()>=3 && parts[parts.size()-2].starts_with('r') && parts[parts.size()-2].find('x')!=std::string::npos)parts.erase(parts.end()-2);
    if(parts.size()<2 || parts.size()>3 || parts.back().size()!=8)return std::nullopt;
    for(const auto &p:parts)if(p.empty() || p.size()>16 || p.find_first_not_of("0123456789abcdef")!=std::string::npos)return std::nullopt;
    const auto hex=[](const std::string &s){return std::strtoull(s.c_str(),nullptr,16);};
    return std::pair{hex(parts[0]),parts.size()==3?std::optional<uint64_t>(hex(parts[1])):std::nullopt};
}

Images images(const std::string &zip){
    std::ifstream f(fs::path(zip),std::ios::binary);if(!f)throw std::runtime_error("the file cannot be opened");
    f.seekg(0,std::ios::end);const uint64_t size=uint64_t(f.tellg());
    const auto read=[&](uint64_t at,uint64_t n){if(at>size || n>size-at)throw std::runtime_error("not a zip file, or a download cut short");
        std::vector<uint8_t> b(n);f.seekg(std::streamoff(at));if(n && !f.read(reinterpret_cast<char *>(b.data()),std::streamsize(n)))throw std::runtime_error("the file cannot be read");return b;};
    const uint64_t tailAt=size>66000?size-66000:0;const auto tail=read(tailAt,size-tailAt);
    size_t end=tail.size();for(size_t i=tail.size()>=22?tail.size()-22+1:0;i-->0;)if(rd32(&tail[i])==0x06054b50){end=i;break;}
    if(end==tail.size())throw std::runtime_error("not a zip file, or a download cut short");
    uint64_t length=rd32(&tail[end+12]),at=rd32(&tail[end+16]);
    if((at==0xffffffffu || length==0xffffffffu || rd16(&tail[end+10])==0xffff) && tailAt+end>=20){   // ZIP64
        const auto locator=read(tailAt+end-20,20);
        if(rd32(locator.data())==0x07064b50){const auto record=read(rd64(&locator[8]),56);
            if(rd32(record.data())!=0x06064b50)throw std::runtime_error("not a zip file, or a download cut short");
            length=rd64(&record[40]);at=rd64(&record[48]);}
    }
    const auto directory=read(at,length);Images result;
    for(size_t i=0;i+46<=directory.size() && rd32(&directory[i])==0x02014b50;){
        const uint8_t *e=&directory[i];const size_t n=rd16(e+28),x=rd16(e+30),c=rd16(e+32);
        if(i+46+n+x+c>directory.size())throw std::runtime_error("not a zip file, or a download cut short");
        ZipEntry entry{rd32(e+42),rd32(e+20),rd32(e+24),rd16(e+10)};
        for(size_t k=0;k+4<=x;){const uint8_t *field=e+46+n+k;const size_t m=rd16(field+2);if(k+4+m>x)break;
            if(rd16(field)==1){size_t q=0;const auto wide=[&](uint64_t &v){if(v==0xffffffffu && q+8<=m){v=rd64(field+4+q);q+=8;}};
                wide(entry.size);wide(entry.packed);wide(entry.header);}
            k+=4+m;}
        if(const auto key=imageName(std::string(reinterpret_cast<const char *>(e+46),n)))result[*key]=entry;
        i+=46+n+x+c;
    }
    return result;
}

namespace {
constexpr uint8_t kB32[]={0,1,4,5,16,17,20,21,2,3,6,7,18,19,22,23,8,9,12,13,24,25,28,29,10,11,14,15,26,27,30,31};
constexpr uint8_t kB4[]={0,2,8,10,1,3,9,11,4,6,12,14,5,7,13,15,16,18,24,26,17,19,25,27,20,22,28,30,21,23,29,31};
constexpr uint8_t kC32[]={0,1,4,5,8,9,12,13,2,3,6,7,10,11,14,15};
constexpr uint8_t kC8[4][16]={{0,4,16,20,32,36,48,52,2,6,18,22,34,38,50,54},{8,12,24,28,40,44,56,60,10,14,26,30,42,46,58,62},
    {33,37,49,53,1,5,17,21,35,39,51,55,3,7,19,23},{41,45,57,61,9,13,25,29,43,47,59,63,11,15,27,31}};
constexpr uint8_t kC4[4][32]={{0,8,32,40,64,72,96,104,2,10,34,42,66,74,98,106,4,12,36,44,68,76,100,108,6,14,38,46,70,78,102,110},
    {16,24,48,56,80,88,112,120,18,26,50,58,82,90,114,122,20,28,52,60,84,92,116,124,22,30,54,62,86,94,118,126},
    {65,73,97,105,1,9,33,41,67,75,99,107,3,11,35,43,69,77,101,109,5,13,37,45,71,79,103,111,7,15,39,47},
    {81,89,113,121,17,25,49,57,83,91,115,123,19,27,51,59,85,93,117,125,21,29,53,61,87,95,119,127,23,31,55,63}};
// The unit (word, byte or nibble) of a texel. Odd columns of T8 and T4 swap the lane within the byte pair / byte.
size_t unit32(size_t bw,size_t x,size_t y){return ((y>>5)*bw+(x>>6))*2048+kB32[((y>>3)&3)*8+((x>>3)&7)]*64+((y>>1)&3)*16+kC32[(y&1)*8+(x&7)];}
size_t unit8(size_t bw,size_t x,size_t y){const size_t col=(y>>2)&3,row=(y&3)^((col&1)*2);
    return ((y>>6)*(bw>>1)+(x>>7))*8192+kB32[((y>>4)&3)*8+((x>>4)&7)]*256+col*64+(kC8[row][x&15]^(col&1));}
size_t unit4(size_t bw,size_t x,size_t y){const size_t col=(y>>2)&3,row=(y&3)^((col&1)*2);
    return ((y>>7)*(bw>>1)+(x>>7))*16384+kB4[((y>>4)&7)*4+((x>>5)&3)]*512+col*128+(kC4[row][x&31]^(col&1));}
}
std::vector<uint8_t> memoryBlocks(uint32_t format,uint32_t w,uint32_t h,const uint8_t *texels){
    const bool t4=format==0x14,t8=format==0x13;const size_t bw=std::max<size_t>(w/64,t4 || t8?2:1),bx=t4?32:t8?16:8,by=t4 || t8?16:8;
    const auto byteAt=[&](size_t x,size_t y){return t4?unit4(bw,x,y)>>1:t8?unit8(bw,x,y):unit32(bw,x,y)*4;};
    std::vector<uint8_t> out(((w+bx-1)/bx)*((h+by-1)/by)*256);uint8_t *to=out.data();
    for(size_t y0=0;y0<h;y0+=by)for(size_t x0=0;x0<w;x0+=bx,to+=256){
        const size_t base=byteAt(x0,y0)&~size_t(255);
        for(size_t y=y0;y<std::min<size_t>(h,y0+by);++y)for(size_t x=x0;x<std::min<size_t>(w,x0+bx);++x){
            const size_t i=y*w+x,b=byteAt(x,y)-base;
            if(t4)to[b]|=uint8_t((texels[i]&15)<<((unit4(bw,x,y)&1)*4));
            else if(t8)to[b]=texels[i];
            else std::memcpy(to+b,texels+4*i,4);}}
    return out;
}

std::string decodeDds(const std::vector<uint8_t> &d,uint32_t &width,uint32_t &height,std::vector<uint32_t> &rgba){
    if(d.size()<128 || std::memcmp(d.data(),"DDS ",4))return "not a DDS image";
    height=rd32(&d[12]);width=rd32(&d[16]);const bool five=!std::memcmp(&d[84],"DXT5",4),one=!std::memcmp(&d[84],"DXT1",4);
    if(!five && !one)return "a DDS format this does not read";
    if(!width || !height || width>8192 || height>8192)return "size";
    const size_t bw=(width+3)/4,bh=(height+3)/4,bytes=one?8:16;if(d.size()-128<bw*bh*bytes)return "a DDS image cut short";
    rgba.assign(size_t(width)*height,0);
    for(size_t y=0;y<bh;++y)for(size_t x=0;x<bw;++x){
        const uint8_t *b=&d[128+(y*bw+x)*bytes];uint32_t alpha[8];uint64_t ai=0;std::fill(alpha,alpha+8,255u);
        if(five){const uint32_t a0=b[0],a1=b[1];alpha[0]=a0;alpha[1]=a1;
            if(a0>a1)for(uint32_t k=1;k<7;++k)alpha[k+1]=((7-k)*a0+k*a1)/7;
            else{for(uint32_t k=1;k<5;++k)alpha[k+1]=((5-k)*a0+k*a1)/5;alpha[6]=0;alpha[7]=255;}
            ai=rd64(b)>>16;b+=8;}
        const uint32_t c0=rd16(b),c1=rd16(b+2),ci=rd32(b+4);uint32_t c[4];
        const auto channel=[](uint32_t v,unsigned k){return k==0?((v>>11)&31)*255/31:k==1?((v>>5)&63)*255/63:(v&31)*255/31;};
        for(unsigned n=0;n<4;++n){c[n]=0;for(unsigned k=0;k<3;++k){const uint32_t p=channel(c0,k),q=channel(c1,k);
                const uint32_t v=n==0?p:n==1?q:one && c0<=c1?(n==2?(p+q)/2:0):n==2?(2*p+q)/3:(p+2*q)/3;c[n]|=v<<(8*k);}}
        for(size_t i=0;i<16;++i){const size_t px=x*4+(i&3),py=y*4+(i>>2);if(px>=width || py>=height)continue;
            const unsigned ck=ci>>(2*i)&3;const uint32_t a=five?alpha[ai>>(3*i)&7]:c0<=c1 && ck==3?0:255;
            rgba[py*width+px]=c[ck]|a<<24;}
    }
    return {};
}
}

namespace {
using namespace texturepack;
constexpr const char *kList="vp2s_texture_pack.txt";   // the pack's name and size, then each file written: Remove takes only these
constexpr double kMaxColourDifference=24.0;             // the mean over a shrunk image's channels, 0..255
struct Stop{std::string code,text;};

struct Written{std::string pack;std::set<std::string> files;bool complete=false;};
Written readList(const fs::path &folder){
    Written w;std::ifstream in(folder/kList);std::string line;if(std::getline(in,line) && line.starts_with("pack "))w.pack=line.substr(5);
    while(std::getline(in,line)){if(line=="complete")w.complete=true;
        else if(line.size()==20 && line.ends_with(".png") && line.find_first_not_of("0123456789abcdef")==16)w.files.insert(line);}
    return w;}
void removeWritten(const fs::path &folder,const Written &w){
    std::error_code e;for(const auto &f:w.files){fs::remove(folder/f,e);fs::remove(folder/(f+".tmp"),e);}
    fs::remove(folder/kList,e);fs::remove(folder,e);   // the folder only when nothing else is in it
}

int convert(const std::string &zip,const fs::path &folder,const fs::path &imagesFolder,unsigned threads){
    Images found;
    try{found=images(zip);}catch(const std::exception &e){throw Stop{"zip",e.what()};}
    if(found.empty())throw Stop{"pack","the zip holds no PCSX2 texture replacement (.dds)"};
    // Our textures: every conversion the manifest names.
    const auto manifest=imagesFolder.parent_path()/"textures.manifest",textures=imagesFolder.parent_path().parent_path()/"vp2_textures";
    std::set<std::string> names;{std::ifstream in(manifest);for(std::string line;std::getline(in,line);){std::istringstream row(line);std::string a,b,c;
            if(row>>a>>b>>c && c.starts_with("c_"))names.insert(c);}}
    if(names.empty())throw Stop{"game","the game's converted textures are missing: "+manifest.string()};
    const AssetPack store(textures);
    std::error_code error;fs::create_directories(folder,error);if(!fs::is_directory(folder,error))throw Stop{"write","the folder cannot be made: "+folder.string()};
    const std::string pack=fs::path(zip).filename().string()+" "+std::to_string(fs::file_size(fs::path(zip),error));
    auto before=readList(folder);if(before.pack!=pack){removeWritten(folder,before);before={};fs::create_directories(folder,error);}
    std::ofstream list(folder/kList,before.pack.empty()?std::ios::trunc:std::ios::app);if(before.pack.empty())list<<"pack "<<pack<<"\n";list.flush();
    if(!list)throw Stop{"write","the folder cannot be written: "+folder.string()};

    const std::vector<std::string> jobs(names.begin(),names.end());
    std::printf("TEXTURES %zu\n",jobs.size());std::fflush(stdout);
    std::mutex lock;std::set<uint64_t> taken;std::map<std::string,size_t> refused;size_t written=0,kept=0,matched=0,done=0;
    std::atomic<size_t> next{0};std::atomic<bool> stop{false};std::optional<Stop> failure;
    const auto one=[&](const std::string &name,std::ifstream &in){
        const auto raw=store.read(name);if(!raw || raw->size()<12)return;
        const uint32_t w=rd32(raw->data()),h=rd32(raw->data()+4),format=rd32(raw->data()+8);
        if(!w || !h || (w&(w-1)) || (h&(h-1)) || w<8 || h<8 || w>1024 || h>1024)return;
        const size_t n=size_t(w)*h*(format==0?4:1);if(raw->size()<12+n+(format==0?0:1024))return;
        const uint8_t *texels=raw->data()+12;std::array<uint32_t,256> palette{};if(format)std::memcpy(palette.data(),texels+n,1024);
        const auto blocks=memoryBlocks(format,w,h,texels);const uint64_t textureHash=xxh3(blocks.data(),blocks.size());
        for(unsigned part=0;part<(format==0x14?16u:1u);++part){
            std::optional<uint64_t> paletteHash;const auto *colours=reinterpret_cast<const uint8_t *>(palette.data());
            if(format==0x14)paletteHash=xxh3(colours+64*part,64);else if(format)paletteHash=xxh3(colours,1024);
            const auto entry=found.find({textureHash,paletteHash});if(entry==found.end())continue;
            std::vector<uint32_t> picture(size_t(w)*h);
            if(!format)std::memcpy(picture.data(),texels,n);
            else for(size_t i=0;i<picture.size();++i)picture[i]=palette[(format==0x14?part*16+(texels[i]&15):texels[i])&255];
            const uint32_t size[2]={w,h};const uint64_t identity=bozo::hash::xxh64(picture.data(),picture.size()*4,bozo::hash::xxh64(size,8,0));
            char file[32];std::snprintf(file,sizeof(file),"%016llx.png",static_cast<unsigned long long>(identity));
            const auto path=folder/file;std::error_code e;const bool there=fs::exists(path,e);
            {std::lock_guard guard(lock);++matched;if(!taken.insert(identity).second)continue;
                if(there){++kept;continue;}}   // written by the run before, or the player's own
            const auto refuse=[&](const std::string &why){std::lock_guard guard(lock);++refused[why];};
            const ZipEntry &z=entry->second;std::vector<uint8_t> dds;
            try{
                uint8_t head[30];in.clear();in.seekg(std::streamoff(z.header));
                if(z.size>(64u<<20) || !in.read(reinterpret_cast<char *>(head),30) || rd32(head)!=0x04034b50)throw std::runtime_error("the zip is damaged");
                in.seekg(rd16(head+26)+rd16(head+28),std::ios::cur);std::vector<uint8_t> packed(z.packed);
                if(z.packed>(128u<<20) || !in.read(reinterpret_cast<char *>(packed.data()),std::streamsize(packed.size())))throw std::runtime_error("the zip is damaged");
                if(z.method==0)dds=std::move(packed);else if(z.method==8)dds=inflate(packed.data(),packed.size(),z.size);
                else throw std::runtime_error("a compression this does not read");
            }catch(const std::exception &x){refuse(x.what());continue;}
            uint32_t W=0,H=0;std::vector<uint32_t> image;if(const auto why=decodeDds(dds,W,H,image);!why.empty()){refuse(why);continue;}
            const uint32_t f=W/w;if((f!=1 && f!=2 && f!=4 && f!=8) || W!=w*f || H!=h*f){refuse("size");continue;}
            // Shrunk back, its colours must be ours: a pack made for another disc, or a wrong match, is refused.
            double sum=0;size_t seen=0;
            for(uint32_t y=0;y<h;++y)for(uint32_t x=0;x<w;++x){const uint32_t ours=picture[size_t(y)*w+x];if(!(ours>>24))continue;++seen;
                for(unsigned k=0;k<24;k+=8){uint32_t total=0;for(uint32_t v=0;v<f;++v)for(uint32_t u=0;u<f;++u)total+=image[size_t(y*f+v)*W+x*f+u]>>k&255;
                    sum+=std::abs(double(total)/(f*f)-double(ours>>k&255));}}
            if(seen && sum/(3.0*double(seen))>kMaxColourDifference){refuse("colours");continue;}
            for(auto &v:image)v=(v&0xffffffu)|std::min<uint32_t>(v>>24,0x80u)<<24;   // alpha stays in the game's scale
            {std::lock_guard guard(lock);list<<file<<"\n";list.flush();}
            const auto temporary=folder/(std::string(file)+".tmp");
            const auto png=encodePng(image,W,H);bool ok=false;
            {std::ofstream o(temporary,std::ios::binary);o.write(reinterpret_cast<const char *>(png.data()),std::streamsize(png.size()));o.close();ok=bool(o);}
            if(ok)fs::rename(temporary,path,e);
            if(!ok || e || !list){fs::remove(temporary,e);throw Stop{"write","a texture could not be written (is the disk full?): "+path.string()};}
            std::lock_guard guard(lock);++written;
        }
    };
    const auto worker=[&]{
        bozo::render::lowerWorkerPriority();std::ifstream in(fs::path(zip),std::ios::binary);
        try{for(size_t i;!stop && (i=next++)<jobs.size();){one(jobs[i],in);std::lock_guard guard(lock);++done;
                std::printf("PROGRESS %zu %zu\n",done,jobs.size());std::fflush(stdout);}}
        catch(const Stop &s){std::lock_guard guard(lock);if(!failure)failure=s;stop=true;}
        catch(const std::exception &s){std::lock_guard guard(lock);if(!failure)failure=Stop{"write",s.what()};stop=true;}
    };
    std::vector<std::thread> workers;for(unsigned i=0;i<threads;++i)workers.emplace_back(worker);for(auto &t:workers)t.join();
    if(failure)throw *failure;
    size_t no=0;for(const auto &[why,n]:refused){no+=n;std::printf("REFUSED %zu %s\n",n,why.c_str());}
    if(!written && !kept){list.close();removeWritten(folder,readList(folder));
        throw Stop{"match",matched?"none of the pack's images could be used":"none of the pack's images is a texture of this game's USA disc"};}
    if(!before.complete)list<<"complete\n";list.flush();
    std::printf("RESULT %zu %zu\n",written+kept,no);std::fflush(stdout);
    return 0;
}
}

std::optional<int> texturePackCommand(int argc,char **argv,const std::string &imagesFolder){
    std::string zip,out,removeFrom;unsigned threads=std::clamp(std::thread::hardware_concurrency()/2,1u,6u);
    for(int i=1;i+1<argc;++i){const std::string a=argv[i];
        if(a=="--convert-textures")zip=argv[++i];else if(a=="--textures-out")out=argv[++i];
        else if(a=="--remove-textures")removeFrom=argv[++i];else if(a=="--texture-jobs")threads=std::clamp(std::atoi(argv[++i]),1,32);}
    if(zip.empty() && removeFrom.empty())return std::nullopt;
    try{
        if(!removeFrom.empty()){const auto w=readList(removeFrom);removeWritten(removeFrom,w);std::printf("RESULT %zu 0\n",w.files.size());std::fflush(stdout);return 0;}
        if(out.empty())throw Stop{"write","--textures-out <folder> is missing"};
        return convert(zip,out,imagesFolder,threads);
    }catch(const Stop &s){std::printf("ERROR %s %s\n",s.code.c_str(),s.text.c_str());}
    catch(const std::exception &e){std::printf("ERROR write %s\n",e.what());}
    std::fflush(stdout);return 1;
}
}
