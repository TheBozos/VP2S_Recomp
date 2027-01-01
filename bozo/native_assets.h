#pragma once
#include "bozo/runtime.h"
#include "native_state.h"
#include <map>
#include <string>
#include <optional>
#include <tuple>
#include <vector>
namespace vp2s {
// Byte provenance in RAM/scratch storage from actual game I/O and CPU producers. This is not a
// graphics-address map: no transfer payload, hardware layout or device state.
struct AssetOrigin {
    enum class Kind { Disc, Part } kind=Kind::Disc;
    uint64_t disc=0;
    uint32_t part=0,offset=0;
    bool operator==(const AssetOrigin &)const=default;
};
inline void io(bozo::state::Archive &a,AssetOrigin &o){bozo::state::fields(a,o.kind,o.disc,o.part,o.offset);}
class NativeAssets {
    struct Range {uint32_t begin,end;AssetOrigin origin;};
    struct Invocation {std::optional<AssetOrigin> chain;uint32_t destination,part,job;};
    struct Decode {uint32_t destination,size;std::optional<AssetOrigin> origin;};
    std::vector<Range> ranges;
    std::map<uint32_t,Invocation> calls;
    std::map<uint32_t,Decode> jobs;
    std::map<uint32_t,uint32_t> steps;
    std::vector<Range> decoded; // Parts published since the last takeDecoded (not saved: drained at once).
    struct Retired {uint32_t begin,end;AssetOrigin origin;std::vector<uint8_t> bytes;};
    std::vector<Retired> retired; // Freed parts with their bytes at the free (newest last; not saved).
    size_t retiredBytes=0;
    void checkWrite(uint32_t at,uint32_t bytes,uint32_t worker=0)const;
    void assign(uint32_t at,uint32_t bytes,std::optional<AssetOrigin>);
public:
    static uint32_t address(uint32_t);
    void overwrite(uint32_t at,uint32_t bytes);
    void release(uint32_t at,uint32_t bytes,const uint8_t *host=nullptr);   // a heap free: drops decode jobs inside it, then overwrite
    // A freed part the game still reads (event 507 draws a model whose buffer it freed the same frame): its identity,
    // only while every byte of [at, at+bytes) still equals the bytes it held when freed.
    std::optional<AssetOrigin> retiredOrigin(uint32_t at,uint32_t bytes,const uint8_t *now)const;
    // Whether `at` lies in a part the game freed (whatever its memory holds now).
    bool wasFreed(uint32_t at)const;
    void discRead(uint32_t at,uint32_t sectors,uint32_t lbn);
    // Bytes a disc read placed that are a known chain of the USA disc (a language disc's identical chain): its identity.
    void relabel(uint32_t at,uint32_t bytes,AssetOrigin origin){assign(at,bytes,origin);}
    void copy(uint32_t destination,uint32_t source,uint32_t bytes,uint32_t worker=0);
    std::optional<AssetOrigin> origin(uint32_t at)const;
    std::optional<AssetOrigin> origin(uint32_t at,uint32_t bytes)const;
    void begin(uint32_t stack,uint32_t chain,uint32_t destination,uint32_t part,uint32_t job=0);
    void finish(uint32_t stack,bool success,uint32_t size);
    void beginStep(uint32_t stack,uint32_t job);
    void finishStep(uint32_t stack,bool complete);
    size_t pendingCount()const{return calls.size()+steps.size();}
    // The decoded parts published since the last call: (address, end, origin) of each whole part.
    std::vector<std::tuple<uint32_t,uint32_t,AssetOrigin>> takeDecoded();
    // Every part the port tracks in RAM now (development capture only).
    std::vector<std::tuple<uint32_t,uint32_t,AssetOrigin>> held()const{std::vector<std::tuple<uint32_t,uint32_t,AssetOrigin>> out;for(const auto &r:ranges)out.emplace_back(r.begin,r.end,r.origin);return out;}
    size_t jobCount()const{return jobs.size();}
    // Diagnostics: the tracked ranges and decode jobs at or next to an address.
    std::string describe(uint32_t at)const;
    // Save states: every range, call, job and step (native_state.h).
    void serialize(bozo::state::Archive &);
};
class AssetOwner {
public:
    virtual ~AssetOwner()=default;
    virtual NativeAssets &nativeAssets()=0;
};
// Known observations return false so the original scalar instruction executes.
// nullopt means this PC belongs to another adapter.
std::optional<bool> nativeAssetInstruction(uint8_t *,R5900Context *,Runtime *,uint32_t pc);
}
