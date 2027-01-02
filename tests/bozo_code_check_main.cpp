// The code checks' CRC loops (bozo/native_code_check.cpp): the native heads plus the loop's own byte step, run as the
// game's loop runs them (a byte, the count, the yield at 0x12001, the end test), give the bit-at-a-time result and
// the same yields; other code at the addresses is left alone.
#include "native_code_check.h"
#include "bozo/ee/dispatcher.h"
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>
namespace {
void check(bool ok,const std::string &what){if(!ok)throw std::runtime_error("code check assertion failed: "+what);}
struct Host:bozo::ee::Host{
    void libraryCall(bozo::ee::Dispatcher &,R5900Context *,uint32_t)override{throw std::runtime_error("library");}
    void vu0Microprogram(bozo::ee::Dispatcher &,R5900Context *,uint32_t)override{throw std::runtime_error("VU");}
    void ioRead(bozo::ee::Dispatcher &,R5900Context *,uint32_t,uint32_t,uint64_t[2])override{throw std::runtime_error("device");}
    void ioWrite(bozo::ee::Dispatcher &,R5900Context *,uint32_t,uint32_t,const uint64_t[2])override{throw std::runtime_error("device");}
    void fault(bozo::ee::Dispatcher &,R5900Context *,const std::string &s)override{throw std::runtime_error(s);}
};
void put(Runtime &rt,uint32_t at,uint32_t v){std::memcpy(rt.memory.hostPointer(at,4),&v,4);}
struct Regs{int state,index,pointer,counter,end,poly;uint32_t bias;};
// The loop at pc over count bytes at data; returns the CRC state and the yields made.
std::pair<uint32_t,unsigned> run(Runtime &rt,uint32_t pc,const Regs &r,uint32_t data,int32_t count,uint32_t poly,bool native){
    R5900Context c{};c.r[29].sd[0]=0x1f0000;
    if(r.poly>=0)c.r[r.poly].sd[0]=int32_t(poly);else put(rt,0x1f0000+uint32_t(-r.poly),poly);
    c.r[r.state].sd[0]=-1;c.r[r.index].sd[0]=0;c.r[r.pointer].sd[0]=int32_t(data+r.bias);c.r[r.counter].sd[0]=0;c.r[r.end].sd[0]=count;
    unsigned yields=0;
    while(int32_t(c.r[r.index].uw[0])<count){
        if(native)check(vp2s::nativeCodeCheckInstruction(&c,&rt,pc)==false,"the head is observed");
        const uint8_t byte=*rt.memory.hostPointer(c.r[r.pointer].uw[0]-r.bias,1);
        c.r[r.state].sd[0]=int32_t(vp2s::codeCheckCrcBits(c.r[r.state].uw[0],poly,&byte,1));
        c.r[r.counter].sd[0]=int32_t(c.r[r.counter].uw[0]+1);
        if(int32_t(c.r[r.counter].uw[0])>=0x12001){++yields;c.r[r.counter].sd[0]=0;}
        c.r[r.index].sd[0]=int32_t(c.r[r.index].uw[0]+1);c.r[r.pointer].sd[0]=int32_t(c.r[r.pointer].uw[0]+1);
    }
    return {c.r[r.state].uw[0],yields};
}
}
int main(){try{
    Host host;bozo::ee::Dispatcher d(host);auto &rt=d.runtime();
    constexpr uint32_t data=0x200000;constexpr int32_t count=0x31234;   // two yields and a tail
    std::vector<uint8_t> bytes(count);uint32_t x=0x12345678;for(auto &b:bytes){x=x*1103515245u+12345u;b=uint8_t(x>>16);}
    std::memcpy(rt.memory.hostPointer(data,count),bytes.data(),count);
    put(rt,0x4319a0,0x3c01ffaa);put(rt,0x431b58,0x3c01ffaa);put(rt,0x3ad560,0x3c01fe9f);
    const Regs a{20,18,19,6,30,-0xb0,0x55b300},a2{20,18,19,6,30,-0xa0,0x55b300},b{22,18,21,2,20,19,0x160fa40};
    for(const auto &[pc,r,poly]:{std::tuple{0x4319a0u,a,0x04c11db7u},std::tuple{0x431b58u,a2,0x1edc6f41u},std::tuple{0x3ad560u,b,0x814141abu}}){
        const auto slow=run(rt,pc,r,data,count,poly,false),fast=run(rt,pc,r,data,count,poly,true);
        check(slow.first==vp2s::codeCheckCrcBits(0xffffffffu,poly,bytes.data(),bytes.size()),"the reference loop is the CRC");
        check(fast.first==slow.first,"native CRC at "+std::to_string(pc));
        check(fast.second==slow.second && slow.second==2,"the same yields at "+std::to_string(pc));
        // One byte, and two: nothing to take before the compiled byte, then one.
        check(run(rt,pc,r,data,1,poly,true).first==vp2s::codeCheckCrcBits(0xffffffffu,poly,bytes.data(),1),"one byte");
        check(run(rt,pc,r,data,2,poly,true).first==vp2s::codeCheckCrcBits(0xffffffffu,poly,bytes.data(),2),"two bytes");
    }
    R5900Context c{};check(!vp2s::nativeCodeCheckInstruction(&c,&rt,0x431b5c).has_value(),"other addresses not claimed");
    put(rt,0x431b58,0);c.r[30].sd[0]=100;c.r[19].sd[0]=int32_t(data+0x55b300);
    check(vp2s::nativeCodeCheckInstruction(&c,&rt,0x431b58)==false && c.r[18].uw[0]==0,"another overlay's code untouched");
    // The disc check's countdown: each field loop's load clears it; other code at the address leaves it.
    for(const auto &[pc,word,base]:{std::tuple{0x383fe8u,0x8c620000u,3},std::tuple{0x3d935cu,0x8c620000u,3},std::tuple{0x427e40u,0x8c830000u,4}}){
        constexpr uint32_t count_=0x310000;uint32_t left=0;R5900Context k{};k.r[base].sd[0]=int32_t(count_);
        put(rt,pc,0);put(rt,count_,300);
        check(vp2s::nativeCodeCheckInstruction(&k,&rt,pc)==false,"the countdown's load is observed");
        std::memcpy(&left,rt.memory.hostPointer(count_,4),4);check(left==300,"another overlay's word left alone");
        put(rt,pc,word);
        check(vp2s::nativeCodeCheckInstruction(&k,&rt,pc)==false,"the countdown's load still runs");
        std::memcpy(&left,rt.memory.hostPointer(count_,4),4);check(left==0,"the countdown is taken off");}
    // The cheat flag (bit 1 of record +8): the checks' stores keep it clear, the readers clear it before they load.
    constexpr uint32_t record=0x300000;auto *flag=rt.memory.hostPointer(record+8,1);
    for(uint32_t pc:{0x3ad640u,0x431cb8u}){put(rt,pc,0xa0a20008);R5900Context s{};s.r[5].sd[0]=record;s.r[2].sd[0]=0x3e;*flag=0;
        check(vp2s::nativeCodeCheckInstruction(&s,&rt,pc)==true && *flag==0x3c,"the code check stores without the cheat flag");
        put(rt,pc,0);*flag=0;check(vp2s::nativeCodeCheckInstruction(&s,&rt,pc)==false && *flag==0,"another overlay's store untouched");}
    put(rt,0x3c019c,0x90630008);put(rt,0x3d2644,0x90a20008);
    {R5900Context s{};s.r[3].sd[0]=record;*flag=0x3f;check(vp2s::nativeCodeCheckInstruction(&s,&rt,0x3c019c)==false && *flag==0x3d,"reader 3c019c sees the flag cleared");}
    {R5900Context s{};s.r[5].sd[0]=record;*flag=0x02;check(vp2s::nativeCodeCheckInstruction(&s,&rt,0x3d2644)==false && *flag==0,"reader 3d2644 sees the flag cleared");}
    // The over-level stall (issue #22): whatever the draw, it reads as one past the stall's limit (0x3701).
    put(rt,0x397c84,0x3042ffff);for(uint32_t draw:{0u,0x3700u,0x12340001u,0xffffffffu}){R5900Context s{};s.r[2].sd[0]=int32_t(draw);
        check(vp2s::nativeCodeCheckInstruction(&s,&rt,0x397c84)==true && s.r[2].ud[0]==0xffffu,"the over-level draw never stalls");}
    put(rt,0x397c84,0);{R5900Context s{};s.r[2].ud[0]=5;check(vp2s::nativeCodeCheckInstruction(&s,&rt,0x397c84)==false && s.r[2].ud[0]==5,"another overlay's draw untouched");}
}catch(const std::exception &e){std::fprintf(stderr,"%s\n",e.what());return 1;}
    std::puts("code check: native CRC loops match the bit-at-a-time loops, same yields");return 0;
}
