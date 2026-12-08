#pragma once
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace vp2s {

// The converted assets of one directory (meshes, textures, particle materials) as ONE file, <directory>.pack, written
// by tools/vp2_asset_pack.py. Windows' real-time protection scans every file on its first open: 6-15 ms each, paid
// on the game thread by every mesh and texture a map uses for the first time (frames of 30-300 ms for a second or
// more after a map change, 2026-12-03). The pack is opened once, at start; its files are read from it by name.
// Without a pack, or for a name it lacks, the loose file in the directory is read as before.
//
// On Windows the pack is mapped read-only and its files are copied out of the mapping. A part of the pack Windows no
// longer holds in memory costs about 5 ms a file on the game thread (2026-12-08: the textures of the warp to map 13,
// 57 reads, 317 ms cold and under 1 ms warm; the PC's file cache drops the packs within the hour), so the owners ask
// for parts ahead of use: prefetchAll (the textures, at start and again now and then) and prefetchDisc (the files
// converted from a disc read, named by their disc byte position, frames before the game decodes them). Windows reads
// them on its own (PrefetchVirtualMemory): nothing waits and no thread of ours spins.
class AssetPack {
public:
    explicit AssetPack(std::filesystem::path directory);
    ~AssetPack();
    AssetPack(const AssetPack &)=delete;
    AssetPack &operator=(const AssetPack &)=delete;

    // The bytes of <directory>/<name>; nullopt when neither the pack nor the directory has it.
    std::optional<std::vector<uint8_t>> read(const std::string &name)const;
    bool packed()const{return file!=nullptr || view!=nullptr;}
    size_t entries()const{return index.size();}
    const std::filesystem::path &directory()const{return root;}

    // Ask Windows to bring the whole pack into memory (no-op without a mapping). Returns the bytes asked for.
    uint64_t prefetchAll()const;
    // Ask for every file whose name starts with a 10-digit disc byte position in [from, to) ({disc:010x}_...).
    // Returns the bytes asked for.
    uint64_t prefetchDisc(uint64_t from,uint64_t to)const;

private:
    struct Entry{uint64_t offset=0,size=0;};
    std::filesystem::path root;
    std::FILE *file=nullptr;        // the pack without a mapping (other systems, or the mapping refused)
    const uint8_t *view=nullptr;    // the pack, mapped read-only
    void *mapping=nullptr;
    uint64_t fileSize=0;
    std::unordered_map<std::string,Entry> index;
    struct Placed{uint64_t disc=0;Entry entry;};
    std::vector<Placed> byDisc;     // the files named by disc position, in disc order
    mutable std::mutex reading;
};

}
