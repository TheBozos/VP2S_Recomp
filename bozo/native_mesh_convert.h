#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>
namespace vp2s {
// A decoded model part's meshes as the semantic native mesh pack (VPN3) NativeModels loads, converted the way
// tools/vp2_meshes.py and tools/vp2_bozo_meshes.py convert the USA disc's offline: each 'FPS\0' model's meshes are
// read from their prebuilt packets (the unpack codes only place header, strips and vertices; nothing is drawn or run).
// For the models only a language disc holds (the title menu's, bozo/native_language.h). Empty when the part holds no
// mesh this converts.
std::optional<std::vector<uint8_t>> convertMeshPack(const uint8_t *part,size_t size);
}
