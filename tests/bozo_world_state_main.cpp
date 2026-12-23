// The world section (bozo/native_world.h): parts saved and loaded in order, an older state (no world section, or a
// world without a later part) loads with each missing part's `absent`, the co-op part is registered and starts empty.
#include "native_world.h"
#include "native_coop.h"

#include <cstdio>
#include <cstring>

namespace {
int failures=0;
void check(bool v,const char *what){if(!v){std::fprintf(stderr,"FAIL: %s\n",what);++failures;}}
struct Probe { uint32_t a=0; float b=0; };
Probe probe;
bool probeAbsent=false;
}

int main(){
    using namespace vp2s;
    try{
        coop::addWorldPart();coop::addWorldPart();   // once, however often asked
        world::add({"test-probe",[](bozo::state::Archive &a){bozo::state::pod(a,probe);},[](Runtime *){probeAbsent=true;probe={7,0};}});

        // The co-op part is there (the ghosts and the camp opener, once in guest RAM at 0x84000 / 0x84080): 0x74 bytes,
        // all zero outside a session.
        const auto empty=world::bytes();
        const char coop[]="coop";
        bool found=false;
        for(size_t i=0;i+sizeof coop<=empty.size();++i)if(std::memcmp(empty.data()+i,coop,4)==0){found=true;break;}
        check(found,"the co-op part is registered");

        // Round trip through a state: the same bytes, the same fields.
        probe={0x1234,2.5f};
        bozo::state::Archive w;auto section=world::section(nullptr);
        bozo::state::serializeSection(w,section);
        const auto saved=w.data();
        bozo::state::Archive none;
        auto first=world::memorySection(nullptr);bozo::state::serializeSection(none,first);
        auto all=saved;all.insert(all.end(),none.data().begin(),none.data().end());
        check(all==world::bytes(),"a state's two world sections are world::bytes()");
        probe={};
        {bozo::state::Archive r(saved);bozo::state::serializeSection(r,section);check(r.atEnd(),"read to the end");}
        check(probe.a==0x1234 && probe.b==2.5f && !probeAbsent,"the part is read back");
        const auto h=world::hash();
        probe.a=0x1235;
        check(world::hash()!=h,"the hash follows the world's fields");

        // A state written before the world section: the section is absent, every part's absent runs.
        probe={};probeAbsent=false;
        {bozo::state::Archive r(std::vector<uint8_t>{});bozo::state::serializeSection(r,section);}
        check(probeAbsent && probe.a==7,"an older state: the part's absent runs");

        // A world written before a part existed: the parts it has are read, the later one is absent.
        bozo::state::Archive old;old.begin(world::kSection);old.end();
        probe={};probeAbsent=false;
        {bozo::state::Archive r(old.data());bozo::state::serializeSection(r,section);check(r.atEnd(),"an older world is read to its end");}
        check(probeAbsent,"an older world: a later part's absent runs");
    }catch(const std::exception &e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}
    if(failures)return 1;
    std::printf("world tests passed\n");
    return 0;
}
