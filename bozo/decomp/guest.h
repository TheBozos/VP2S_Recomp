// Typed views of the game's records (decomp step 2, docs/DECOMP_PLAN.md): every record the port reads or writes gets a
// C++ view with named fields, read and written in place over the guest bytes. Nothing moves: a view is the vocabulary
// the later steps port the game's own functions against, and the place a record's layout is written down once.
//
// A view is a Runtime and a guest address. It is false when the address is not a game record address (the game's
// image and heap: 0x100000..0x2000000, the kernel area below and anything past RAM are not). Fields read 0 (and
// writes do nothing) where the memory is not there. Pointer fields give views, checked the same way.
#pragma once

#include "bozo/runtime.h"
#include "decomp/moved.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace vp2s::decomp {

constexpr uint32_t kGameLow=0x100000,kGameHigh=0x2000000;   // the game's image and heap
// A record of `size` bytes at `at` lies within the game's memory.
constexpr bool inGame(uint32_t at,uint32_t size=1){return at>=kGameLow && at<kGameHigh && size<=kGameHigh-at;}

template<class T> T load(Runtime *rt,uint32_t at){
    static_assert(std::is_trivially_copyable_v<T>);
    T v{};if(!rt || !inGame(at,sizeof(T)))return v;
    if(const uint8_t *p=moved::at(at,sizeof(T))){std::memcpy(&v,p,sizeof(T));return v;}   // a record moved out of RAM
    if(const auto *p=rt->memory.hostPointer(at,sizeof(T)))std::memcpy(&v,p,sizeof(T));
    return v;
}
template<class T> void store(Runtime *rt,uint32_t at,const T &v){
    static_assert(std::is_trivially_copyable_v<T>);
    if(!rt || !inGame(at,sizeof(T)))return;
    if(uint8_t *p=moved::at(at,sizeof(T))){std::memcpy(p,&v,sizeof(T));return;}
    if(auto *p=rt->memory.hostPointer(at,sizeof(T)))std::memcpy(p,&v,sizeof(T));
}
// A word read that says whether the memory was there (for code that must tell 0 from absent).
inline bool loadWord(Runtime *rt,uint32_t at,uint32_t &v){
    v=0;if(!rt || !inGame(at,4))return false;
    const uint8_t *p=moved::at(at,4);if(!p)p=rt->memory.hostPointer(at,4);if(!p)return false;
    std::memcpy(&v,p,4);return true;
}

struct Vec3 { float x=0,y=0,z=0; };

// The base of every view.
struct View {
    Runtime *rt=nullptr;
    uint32_t at=0;
    View()=default;
    View(Runtime *r,uint32_t a):rt(r),at(a){}
    explicit operator bool()const{return rt && inGame(at);}
    template<class T> T get(uint32_t offset)const{return load<T>(rt,at+offset);}
    template<class T> void set(uint32_t offset,const T &v)const{store<T>(rt,at+offset,v);}
    uint32_t word(uint32_t offset)const{return get<uint32_t>(offset);}
    // A pointer field as a view of type V (false when it does not point into the game's memory).
    template<class V> V follow(uint32_t offset)const{const uint32_t p=word(offset);return V(rt,inGame(p)?p:0);}
    Vec3 vec3(uint32_t offset)const{return get<Vec3>(offset);}
    // A row-major 4x4 matrix (every game matrix: p' = M p, translation in m[3], m[7], m[11]).
    std::array<float,16> matrix(uint32_t offset)const{return get<std::array<float,16>>(offset);}
    // The record's class word (+0: the vtable / class of game objects).
    uint32_t classWord()const{return word(0);}
};

// A global holding a pointer: its target as a view.
template<class V> V globalPointer(Runtime *rt,uint32_t global){const uint32_t p=load<uint32_t>(rt,global);return V(rt,inGame(p)?p:0);}

}
