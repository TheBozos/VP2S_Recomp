#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>
namespace vp2s {
// A FIS file's texture converted as tools/vp2_textures.py converts it offline, as the bytes of that tool's conversion
// file (u32 width, height, format; texels one index each for T4 / T8 or RGBA8 for CT32; 256 palette colours resolved
// from its CSM1 picture), which NativeTextures reads like the offline ones. `fis` points at the file's 'FIS\0' chunk,
// `size` bytes of it are readable. For the pictures only a language disc holds (bozo/native_language.h). Empty when
// the texture is stored in a way this does not convert (the caller keeps the USA picture then).
std::optional<std::vector<uint8_t>> convertFisTexture(const uint8_t *fis,size_t size);
}
