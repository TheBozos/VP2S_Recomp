#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// A PCSX2 texture-replacement pack (the player's own download, a .zip of DDS images made for the USA disc) turned into
// the engine's texture_pack folder: `vp2s-bozo --convert-textures <zip> --textures-out <folder>`, which VP2S Launcher
// runs (docs/HD_TEXTURES.md). The same work as tools/vp2_hd_textures.py, with nothing to install.
namespace vp2s {
namespace texturepack {
uint64_t xxh3(const uint8_t *data,size_t size);                                  // XXH3-64, seed 0 (17..128 and > 240 bytes)
std::vector<uint8_t> inflate(const uint8_t *data,size_t size,size_t expected);   // raw deflate (RFC 1951); throws
std::vector<uint8_t> deflate(const std::vector<uint8_t> &);
std::vector<uint8_t> encodePng(const std::vector<uint32_t> &rgba,uint32_t width,uint32_t height);
struct ZipEntry{uint64_t header=0,packed=0,size=0;uint16_t method=0;};
// The images of a pack: (texture hash, palette hash or none) -> its file in the zip. Throws when it is no zip.
using Images=std::map<std::pair<uint64_t,std::optional<uint64_t>>,ZipEntry>;
Images images(const std::string &zip);
std::optional<std::pair<uint64_t,std::optional<uint64_t>>> imageName(std::string name);
// The texture's texels as the PS2's graphics memory holds them, block by block (what PCSX2 hashes).
std::vector<uint8_t> memoryBlocks(uint32_t format,uint32_t width,uint32_t height,const uint8_t *texels);
// DXT1 / DXT5 DDS -> RGBA8, R in the low byte; the reason when it is not read.
std::string decodeDds(const std::vector<uint8_t> &file,uint32_t &width,uint32_t &height,std::vector<uint32_t> &rgba);
}
// The program's --convert-textures / --remove-textures. Lines on stdout for the launcher: "TEXTURES <n>",
// "PROGRESS <i> <n>", "RESULT <written> <refused>", "ERROR <code> <text>". The exit code; nullopt: not asked for.
std::optional<int> texturePackCommand(int argc,char **argv,const std::string &imagesFolder);
}
