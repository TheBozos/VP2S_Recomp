#pragma once
#include <string>

namespace vp2s {
// The folder of the converted game data's images (main.elf, the modules, bootstrap.bin). A player's game folder keeps
// them in <the exe's folder>/data/bozo/images (tools/vp2s_build.py's stage step); a development build reads the build
// tree it was configured with (VP2S_BOZO_IMAGES). Every other data folder is found from this one, as in the build tree:
// images/.. is the converted data (meshes, glyphs, ...), images/../.. the build root (vp2_textures, native_music, ...).
const char *imagesRoot(const char *configured);
}
