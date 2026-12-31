// The language the cleaned routines are written in (tools/vp2_decomp_clean.py): plain C++ functions of their arguments,
// over the game's memory and the EE's arithmetic. No register file: a cleaned routine is a function other C++ can call.
//
//     U8[a0 + 0x26]          a byte of the game's memory, read or assigned (I8 U8 I16 U16 I32 U32 I64 F32 Q128)
//     f32                    the EE's float: its sums, products and comparisons, which are not IEEE's (no infinity, no
//                            NaN, truncated), written with the usual operators
//
// Signed arithmetic wraps (these files are built with -fwrapv), as the EE's does.
#pragma once

#include "decomp/routine.h"

#include "bozo/ops_fpu.h"
#include "bozo/ops_mmi.h"
#include "bozo/ops_vu0.h"

#include <initializer_list>
#include <tuple>
#include <type_traits>
#include <utility>

namespace vp2s::decomp {

// A cleaned routine, bound to its draft by address and guard words (install.cpp runs it in the draft's place).
struct CleanRoutine {
    uint32_t address,guardAt,guard,guard2At,guard2;
    // The temporaries the original writes: bit n register n; bit 0 HI, LO, bit 26 the FPU's accumulator, bit 27 its C
    // flag; and the float registers. The game's compiler keeps values in the others over a call, so they must hold.
    uint32_t wrote,wroteFloats;
    uint32_t frame;            // the stack bytes under sp the original writes (its saved registers): not written here
    char result;               // 'v' nothing, 'i' v0, 'f' f0
    void (*run)(const Call &call);
    CleanRoutine *next;
};
struct AddClean { explicit AddClean(CleanRoutine &routine); };
const CleanRoutine *findClean(const Routine &draft);
// The registers whose value the original leaves changed and a cleaned routine does not (`wrote`), and its dead stack frame, set to fixed values:
// two runs, one with the original and one with the cleaned routine, then stay equal (VP2S_DECOMP_SCRUB=1).
void scrub(const CleanRoutine &clean,const Call &call);
bool scrubbing();
bool cleanAnyway(const CleanRoutine &);
// VP2S_DECOMP_PROVE=<rounds>: every cleaned routine against its draft on random registers and memory; exits the
// program, 1 when one differs. `drafts`: every bound routine.
void prove(Routine *drafts);
// A draft run in the place of its cleaned form, for the reference of a comparison: it takes no EE time and is not stopped
// inside, but what it calls and is still a draft does and may be, as below the cleaned one.
void runFree(const Routine &draft,const Call &call);
// Around a call such a draft makes (moved::GuestCallScope, runDirect): the callee's own time, unless it is cleaned too.
struct Timed {Timed *outer;const void *key;void *free;};
bool beginTimed(const R5900Context *ctx,Runtime *rt,uint32_t target,const void *key);
void endTimed(const void *key);
// Whether the routine now at the address has a cleaned form (install.cpp).
bool isPlain(Runtime *rt,uint32_t address);
const char *symbolAt(Runtime *rt,uint32_t address);           // of the routine that is loaded there, "-" for none
// Sets the engine up to keep host stacks.
void installClean(Runtime &rt);
// While proving: a draft's direct call, run on the callee's draft. False otherwise.
bool proveCall(uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t target);

namespace clean {

using i8=int8_t;using u8=uint8_t;using i16=int16_t;using u16=uint16_t;
using i32=int32_t;using u32=uint32_t;using i64=int64_t;using u64=uint64_t;
struct f32;
struct q128 {          // 128 bits; as a vector four floats x y z w
    uint64_t half[2]={0,0};
    f32 x()const;f32 y()const;f32 z()const;f32 w()const;
    q128 &operator=(i64 low){half[0]=u64(low);half[1]=0;return *this;}   // a path that leaves a number where the others leave a vector
};

inline const Call *g_call=nullptr;   // the call being served: memory and the FPU's division flag go through it

struct f32 {
    uint32_t bits=0;
    f32()=default;
    constexpr f32(float f):bits(__builtin_bit_cast(uint32_t,f)){}
    static constexpr f32 raw(uint32_t b){f32 f;f.bits=b;return f;}
    friend f32 operator+(f32 a,f32 b){return raw(bozo::fadd(g_call->ctx,a.bits,b.bits));}
    friend f32 operator-(f32 a,f32 b){return raw(bozo::fsub(g_call->ctx,a.bits,b.bits));}
    friend f32 operator*(f32 a,f32 b){return raw(bozo::fmul(g_call->ctx,a.bits,b.bits));}
    friend f32 operator/(f32 a,f32 b){return raw(bozo::fdiv(g_call->ctx,a.bits,b.bits));}
    friend f32 operator-(f32 a){return raw(a.bits^0x80000000u);}
    friend bool operator<(f32 a,f32 b){return bozo::ps2f::lt(a.bits,b.bits);}
    friend bool operator<=(f32 a,f32 b){return bozo::ps2f::le(a.bits,b.bits);}
    friend bool operator>(f32 a,f32 b){return b<a;}
    friend bool operator>=(f32 a,f32 b){return b<=a;}
    friend bool operator==(f32 a,f32 b){return bozo::ps2f::eq(a.bits,b.bits);}
    friend bool operator!=(f32 a,f32 b){return !(a==b);}
};
inline f32 abs(f32 a){return f32::raw(a.bits&0x7fffffffu);}
inline f32 min(f32 a,f32 b){return f32::raw(bozo::ps2f::min(a.bits,b.bits));}
inline f32 max(f32 a,f32 b){return f32::raw(bozo::ps2f::max(a.bits,b.bits));}
inline f32 sqrt(f32 a){return f32::raw(bozo::fsqrt(g_call->ctx,a.bits));}
inline f32 rsqrt(f32 a,f32 b){return f32::raw(bozo::frsqrt(g_call->ctx,a.bits,b.bits));}   // a / sqrt(b)
inline f32 madd(f32 sum,f32 a,f32 b){return f32::raw(bozo::fmadd(g_call->ctx,sum.bits,a.bits,b.bits));}   // sum + a * b
inline f32 msub(f32 sum,f32 a,f32 b){return f32::raw(bozo::fmsub(g_call->ctx,sum.bits,a.bits,b.bits));}   // sum - a * b
inline f32 toFloat(i32 n){return f32::raw(bozo::ps2f::fromInt(uint32_t(n)));}
inline i32 toInt(f32 a){return i32(bozo::ps2f::toInt(a.bits));}   // towards zero, clamped
inline i32 bitsOf(f32 a){return i32(a.bits);}
// The EE's Status register: bit 16 says whether interrupts are let in.
inline i32 statusRegister(){return i32(bozo_cop0_read(g_call->ctx,g_call->rt,12));}

// VU0's vectors. Their sums round to nearest (the FPU's truncate); a float beside a vector stands for four of it.
using Vector=Vu0Vector;
enum Lanes : u32 {X=8,Y=4,Z=2,W=1,XY=12,XZ=10,XW=9,YZ=6,YW=5,ZW=3,XYZ=14,XYW=13,XZW=11,YZW=7,XYZW=15};
inline Vector lanes(const q128 &q){return __builtin_bit_cast(Vector,q);}
inline q128 packed(const Vector &v){return __builtin_bit_cast(q128,v);}
inline f32 q128::x()const{return f32::raw(u32(half[0]));}
inline f32 q128::y()const{return f32::raw(u32(half[0]>>32));}
inline f32 q128::z()const{return f32::raw(u32(half[1]));}
inline f32 q128::w()const{return f32::raw(u32(half[1]>>32));}
// Four floats a routine works on one by one, and copies whole.
struct alignas(16) Four {
    f32 x,y,z,w;
    Four()=default;
    Four(const q128 &q):x(q.x()),y(q.y()),z(q.z()),w(q.w()){}
    template<class T> requires std::is_convertible_v<const T &,q128> Four &operator=(const T &v){return *this=Four(static_cast<q128>(v));}
    operator q128()const{return __builtin_bit_cast(q128,*this);}
};
inline q128 splat(f32 a){const uint64_t two=uint64_t(a.bits)<<32|a.bits;return {{two,two}};}
inline q128 fromRegister(i64 a){return {{u64(a),0}};}                     // a CPU register's low half: x and y
inline i64 lowHalf(const q128 &q){return i64(q.half[0]);}

// The CPU's own 128-bit instructions, by their names (bytes, half-words or words side by side).
#define VP2S_WIDE(name) inline q128 name(const q128 &a,const q128 &b){return __builtin_bit_cast(q128,bozo::mmi::name(__builtin_bit_cast(bozo::mmi::V,a),__builtin_bit_cast(bozo::mmi::V,b)));}
VP2S_WIDE(pcpyld) VP2S_WIDE(pcpyud) VP2S_WIDE(pextlw) VP2S_WIDE(pextuw) VP2S_WIDE(pextlb) VP2S_WIDE(pextlh) VP2S_WIDE(pextub) VP2S_WIDE(ppacb) VP2S_WIDE(ppach)
VP2S_WIDE(paddh) VP2S_WIDE(padduw) VP2S_WIDE(psubb) VP2S_WIDE(psubw) VP2S_WIDE(pminh) VP2S_WIDE(pmaxh) VP2S_WIDE(pcgth)
VP2S_WIDE(pand) VP2S_WIDE(por) VP2S_WIDE(pxor) VP2S_WIDE(pnor)
#undef VP2S_WIDE
inline q128 pcpyh(const q128 &a){return __builtin_bit_cast(q128,bozo::mmi::pcpyh(__builtin_bit_cast(bozo::mmi::V,a)));}
inline q128 psrlh(const q128 &a,int n){return __builtin_bit_cast(q128,bozo::mmi::psrlh(__builtin_bit_cast(bozo::mmi::V,a),n));}
inline q128 psllh(const q128 &a,int n){return __builtin_bit_cast(q128,bozo::mmi::psllh(__builtin_bit_cast(bozo::mmi::V,a),n));}
inline const q128 unitW{{0,0x3f80000000000000ull}};                       // (0, 0, 0, 1)
template<u32 mask> inline q128 with(const q128 &old,const q128 &now){Vector v=lanes(old);bozo::vu0::move(v,lanes(now),mask);return packed(v);}
inline q128 operator+(const q128 &a,const q128 &b){Vector d;bozo::vu0::add(g_call->ctx,d,lanes(a),lanes(b),XYZW);return packed(d);}
inline q128 operator-(const q128 &a,const q128 &b){Vector d;bozo::vu0::sub(g_call->ctx,d,lanes(a),lanes(b),XYZW);return packed(d);}
inline q128 operator*(const q128 &a,const q128 &b){Vector d;bozo::vu0::mul(g_call->ctx,d,lanes(a),lanes(b),XYZW);return packed(d);}
inline q128 operator+(const q128 &a,f32 b){return a+splat(b);}
inline q128 operator-(const q128 &a,f32 b){return a-splat(b);}
inline q128 operator*(const q128 &a,f32 b){return a*splat(b);}
inline q128 madd(const q128 &sum,const q128 &a,const q128 &b){Vector d;bozo::vu0::madd(g_call->ctx,d,lanes(sum),lanes(a),lanes(b),XYZW);return packed(d);}
inline q128 msub(const q128 &sum,const q128 &a,const q128 &b){Vector d;bozo::vu0::msub(g_call->ctx,d,lanes(sum),lanes(a),lanes(b),XYZW);return packed(d);}
inline q128 madd(const q128 &sum,const q128 &a,f32 b){return madd(sum,a,splat(b));}
inline q128 msub(const q128 &sum,const q128 &a,f32 b){return msub(sum,a,splat(b));}
inline q128 max(const q128 &a,const q128 &b){Vector d;bozo::vu0::max(d,lanes(a),lanes(b),XYZW);return packed(d);}
inline q128 min(const q128 &a,const q128 &b){Vector d;bozo::vu0::mini(d,lanes(a),lanes(b),XYZW);return packed(d);}
inline q128 max(const q128 &a,f32 b){return max(a,splat(b));}
inline q128 min(const q128 &a,f32 b){return min(a,splat(b));}
// a x b (x y z) in two steps: a.yzx * b.zxy, and what is left of it: first - a.yzx * b.zxy.
inline q128 crossFirst(const q128 &a,const q128 &b){Vector d{};bozo::vu0::opmula(g_call->ctx,d,lanes(a),lanes(b));return packed(d);}
inline q128 crossRest(const q128 &first,const q128 &a,const q128 &b){Vector d{};bozo::vu0::opmsub(g_call->ctx,d,lanes(first),lanes(a),lanes(b));return packed(d);}
template<int bits> inline q128 fromFixed(const q128 &a){Vector d;bozo::vu0::itof(d,lanes(a),XYZW,bits);return packed(d);}
inline q128 absolute(const q128 &a){Vector d;bozo::vu0::abs(d,lanes(a),XYZW);return packed(d);}
inline q128 turned(const q128 &a){Vector d;bozo::vu0::mr32(d,lanes(a),XYZW);return packed(d);}      // x from y, y from z, z from w, w from x
template<int bits> inline q128 toFixed(const q128 &a){Vector d;bozo::vu0::ftoi(d,lanes(a),XYZW,bits);return packed(d);}
struct Rows {q128 row[4];};
Rows inverse(const q128 &a,const q128 &b,const q128 &c,const q128 &d);     // the matrix with these rows, inverted (clean.cpp)
template<int n> inline q128 inverseRow(const q128 &a,const q128 &b,const q128 &c,const q128 &d){return inverse(a,b,c,d).row[n];}
inline f32 vdiv(f32 a,f32 b){return f32::raw(bozo::vu0::div(g_call->ctx,a.bits,b.bits));}
inline f32 vsqrt(f32 a){return f32::raw(bozo::vu0::sqrt(g_call->ctx,a.bits));}
inline f32 vrsqrt(f32 a,f32 b){return f32::raw(bozo::vu0::rsqrt(g_call->ctx,a.bits,b.bits));}      // a / sqrt(b)

// Division by a value (by zero: -1 or 1, the EE's), and the high word of a product.
inline i32 divide(i32 a,i32 b){uint64_t hi,lo;bozo::div(hi,lo,u32(a),u32(b));return i32(u32(lo));}
inline i32 remainder(i32 a,i32 b){uint64_t hi,lo;bozo::div(hi,lo,u32(a),u32(b));return i32(u32(hi));}
inline i32 divideU(u32 a,u32 b){uint64_t hi,lo;bozo::divu(hi,lo,a,b);return i32(u32(lo));}
inline i32 remainderU(u32 a,u32 b){uint64_t hi,lo;bozo::divu(hi,lo,a,b);return i32(u32(hi));}
inline i32 mulh(i32 a,i32 b){return i32((i64(a)*i64(b))>>32);}
inline i32 mulhu(u32 a,u32 b){return i32(u32((u64(a)*u64(b))>>32));}

// A place in the game's memory.
template<class T,i32 at> struct Field;
template<class T> struct Place {
    u32 at;
    explicit Place(i64 a):at(u32(a)){}
    T get()const{
        if constexpr(std::is_same_v<T,f32>)return f32::raw(g_call->load<uint32_t>(at));
        else if constexpr(std::is_same_v<T,q128>){q128 q;g_call->loadQuad(at,&q);return q;}
        else return T(g_call->load<std::make_unsigned_t<T>>(at));
    }
    void set(T v)const{
        if constexpr(std::is_same_v<T,f32>)g_call->store<uint32_t>(at,v.bits);
        else if constexpr(std::is_same_v<T,q128>)g_call->storeQuad(at,&v);
        else g_call->store<std::make_unsigned_t<T>>(at,std::make_unsigned_t<T>(v));
    }
    operator T()const{return get();}
    f32 x()const{return get().x();}         // (of a vector's place)
    const Place &operator=(T v)const{set(v);return *this;}
    const Place &operator=(const Place &o)const{set(o.get());return *this;}
    template<class U> const Place &operator=(const Place<U> &o)const{set(T(o.get()));return *this;}
    template<class U,i32 b> const Place &operator=(const Field<U,b> &o)const{set(T(o.place().get()));return *this;}
};
// (Inlined at every setting: it is no more than an address, and must cost no more than one.)
#define VP2S_FLAT [[gnu::always_inline]] inline
// A field of one of the game's records (tools/vp2_clean_records.py): the record holds its address, all its fields share it.
template<class T,i32 at> struct Field {
    i32 self;
    VP2S_FLAT Place<T> place()const{return Place<T>(self+at);}
    VP2S_FLAT operator T()const{return place().get();}
    template<class U> VP2S_FLAT Place<U> as()const{return Place<U>(self+at);}
    VP2S_FLAT Place<T> operator[](i64 n)const{return Place<T>(self+at+n*i64(sizeof(T)));}
    VP2S_FLAT Place<q128> whole()const{return Place<q128>(self+at);}
    VP2S_FLAT const Field &operator=(T v)const{place().set(v);return *this;}
    VP2S_FLAT const Field &operator=(const Field &o)const{place().set(o.place().get());return *this;}
    template<class U> VP2S_FLAT const Field &operator=(const Place<U> &o)const{place().set(T(o.get()));return *this;}
    template<class U,i32 b> VP2S_FLAT const Field &operator=(const Field<U,b> &o)const{place().set(T(o.place().get()));return *this;}
};
// One of the game's globals.
template<class T,i32 at> struct Global {
    VP2S_FLAT operator T()const{return Place<T>(at).get();}
    VP2S_FLAT const Global &operator=(T v)const{Place<T>(at).set(v);return *this;}
    template<class U> VP2S_FLAT const Global &operator=(const Place<U> &o)const{return *this=T(o.get());}
    template<class U,i32 b> VP2S_FLAT const Global &operator=(const Field<U,b> &o)const{return *this=T(o.place().get());}
    template<class U,i32 b> VP2S_FLAT const Global &operator=(const Global<U,b> &o)const{return *this=T(U(o));}
};
VP2S_FLAT Place<i32> classOf(i64 object){return Place<i32>(object);}
// A field, or a global, that holds a record's address: `unit.record->hp`.
template<class R> struct Arrow {R to;VP2S_FLAT const R *operator->()const{return &to;}};
template<class R,i32 at> struct Link:Field<i32,at> {
    using Field<i32,at>::operator=;
    VP2S_FLAT Arrow<R> operator->()const{return Arrow<R>{R(this->place().get())};}
};
template<class R,i32 at> struct GlobalLink:Global<i32,at> {
    using Global<i32,at>::operator=;
    VP2S_FLAT Arrow<R> operator->()const{return Arrow<R>{R(Place<i32>(at).get())};}
};
// What every record has: its address, itself as four floats, its first bytes as something else.
#define VP2S_RECORD(NAME) NAME()=default; \
    VP2S_FLAT NAME(const NAME &r):self(r.self){} \
    template<class A> VP2S_FLAT NAME(const A &address):self(i32(i64(address))){} \
    VP2S_FLAT NAME &operator=(const NAME &r){self=r.self;return *this;} \
    VP2S_FLAT operator i32()const{return self;} \
    template<class U> VP2S_FLAT Place<U> as()const{return Place<U>(self+o);} \
    VP2S_FLAT Place<q128> whole()const{return Place<q128>(self+o);}
// Four floats in the game's memory: a routine's own, on its stack, where others are told of them.
struct StackFour {
    i32 at;
    Place<f32> x,y,z,w;
    Place<q128> all;
    explicit StackFour(i32 a):at(a),x(a),y(a+4),z(a+8),w(a+12),all(a){}
};
// The game's memory as arrays indexed by address: U8[self + 0x26].
template<class T> struct Memory { Place<T> operator[](i64 at)const{return Place<T>(at);} };
inline constexpr Memory<i8> I8;inline constexpr Memory<u8> U8;inline constexpr Memory<i16> I16;inline constexpr Memory<u16> U16;
inline constexpr Memory<i32> I32;inline constexpr Memory<u32> U32;inline constexpr Memory<i64> I64;
inline constexpr Memory<f32> F32;inline constexpr Memory<q128> Q128;
// A word written where an address kept in memory says, which steps on by it; and a value for one of the GS's registers
inline void putWord(i32 at,i64 value){I64[I32[at]]=value;I32[at]=I32[at]+8;}
inline void putWrite(i32 at,i64 to,i64 value){putWord(at,value);putWord(at,to);}
// The game's checksums over its records, a byte at a time or eight: the party's records, the general record, the battle's.
inline i32 partySum(i32 h,u8 b){return b*8+i32(u32(h*0x3af81+0x3e80f)>>2);}
inline i32 generalSum(i32 h,u8 b){return (b<<8)+i32(u32(h*0x343fd+0x269ec3)>>1);}
inline i32 battleSum(i32 h,u8 b){return (b<<7)+i32(u32(h*0xefb9+0x44565)>>1);}
inline i32 partySum8(i32 h,i32 at){for(i32 i=0;i<8;++i)h=partySum(h,U8[at+i]);return h;}
inline i32 generalSum8(i32 h,i32 at){for(i32 i=0;i<8;++i)h=generalSum(h,U8[at+i]);return h;}
inline i32 battleSum8(i32 h,i32 at){for(i32 i=0;i<8;++i)h=battleSum(h,U8[at+i]);return h;}
// (those of a unit's numbers in battle: over the halfwords of its states and the words of its table)
inline i32 statesSum(i32 h,u16 v){return v*8+i32(u32(h*0x73d01+0x18c58b)>>1);}
inline i32 statesSum6(i32 h,i32 at){for(i32 i=0;i<6;++i)h=statesSum(h,U16[at+i*2]);return h;}
inline i32 tableSum(i32 h,i32 v){return v+i32(u32(h*0x184d27+0xe31)>>1);}
inline i32 tableSum8(i32 h,i32 at){for(i32 i=0;i<8;++i)h=tableSum(h,I32[at+i*4]);return h;}
// Over so many bytes (halfwords, words); and over all that the seal of a member's record, or of the general record, covers.
inline i32 partySumOf(i32 h,i32 at,i32 bytes){for(i32 i=0;i<bytes;++i)h=partySum(h,U8[at+i]);return h;}
inline i32 generalSumOf(i32 h,i32 at,i32 bytes){for(i32 i=0;i<bytes;++i)h=generalSum(h,U8[at+i]);return h;}
inline i32 battleSumOf(i32 h,i32 at,i32 bytes){for(i32 i=0;i<bytes;++i)h=battleSum(h,U8[at+i]);return h;}
inline i32 statesSumOf(i32 h,i32 at,i32 count){for(i32 i=0;i<count;++i)h=statesSum(h,U16[at+i*2]);return h;}
inline i32 tableSumOf(i32 h,i32 at,i32 count){for(i32 i=0;i<count;++i)h=tableSum(h,I32[at+i*4]);return h;}
inline i32 partyRecordSum(i32 h,i32 record){return partySumOf(h,record+100,202);}
inline i32 generalRecordSum(i32 h,i32 record){return generalSumOf(h,record+36,178);}
// Clears a set of bits (how many words of 64 bits, and where they are).
inline void clearBits(i32 set){const i32 words=I32[set+4];for(i32 i=0;i<words;++i)I64[I32[set+8]+i*8]=i64(0);}
// The random number after this one.
inline i64 randomAfter(i64 v){return i64(u64(v)*1664525u+0x3c6ef35fu);}
using PlaceF=Place<f32>;
// (A float place takes part in the EE's arithmetic as its value.)
inline f32 operator+(const PlaceF &a,const PlaceF &b){return a.get()+b.get();}
inline f32 operator-(const PlaceF &a,const PlaceF &b){return a.get()-b.get();}
inline f32 operator*(const PlaceF &a,const PlaceF &b){return a.get()*b.get();}
inline f32 operator/(const PlaceF &a,const PlaceF &b){return a.get()/b.get();}
inline f32 operator-(const PlaceF &a){return -a.get();}
inline bool operator<(const PlaceF &a,const PlaceF &b){return a.get()<b.get();}
inline bool operator<=(const PlaceF &a,const PlaceF &b){return a.get()<=b.get();}
inline bool operator>(const PlaceF &a,const PlaceF &b){return a.get()>b.get();}
inline bool operator>=(const PlaceF &a,const PlaceF &b){return a.get()>=b.get();}
inline bool operator==(const PlaceF &a,const PlaceF &b){return a.get()==b.get();}
inline bool operator!=(const PlaceF &a,const PlaceF &b){return a.get()!=b.get();}

// The game's stack under the routines running: a frame in its memory for the locals whose address is given away.
inline u32 g_stack=0;
// The proof: a new frame holds the same made-up words in both forms, not what each had spilled there before.
extern bool g_freshFrames;
void freshFrame(u32 from,u32 to);
struct Frame {
    const u32 size;const i32 at;
    explicit Frame(u32 n):size(n),at(i32(g_stack-=n)){if(g_freshFrames)[[unlikely]]freshFrame(u32(at),g_stack+n);}
    ~Frame(){g_stack+=size;}
    Frame(const Frame &)=delete;
};

// A register that takes a value over a call outside the calling convention: the game's compiler sees both routines, and
// lets one read what the other left in a temporary.
struct SpareI {
    int n;
    void operator=(i64 v)const{g_call->ctx->r[n].ud[0]=u64(v);}
    void operator=(const SpareI &o)const{*this=i64(o);}
    operator i64()const{return i64(g_call->ctx->r[n].ud[0]);}
};
struct SpareF {
    int n;
    void operator=(f32 v)const{g_call->ctx->fu[n]=v.bits;}
    void operator=(const SpareF &o)const{*this=f32(o);}
    operator f32()const{return f32::raw(g_call->ctx->fu[n]);}
};
// What a plain function called before left in a register, handed on to a routine that may read it: nothing the original's
// caller meant. While proving it is this mark, which the comparison knows (the draft's leftover is another).
inline bool g_marking=false;
inline constexpr i32 kLeftover=0x5e17ab1e;
inline i64 leftover(const SpareI &r){return g_marking?i64(kLeftover):i64(r);}
inline f32 leftover(const SpareF &r){return g_marking?f32::raw(u32(kLeftover)):f32(r);}
inline constexpr SpareI spare_at{1},spare_v0{2},spare_v1{3},spare_a0{4},spare_a1{5},spare_a2{6},spare_a3{7};
inline constexpr SpareI spare_t0{8},spare_t1{9},spare_t2{10},spare_t3{11},spare_t4{12},spare_t5{13},spare_t6{14},spare_t7{15},spare_t8{24},spare_t9{25};
inline constexpr SpareF spare_f0{0},spare_f1{1},spare_f2{2},spare_f3{3},spare_f4{4},spare_f5{5},spare_f6{6},spare_f7{7},spare_f8{8},spare_f9{9};
inline constexpr SpareF spare_f10{10},spare_f11{11},spare_f12{12},spare_f13{13},spare_f14{14},spare_f15{15},spare_f16{16},spare_f17{17},spare_f18{18},spare_f19{19};

extern const bool g_noteWide;               // VP2S_DECOMP_NOT_WORDS (noteWide, below)
// A call out of the cleaned routines: to a draft, a method through its table, the engine's libraries. It may wait there
// (another thread's turn, a disc read): the host stack is then kept and gone back to (BozoEngine Dispatcher::keepStack).
class Bridge {
public:
    explicit Bridge(u32 target,bool direct=false);
    ~Bridge();
    Bridge(const Bridge &)=delete;
    struct Whole {uint64_t &r;u32 &given;u32 bit;void operator=(i64 v){r=u64(v);given|=bit;}operator i64()const{return i64(r);}};
    struct Real {uint32_t &r;u32 &given;u32 bit;void operator=(f32 v){r=v.bits;given|=bit;}operator f32()const{return f32::raw(r);}};
    Whole whole(int r){return {regs_.r[r].ud[0],ints_,1u<<r};}
    i32 word(int r){if(g_noteWide)[[unlikely]]noteResult(r);return i32(i64(whole(r)));}      // (whole: no argument, as it is only read)
    Real real(int f){return {regs_.fu[f],floats_,1u<<f};}
    void from(u32 site){if(site)site_=site;}          // the original's return address there, for the port's handlers that ask
    void run();
private:
    void noteResult(int r);
    R5900Context &regs_;
    const u32 target_;const bool direct_;
    u32 site_;
    u32 sp_,ra_,ints_=0,floats_=0;   // the registers given as arguments: the prover compares them
};

// Where the port has a handler inside the original (Call::native): it runs on a register file made for it, with the registers
// known there (`ints`, `floats`: which; `at`: the original's pc: `own`, where the routine
// begins, or where its last call came back). True when
// it did the instruction itself: what that sets is then portLeft(). A handler that changes any other register ends the run.
// PortSite: the register, 32 + n a float one, -1 none, -2 the instruction is done here whatever the handler says; -3 and -4 - n
// VU0's next random number and its move into register n (randomDraw).
struct PortSite {PortSite(const char *module,u32 pc,int to,int more=0);};   // module: "mod083::", for overlays share addresses
i32 portRun(u32 pc,u32 at,u32 own,u32 sp,u32 ints,u32 floats,const u64 *given);
i64 portLeft();
i64 portGave();        // the one register more that some handlers set (PortSite's `more`), after the handler whether it did the instruction or not
// An adjuster's own caller, for the method it jumps to (entered through an object's table, which sets it).
inline u32 callerSite(){return g_call->ctx->r[31].uw[0];}
// The next of VU0's random numbers, from 1 up to 2 (the port's stream: native_random.h).
f32 randomDraw();
f32 portLeftReal();
inline u64 portBits(i64 x){return u64(x);}
inline u64 portBits(f32 x){return x.bits;}
inline u64 portBits(float x){return f32(x).bits;}         // (a constant)
inline u64 portBits(uint16_t x){return x;}               // (the low half alone, zeros above: `& 0xffff`)
inline u64 portBits(const SpareI &x){return u64(i64(x));}  // (what a call left there)
inline u64 portBits(const SpareF &x){return f32(x).bits;}
template<class T> u64 portBits(T)=delete;
template<class... A> i32 portAt(i32 pc,i32 at,i32 own,i32 sp,i32 ints,i32 floats,A... a){
    const u64 given[sizeof...(A)+1]={portBits(a)...};
    return portRun(u32(pc),u32(at),u32(own),u32(sp),u32(ints),u32(floats),given);
}

// What a routine called from cleaned code changes (the temporaries, as CleanRoutine::wrote): the prover, which does not
// run it, makes up those only.
struct AddOut {AddOut(u32 address,u32 ints,u32 floats,bool returns);};
// A jump table in the game's data, for the prover's memory.
struct AddTable {AddTable(u32 address,std::initializer_list<u32> targets);};
// The shared ends the routine at `address` runs on into and has in its own code, for the prover.
struct AddTail {AddTail(u32 address,u32 end);};
// Which overlay's routine a module calls where several have one at the address, for the prover.
struct AddHome {AddHome(const char *module,u32 address,const char *symbol);};
// After a call that never comes back (the throw of a C++ exception, which ends the game).
[[noreturn]] void neverBack();
[[noreturn]] void stopsHere(i32 pc);       // the original loops there for ever: the game has stopped itself
void interrupts(i32 on);                    // ei, di
void waitWhile(i32 at);                    // until the byte there is 0: other threads have their turn meanwhile

// The registers as arguments: integers from a0-a3, t0-t3, floats from f12-f19, in order.
template<class T> T argument(const Call &call,int &ints,int &floats){
    if constexpr(std::is_same_v<T,f32>)return f32::raw(call.ctx->fu[12+floats++]);
    else if constexpr(std::is_same_v<T,i64>)return i64(call.arg64(ints++));
    else return T(call.arg(ints++));
}
// VP2S_DECOMP_NOT_WORDS=FILE: each argument given through the registers that is no word (its upper half is not its sign), once by routine
// and register: "symbol, register, i32 or i64 as it is declared". A direct call from one cleaned routine to another is held to
// it by the converter (tools/vp2_clean_wide.txt); by a class's table or from a draft or the port nothing else would tell.
void noteWide(const Call &call,void (*run)(const Call &),u32 ints,u32 whole);
template<class R> constexpr char kResult=std::is_void_v<R>?'v':std::is_same_v<R,f32>?'f':'i';
template<auto Fn> struct Bind;
template<class R,class... A,R (*Fn)(A...)> struct Bind<Fn> {
    static constexpr char result=kResult<R>;
    static void run(const Call &call){
        const Call *const outer=g_call;const u32 stack=g_stack;g_call=&call;g_stack=call.sp();
        [[maybe_unused]] int ints=0,floats=0;
        std::tuple<A...> args{argument<A>(call,ints,floats)...};   // (braces: left to right)
        if(g_noteWide)[[unlikely]]{
            u32 n=0,whole=0;((std::is_same_v<A,f32>?0u:(whole|=u32(std::is_same_v<A,i64>)<<n++)),...);
            noteWide(call,&run,n,whole);}
        if constexpr(std::is_void_v<R>)std::apply(Fn,args);
        else{
            const R r=std::apply(Fn,args);
            if constexpr(std::is_same_v<R,f32>)call.ctx->fu[0]=r.bits;
            else if constexpr(std::is_same_v<R,i64>)call.ctx->r[2].ud[0]=uint64_t(r);
            else call.ret(u32(r));
        }
        g_call=outer;g_stack=stack;
    }
};

}  // namespace clean
}  // namespace vp2s::decomp

#define VP2S_CLEAN(address,guardAt,guard,guard2At,guard2,wrote,wroteFloats,frame,function)                              \
    static ::vp2s::decomp::CleanRoutine VP2S_DECOMP_CAT(vp2s_clean_,function){                                          \
        address,guardAt,guard,guard2At,guard2,wrote,wroteFloats,frame,::vp2s::decomp::clean::Bind<&function>::result,                     \
        &::vp2s::decomp::clean::Bind<&function>::run,nullptr};                                                          \
    static ::vp2s::decomp::AddClean VP2S_DECOMP_CAT(vp2s_clean_add_,function){VP2S_DECOMP_CAT(vp2s_clean_,function)};
