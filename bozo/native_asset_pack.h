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
class AssetPack {
public:
    explicit AssetPack(std::filesystem::path directory);
    ~AssetPack();
    AssetPack(const AssetPack &)=delete;
    AssetPack &operator=(const AssetPack &)=delete;

    // The bytes of <directory>/<name>; nullopt when neither the pack nor the directory has it.
    std::optional<std::vector<uint8_t>> read(const std::string &name)const;
    bool packed()const{return file!=nullptr;}
    size_t entries()const{return index.size();}
    const std::filesystem::path &directory()const{return root;}

private:
    struct Entry{uint64_t offset=0,size=0;};
    std::filesystem::path root;
    std::FILE *file=nullptr;
    uint64_t fileSize=0;
    std::unordered_map<std::string,Entry> index;
    mutable std::mutex reading;
};

}
