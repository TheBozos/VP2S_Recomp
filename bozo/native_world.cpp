// The port-owned world state: see native_world.h.
#include "native_world.h"

#include "bozo/hash.h"

#include <stdexcept>

namespace vp2s::world {
namespace {
std::vector<Part> &parts(){static std::vector<Part> v;return v;}
void walk(bozo::state::Archive &a,Runtime *rt){
    for(auto &p:parts()){
        if(a.loading() && !a.nextIs(p.name.c_str())){if(p.absent)p.absent(rt);continue;}   // an older state: no such part
        a.begin(p.name.c_str());p.serialize(a);a.end();}
}
}

void add(Part part){
    for(const auto &p:parts())if(p.name==part.name)throw std::invalid_argument("world part "+part.name+" added twice");
    parts().push_back(std::move(part));
}

bozo::state::Section section(Runtime *rt){
    bozo::state::Section s;s.name=kSection;
    s.serialize=[rt](bozo::state::Archive &a){walk(a,rt);};
    // A state from before the world section: every part from where that state kept it.
    s.absent=[rt]{for(auto &p:parts())if(p.absent)p.absent(rt);};
    return s;
}

std::vector<uint8_t> bytes(){
    bozo::state::Archive a;a.begin(kSection);walk(a,nullptr);a.end();
    return a.data();
}
uint64_t hash(){const auto b=bytes();return bozo::hash::xxh64(b.data(),b.size(),0);}

}
