#pragma once
#include "native_assets.h"
#include "native_asset_pack.h"
#include "bozo/render/texture.h"
#include <array>
#include <filesystem>
#include <functional>
#include <optional>
#include <memory>
#include <string>
#include <map>
#include <set>
namespace vp2s {
// The USA system font's glyph (index = ASCII - 0x20) for a European one (index = Windows-1252 byte - 0x21 from 95):
// the plain letter (è -> e), else the space.
uint32_t plainLatinGlyph(uint32_t glyph);
struct GlyphFontKey {
    uint64_t disc=0;
    uint32_t part=0,offset=0;
    auto operator<=>(const GlyphFontKey &)const=default;
};
struct NativeGlyphFont {
    uint32_t width=0,height=0,count=0,stride=0,cellWidth=0,cellHeight=0,border=0,lineHeight=0;
    uint64_t identity=0;GlyphFontKey key;   // the manifest key it was loaded by (save states)
    std::vector<uint32_t> rgba; // Fully converted offline, palette parts 1 then 2.
    mutable std::map<uint64_t,std::weak_ptr<const bozo::render::Texture>> pictures;
    std::shared_ptr<const bozo::render::Texture> picture(uint32_t glyph,uint32_t part)const;   // part: palette part | minimum width << 8
};
class NativeGlyphs {
    std::filesystem::path root;
    AssetPack pack;   // <root>.pack: a font's first open as a loose file stalled its frame up to 15 ms (2026-12-09)
    std::map<GlyphFontKey,std::string> files;
    std::map<std::string,std::shared_ptr<const NativeGlyphFont>> loaded;
    // Fonts no offline pack holds (a language disc's event fonts): converted from the game's own copy in RAM with the
    // glyph palette, kept by key for the process (save states made with one load it again while it lives).
    std::map<GlyphFontKey,std::shared_ptr<const NativeGlyphFont>> converted;
    std::function<std::optional<std::array<uint32_t,256>>()> palette;
    std::set<GlyphFontKey> checked;
    std::shared_ptr<const NativeGlyphFont> convert(Runtime *,uint32_t base,GlyphFontKey);
public:
    // The offline glyph palette (texture 00494853:41), for fonts converted in RAM. Unset: those fonts are an error.
    void setPaletteSource(std::function<std::optional<std::array<uint32_t,256>>()> source){palette=std::move(source);}
    bool offline(GlyphFontKey key)const{return files.contains(key);}
    explicit NativeGlyphs(std::filesystem::path directory={});
    std::shared_ptr<const NativeGlyphFont> load(GlyphFontKey);
    // A save state's font: offline, or (a language disc's) converted again from the restored RAM, found through the
    // restored asset provenance (the mcps header whose pixels are the key's part offset).
    std::shared_ptr<const NativeGlyphFont> restore(Runtime *,const NativeAssets *,GlyphFontKey);
    std::shared_ptr<const NativeGlyphFont> font(Runtime *,const NativeAssets &,uint32_t fontObject);
    AssetPack &assetPack(){return pack;}
};
}
