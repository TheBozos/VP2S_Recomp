#include "native_mesh_convert.h"
#include <algorithm>
#include <array>
#include <cstring>
// Port of tools/vp2_meshes.py (VPM5 records) and tools/vp2_bozo_meshes.py (VPM5 -> VPN3), fused: the same bytes as
// the offline packs (checked on the USA title model). Only file data is read: the mesh packets' unpack codes say
// where each value lands in a 1024-quadword table, as the offline tool reads them.
namespace vp2s {
namespace {
constexpr uint32_t kNone=0xffffffffu;
template<class T>bool get(const uint8_t *d,size_t size,size_t at,T &v){if(at+sizeof(T)>size)return false;std::memcpy(&v,d+at,sizeof(T));return true;}
struct Table{
    std::array<std::array<uint32_t,4>,1024> mem{},sources{};
    uint32_t cl=1,wl=1,mask=0;std::array<uint32_t,4> row{};
    Table(){for(auto &s:sources)s.fill(kNone);}
    int32_t i(int64_t qw,int lane)const{return int32_t(mem[size_t(((qw%1024)+1024)%1024)][lane]);}
    uint32_t u(int64_t qw,int lane)const{return mem[size_t(((qw%1024)+1024)%1024)][lane];}
    float f(int64_t qw,int lane)const{float v;const uint32_t w=u(qw,lane);std::memcpy(&v,&w,4);return v;}
    void setf(int64_t qw,int lane,float v){uint32_t w;std::memcpy(&w,&v,4);mem[size_t(((qw%1024)+1024)%1024)][lane]=w;}
};
// The packet's unpack codes into the table (vp2_meshes.py unpack). False on a code it does not know.
bool unpack(Table &vu,const uint8_t *d,size_t size,size_t at,size_t end){
    size_t p=at;
    while(p+4<=end){
        uint32_t w;if(!get(d,size,p,w))return false;
        const uint32_t cmd=(w>>24)&0x7f,num=(w>>16)&0xff,imm=w&0xffff;p+=4;
        if((cmd&0x60)==0x60){
            const uint32_t vn=(cmd>>2)&3,vl=cmd&3,n=num?num:256,comps=vn+1;
            const bool isUnsigned=(imm>>14)&1,masked=(cmd>>4)&1;const uint32_t addr=imm&0x3ff;
            const size_t nbytes=vl==3?2*size_t(n):size_t(comps)*(32>>vl)/8*n;
            for(uint32_t k=0;k<n;++k){
                const uint32_t qw=(addr+(k/vu.wl)*vu.cl+k%vu.wl)%1024;
                std::array<uint32_t,4> values{},sources{kNone,kNone,kNone,kNone};
                if(vl==3){uint16_t v;if(!get(d,size,p+2*k,v))return false;
                    values={uint32_t(v&0x1f)<<3,uint32_t((v>>5)&0x1f)<<3,uint32_t((v>>10)&0x1f)<<3,uint32_t((v>>15)&1)<<7};}
                else{
                    const uint32_t bits=32>>vl;
                    for(uint32_t c=0;c<comps;++c){
                        const size_t from=p+(size_t(k)*comps+c)*bits/8;uint32_t raw=0;
                        if(bits==32){if(!get(d,size,from,raw))return false;}
                        else if(bits==16){uint16_t h;if(!get(d,size,from,h))return false;raw=h;if(!isUnsigned && (raw>>15))raw|=0xffff0000u;}
                        else{uint8_t b;if(!get(d,size,from,b))return false;raw=b;if(!isUnsigned && (raw>>7))raw|=0xffffff00u;}
                        values[c]=raw;
                        if(bits==32)sources[c]=uint32_t(from-at);}
                    if(comps==1){values.fill(values[0]);sources.fill(sources[0]);}
                    else for(uint32_t c=comps;c<4;++c){values[c]=vu.mem[qw][c];sources[c]=vu.sources[qw][c];}
                }
                for(int c=0;c<4;++c){
                    if(masked){const uint32_t m=(vu.mask>>(2*c+8*std::min<uint32_t>(k%vu.wl,3)))&3;
                        if(m==1){vu.mem[qw][c]=vu.row[c];vu.sources[qw][c]=kNone;continue;}
                        if(m==2 || m==3)continue;}
                    vu.mem[qw][c]=values[c];vu.sources[qw][c]=sources[c];}
            }
            p+=(nbytes+3)/4*4;continue;
        }
        if(cmd==0x01){vu.cl=imm&0xff;vu.wl=(imm>>8)&0xff;if(!vu.wl)vu.wl=1;}
        else if(cmd==0x20){if(!get(d,size,p,vu.mask))return false;p+=4;}
        else if(cmd==0x30){for(int c=0;c<4;++c)if(!get(d,size,p+4*c,vu.row[c]))return false;p+=16;}
        else if(cmd==0x31)p+=16;
        else if(!(cmd==0x00 || cmd==0x02 || cmd==0x03 || cmd==0x04 || cmd==0x05 || cmd==0x06 || cmd==0x07 || cmd==0x10 || cmd==0x11 || cmd==0x13))return false;
    }
    return true;
}
uint32_t sourceRow(const Table &vu,int64_t row){
    const auto &s=vu.sources[size_t(((row%1024)+1024)%1024)];
    return s[0]!=kNone && s[1]==s[0]+4 && s[2]==s[0]+8?s[0]:kNone;
}
struct Out{std::vector<uint8_t> b;template<class T>void put(T v){const auto at=b.size();b.resize(at+sizeof(T));std::memcpy(b.data()+at,&v,sizeof(T));}};
// One mesh (vp2_meshes.py convert, then vp2_bozo_meshes.py's record). False when the offline tool rejects it.
bool mesh(Out &out,const uint8_t *d,size_t size,size_t at,uint32_t bytes){
    Table vu;if(!unpack(vu,d,size,at,at+bytes))return false;
    const int64_t top=0,vertices=top+vu.i(top,1),lengths=top+vu.i(top,3);
    const int32_t strips=vu.i(top,2),count=vu.i(top+2,1),flags=vu.i(top+2,0),group=vu.i(top+6,1);
    if(!(0<count && count<1024 && 0<strips && strips<1024))return false;
    std::array<int32_t,4> routines{},bases{};for(int r=0;r<4;++r){routines[r]=vu.i(top+5,r);bases[r]=vu.i(top+4,r);}
    for(const int32_t r:routines){
        if(r==8){for(int32_t k=0;k<count;++k){const int64_t v=vertices+4*k;
            for(int c=0;c<3;++c){vu.setf(v,c,float(vu.i(v,c)/4096.0));vu.setf(v+3,c,float(vu.i(v+3,c)/16.0));}}}
        else if(r==6){for(int32_t k=0;k<count;++k){const int64_t v=vertices+4*k;for(int c=0;c<3;++c)vu.setf(v,c,float(vu.i(v,c)/4096.0));}}
        else{static constexpr int32_t kept[]={0,12,14,16,18,22,24,28,32,34,38,42,46,50,52,54,2,4,20,26,36,40,44,48};
            if(std::find(std::begin(kept),std::end(kept),r)==std::end(kept))return false;}
    }
    const bool has=flags&1;
    auto uses=[&](int32_t r){return std::find(routines.begin(),routines.end(),r)!=routines.end();};
    auto base=[&](int32_t r){return top+bases[size_t(std::find(routines.begin(),routines.end(),r)-routines.begin())];};
    std::array<uint32_t,11> semantics{};
    if(has){
        const uint32_t alpha=vu.u(8,0),mode=vu.u(8,1),tex=vu.u(9,1),prim=(vu.u(13,1)>>15)&0x7ff,cull=vu.u(15,0);
        semantics={uint32_t(bool(prim&64)),uint32_t(bool(prim&16)),uint32_t(bool(tex&4)),(tex>>3)&3,mode,uint32_t(cull==0),uint32_t(bool(prim&32)),
                   alpha&3,(alpha>>2)&3,(alpha>>4)&3,(alpha>>6)&3};
    }
    out.put(uint32_t(at));out.put(uint32_t(count));out.put(uint32_t(strips));out.put(uint32_t(group));
    for(const auto r:routines)out.put(r);
    out.put(uint32_t(has));for(const auto s:semantics)out.put(s);
    uint32_t sum=0;
    for(int32_t s=0;s<strips;++s){const uint16_t n=uint16_t(vu.i(lengths+s,0)&0xffff);out.put(n);sum+=n;}
    if(sum!=uint32_t(count))return false;   // vp2_bozo_meshes.py: 'strip vertices differ'
    for(int32_t k=0;k<count;++k){const int64_t v=vertices+4*k;
        for(int c=0;c<3;++c)out.put(vu.f(v+3,c));out.put(float(vu.i(v+3,3)));
        for(int c=0;c<3;++c)out.put(vu.f(v,c));
        for(int c=0;c<2;++c)out.put(float(vu.i(v+1,c)/4096.0));
        for(int c=0;c<4;++c)out.put(uint8_t(std::clamp(vu.i(v+2,c),0,255)));}
    if(uses(4)){const auto b=base(4);for(int32_t k=0;k<count;++k){out.put(vu.i(b+k,0));out.put(vu.f(b+k,1));out.put(vu.i(b+k,2));out.put(vu.f(b+k,3));}}
    if(uses(26)){const auto b=base(26);out.put(vu.f(b,0));out.put(vu.i(b,1));out.put(vu.f(b,3));}
    if(uses(40)){const auto b=base(40);out.put(vu.f(b,0));out.put(vu.f(b,1));out.put(vu.f(b,2));out.put(vu.f(b+1,0));out.put(vu.f(b+1,1));}
    if(uses(48))out.put(vu.i(base(48),0));
    if(uses(50))out.put(vu.i(base(50),0));
    for(const int32_t r:{12,14})if(uses(r)){const auto b=base(r);for(int j=0;j<2;++j)for(int c=0;c<4;++c)out.put(vu.u(b+j,c));}
    if(uses(18)){const auto b=base(18);for(int32_t k=0;k<count;++k){out.put(vu.i(b+k,0));out.put(vu.i(b+k,1));}}
    if(uses(28)){const auto b=base(28);out.put(vu.f(b,0));out.put(vu.i(b,1));out.put(vu.f(b,3));}
    out.put(uint32_t(bytes));
    for(int32_t k=0;k<count;++k){const int64_t v=vertices+4*k;
        const uint32_t a=sourceRow(vu,v),b=sourceRow(vu,v+3);
        if((a!=kNone && a+12>bytes) || (b!=kNone && b+12>bytes))return false;   // 'vertex source outside mesh'
        out.put(a);out.put(b);}
    return true;
}
}
std::optional<std::vector<uint8_t>> convertMeshPack(const uint8_t *d,size_t size){
    Out out;out.put(uint32_t(0x334e5056));out.put(uint32_t(0));uint32_t count=0;
    const auto find=[&](size_t from)->size_t{for(size_t i=from;i+4<=size;++i)if(!std::memcmp(d+i,"FPS",4))return i;return size;};
    for(size_t found=find(0);found<size;found=find(found+4)){
        const size_t model=found+0x10;if(model+0x60>size)break;
        uint32_t n;get(d,size,model+0x34,n);size_t at=model+0x60;
        for(uint32_t m=0;m<std::min<uint32_t>(n,4096);++m){
            uint32_t w0;int16_t bytes;if(!get(d,size,at,w0) || !get(d,size,at+4,bytes))break;
            if(((w0>>24)&0x6f)!=0x6d || bytes<=0)break;
            Out one;if(mesh(one,d,size,at,uint32_t(bytes))){out.b.insert(out.b.end(),one.b.begin(),one.b.end());++count;}
            at+=size_t(bytes);
        }
    }
    if(!count)return std::nullopt;
    std::memcpy(out.b.data()+4,&count,4);return out.b;
}
}
