// Initial BozoEngine bring-up. Unsupported boundaries fail explicitly.
#include "bozo/render/texture_dump.h"
#include "bozo/render/texture_replace.h"
#include "decomp/guest_bytes.h"
#include "native_cast.h"
#include "native_env.h"
#include "bozo/ee/dispatcher.h"
#include "bozo/runtime_api.h"
#include <bit>
#include <string_view>
#include <chrono>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <x86intrin.h>
#include "bozo/host/free_host.h"
#include "bozo/port.h"
#include "vp2_bozo_images.h"
#include "native_kernel.h"
#include "native_warp.h"
#include "native_widescreen.h"
#include "native_pad_icons.h"
#include "native_coop.h"
namespace vp2s::decomp{extern bool (*g_portSites)(uint8_t *,R5900Context *,Runtime *,uint32_t);}   // clean.cpp: the handlers, for its proof
#if __has_include("bozo/net/lockstep.h") && !defined(VP2S_NO_ONLINE)   // BozoEngine 0.7.67+; VP2S_ONLINE=OFF: none
#define VP2S_NETPLAY 1
#include "bozo/net/lockstep.h"
namespace vp2s { const char *buildId(); }   // the build's identity, generated (cmake/vp2s_build_id.cmake)
#ifdef VP2S_BOZO_WINDOW
#include "bozo/net/netplay_tab.h"
#endif
#endif
#include "native_ui_anchor.h"
#include "native_timer.h"
#include "native_settings.h"
#include "native_seed.h"
#include "native_modules.h"
#include "vp2_dbc_image.h"
#include "vp2_controller_image.h"
#include "vp2_sound_image.h"
#include "vp2_csm_image.h"
#include "vp2_csd_image.h"
#include "vp2_csi_image.h"
#include "native_controller.h"
#include "native_frame.h"
#include "native_sticks.h"
#include "native_conditional_sites.h"
#include "native_retired_sites.h"
#include "native_cheats.h"
#include "native_language.h"
#include "native_code_check.h"
#include "native_bootstrap.h"
#include "native_paths.h"
#include "native_world.h"
#include "decomp/end_image.h"
#include "decomp/routine.h"
#include "decomp/objects.h"
// The converted data: next to the exe in a player's game folder, else the configured build tree (native_paths.h).
#define VP2S_IMAGES (vp2s::imagesRoot(VP2S_BOZO_IMAGES))
#include "bozo/audio/mixer.h"
#ifdef VP2S_BOZO_WINDOW
#include "bozo/app/app.h"
#include "bozo/app/audio_device.h"
#include "bozo/app/device_pad.h"
#include "bozo/app/frame_pacer.h"
#include "bozo/app/window.h"
#include "bozo/app/input_bindings.h"
#include "bozo/app/video_settings.h"
#include "bozo/app/settings_tabs.h"
#include <imgui.h>
#include <sstream>
#endif
#include "native_random.h"
#include "native_math.h"
#include "native_textures.h"
#include "native_texture_pack.h"
#include "native_scene.h"
#include "native_assets.h"
#include "native_debug_font.h"
#include "native_state_setup.h"
#include "native_screen_rect.h"
#include "native_battle_sprites.h"
#include "native_capture_fade.h"
#include "native_entry_capture.h"
#include "native_trail.h"
#include "native_camp_cheats.h"
#include "native_settings_tabs.h"
#include "native_spr_writer.h"
#include "native_ui_text.h"
#include "native_screen_zoom.h"
#include "native_flare.h"
#include "native_occlusion.h"
#include "native_depth_blur.h"
#include "native_depth_probe.h"
#include "native_column_capture.h"
#include "native_ui_sprites.h"
#include "native_media_buffer.h"
#include "native_publication.h"
#include "native_models.h"
#include "native_frame_filter.h"
#include "native_frame_copy.h"
#include "native_dof.h"
#include "native_haze.h"
#include "native_scene_clip.h"
#include "native_map_panel.h"
#include "native_feedback.h"
#include "native_particles.h"
#include "native_particle_draws.h"
#include "native_procedural.h"
#include "native_procedural_draws.h"
#include "native_music.h"
#include "native_ui_windows.h"
#include "native_state_ui.h"
#include "native_load_progress.h"
#ifdef VP2S_BOZO_CAPTURE
#include "native_capture.h"
#endif
#include "bozo/render/renderer.h"
#include <random>
#include <algorithm>
#include <charconv>
#include <filesystem>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <format>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <set>

namespace {
// A textured draw. The renderer keeps one GPU copy per material TEX0 (a port gives each texture its own); VP2S's draws
// gave none, so every texture shared one GPU copy, sent again at each change of texture (~350 times a frame) and, with
// Texture Filtering on, its levels rebuilt each time (user 2026-12-03: 7-14 pictures a second, "jumpy/laggy"). The
// texture's own key (asset identity and palette part, glyph, window...) names it, else its address.
void drawTextured(bozo::render::Material material,const float matrix[16],const bozo::render::Vertex *vertices,size_t count,
                  std::shared_ptr<const bozo::render::Texture> texture){
    if(texture && !material.tex0)material.tex0=texture->key?texture->key:uint64_t(reinterpret_cast<uintptr_t>(texture.get()));
    bozo::render::Renderer::instance().draw(material,matrix,vertices,uint32_t(count),std::move(texture));}
uint32_t lastImageEnqueue[4]={}; // diagnostic: ra, source, count, owner of the last type-1 enqueue
class StrictHost final : public bozo::ee::Host,public vp2s::TimerOwner,public vp2s::SettingsOwner,public vp2s::SeedOwner,
    public vp2s::ModuleOwner,public vp2s::BootstrapOwner,public vp2s::RandomOwner,public vp2s::TextureOwner,public vp2s::SceneOwner,
    public vp2s::AssetOwner,public vp2s::DebugFontOwner,public vp2s::StateSetupOwner,public vp2s::ScreenRectOwner,public vp2s::CaptureFadeOwner,public vp2s::EntryCaptureOwner,public vp2s::ScreenZoomOwner,public vp2s::FlareOwner,public vp2s::UiTextOwner,
    public vp2s::UiSpriteOwner,public vp2s::BattleSpriteOwner,public vp2s::MediaBufferOwner,public vp2s::ModelOwner,public vp2s::FrameFilterOwner,public vp2s::MusicOwner,
    public vp2s::UiWindowOwner,public vp2s::LoadProgressOwner,public vp2s::MotionOwner,public vp2s::FrameCopyOwner,public vp2s::DofOwner,public vp2s::FeedbackOwner,public vp2s::SquadOwner,
    public vp2s::ParticleOwner,public vp2s::ParticleUpdateOwner,public vp2s::ParticleDrawOwner,public vp2s::ProceduralOwner,public vp2s::ProceduralDrawOwner,public vp2s::DepthBlurOwner,public vp2s::DepthProbeOwner,public vp2s::ColumnCaptureOwner,public vp2s::HazeOwner,public vp2s::SceneClipOwner,public vp2s::MapPanelOwner,public vp2s::TrailOwner {
public:
    vp2s::NativeProceduralDraws proceduralDraws;
    vp2s::NativeProceduralDraws &nativeProceduralDraws()override{return proceduralDraws;}
    vp2s::NativeProceduralTransforms proceduralTransforms;
    vp2s::NativeProceduralTransforms &nativeProceduralTransforms()override{return proceduralTransforms;}
    vp2s::NativeParticles particles;
    vp2s::NativeParticles &nativeParticles()override{return particles;}
    vp2s::NativeParticleDraws particleDraws{std::filesystem::path(VP2S_IMAGES).parent_path()/"particle_materials"};
    vp2s::NativeParticleDraws &nativeParticleDraws()override{return particleDraws;}
    vp2s::NativeParticleUpdates particleUpdates;
    vp2s::NativeParticleUpdates &nativeParticleUpdates()override{return particleUpdates;}
    vp2s::NativeSquads squads;
    vp2s::NativeSquads &nativeSquads()override{return squads;}
    vp2s::NativeMotion motion;
    vp2s::NativeMotion &nativeMotion()override{return motion;}
    bool qualifiedMotionCallback(Runtime *rt,uint32_t target)const override{
        if(target==0x3749f0)return rt->functions.generated(target)==vp2_mod003_gap_entry_003749f0_0x3749f0;
        // mod001 1e80e0 (the battle's objects): the same five words (+50 = 1, a1 copied to +30),
        // so it leaves the motion's inputs as 3749f0 does.
        constexpr uint32_t words[5]={0x24030001,0xa0830050,0x78a30000,0x03e00008,0x7c830030};
        const auto *code=target==0x1e80e0?vp2s::guestBytes(rt,target,20):nullptr;
        return code && !std::memcmp(code,words,20);
    }
    vp2s::NativeLoadProgress loadingProgress;
    vp2s::NativeLoadProgress &nativeLoadProgress()override{return loadingProgress;}
    vp2s::NativeUiWindows windows;
    vp2s::NativeUiWindows &nativeUiWindows()override{return windows;}
    vp2s::NativeMusic music{std::filesystem::path(VP2S_IMAGES).parent_path().parent_path()/"native_music/tables.bin"};
    vp2s::NativeMusic &nativeMusic()override{return music;}
    vp2s::NativeFrameFilters frameFilters;
    vp2s::NativeFrameFilters &nativeFrameFilters()override{return frameFilters;}
    void drawNativeFrameFilter(const vp2s::NativeFrameFilter &filter)override{flushDeferredModels();
        const auto target=scene.frameTarget();if(!target || target->object!=filter.source)throw std::runtime_error("native frame filter has no source frame");
        static const bool skipFilter=VP2S_ENV("VP2S_BOZO_FILTER_SKIP")!=nullptr;   // diagnostic comparison only
        if(skipFilter)return;
        auto &renderer=bozo::render::Renderer::instance();
        const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
        const float xy[6][2]={{0,0},{1,0},{0,1},{1,0},{1,1},{0,1}};
        const auto draw=[&](bozo::render::Material material,uint32_t colour){
            bozo::render::Vertex vertices[6];for(unsigned i=0;i<6;++i){auto &v=vertices[i];v.x=2048-target->displayWidth()/2+xy[i][0]*target->displayWidth();
                v.y=2048-target->height/2+xy[i][1]*target->height;v.u=xy[i][0];v.v=xy[i][1];v.rgba=colour;}
            renderer.draw(material,identity,vertices,6);
        };
        // One immutable native copy of the source, followed by the game's
        // successive 256,128,64,32,16 square bilinear reductions. No transport.
        // The copy carries the frame's GS alpha (image kFilterAlpha, mirrored while the filter runs). A frame with no model
        // drawn before the filter (its first, the title's movie) keeps 1.0: the camera clear's 0x7f there. The reductions keep it (GS: no blending writes the source alpha). Each layer
        // then blends at its vertex alpha times that alpha, as on the GS: the title's sky leaves 0x40 there (its second
        // pass, vertex alpha 0x40 over a palette of alpha 0x80), so a layer adds half what alpha 1.0 would.
        bozo::render::Material material;material.textured=false;material.depthTest=false;material.depthWrite=false;
        material.blend=bozo::render::Material::Blend::Opaque;material.alphaBlend=false;material.fromFrame=1;
        material.target=6;material.nearest=true;material.targetWidth=uint16_t(target->width);material.targetHeight=uint16_t(target->height);draw(material,0x80808080);
        if(filterAlphaFrame==native.framesEnded()){
            auto alpha=material;alpha.source=kFilterAlpha;alpha.blend=bozo::render::Material::Blend::AlphaOnly;draw(alpha,0x80808080);}
        material.alphaBlend=true;material.blend=bozo::render::Material::Blend::Alpha;material.gsBlend=true;
        material.blendA=0;material.blendB=2;material.blendC=2;material.blendD=2;material.blendFix=0x80;   // Cs, alpha the source's
        // Each draw carries its size: one kept per image (setTargetSize) is read when the picture is drawn, after the whole
        // frame is recorded, so image 5's 16 x 16 also shrank the screen copy made there earlier in the same frame, or not,
        // as the two threads fell: the glass bridge to Valhalla (maps 210, 211) flickered between blurred and clear (#32).
        for(unsigned i=0;i<filter.levels;++i){material.targetWidth=material.targetHeight=uint16_t(256u>>i);
            material.source=i?uint8_t(i):6;material.target=uint8_t(i+1);material.nearest=false;draw(material,0x80808080);}
        // The layers: ALPHA 0x44, (Cs - Cd) x As / 128 + Cd, As = texel alpha x vertex alpha (TFX modulate, TCC 1).
        material.target=0;material.targetWidth=material.targetHeight=0;material.alphaBlend=true;material.blend=bozo::render::Material::Blend::Alpha;
        material.gsBlend=true;material.blendA=0;material.blendB=1;material.blendC=0;material.blendD=1;
        for(const auto &layer:filter.layers){material.source=uint8_t(layer.level+1);draw(material,layer.colour);}
        // Diagnostic only: VP2S_BOZO_DEBUG_FILTER_SHOW=N shows reduction image N (1 = 256 wide, ...) over the frame.
        if(const char *show=VP2S_ENV("VP2S_BOZO_DEBUG_FILTER_SHOW")){auto m=material;m.gsBlend=false;m.alphaBlend=false;
            m.blend=bozo::render::Material::Blend::Opaque;m.nearest=true;m.source=uint8_t(std::atoi(show));draw(m,0x80808080);}
        filterFrame=native.framesEnded();
        if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES"))std::fprintf(stderr,"[vp2s:filter] native object=%x levels=%u layers=%zu alpha=%s\n",filter.object,filter.levels,
            filter.layers.size(),filterAlphaFrame==native.framesEnded()?"mirrored":"1.0");
    }
    // The frame's GS alpha for the frame filter, image 13. While the filter runs (it ran last frame) every scene model
    // batch writes its own alpha there (GS: the source alpha replaces the frame's, blended or not) over the frame's
    // 0x80, colour 0, on the frame's depth. The spell-cast trail (below) uses no part of it, so both run in one frame.
    static constexpr uint8_t kFilterAlpha=13;
    uint64_t filterFrame=~0ull,filterAlphaFrame=~0ull;
    // Up to 4 frames on: the game skips drawing some when it is late, and one drawn without the mirrored alpha was pale
    // (issue 44, map 468). A save state takes the count back: a filter of later frames is then no longer running.
    bool filterRunning(){return filterFrame!=~0ull && native.framesEnded()>=filterFrame && native.framesEnded()-filterFrame<=4;}
    // The least alpha of a texture's texels, kept as long as the texture lives.
    struct LeastAlpha {std::weak_ptr<const bozo::render::Texture> texture;uint32_t least=0;};
    std::unordered_map<const bozo::render::Texture *,LeastAlpha> leastAlphas;
    uint32_t leastAlpha(const std::shared_ptr<const bozo::render::Texture> &texture){
        auto &entry=leastAlphas[texture.get()];
        if(entry.texture.lock()==texture)return entry.least;
        if(leastAlphas.size()>4096)std::erase_if(leastAlphas,[&](const auto &e){return e.first!=texture.get() && e.second.texture.expired();});
        auto &fresh=leastAlphas[texture.get()];fresh.texture=texture;
        fresh.least=texture->rgba.empty()?0u:0xffu;   // no texels to read (compressed): anything
        for(uint32_t c:texture->rgba)fresh.least=std::min(fresh.least,c>>24);
        return fresh.least;
    }
    // Whether every pixel this batch covers gets alpha 1.0 (0x80 or more, as the image holds it).
    bool writesFullAlpha(const vp2s::NativeModelBatch &batch){
        const auto &m=batch.material;uint32_t vertex=0xff;
        for(const auto &v:batch.vertices)vertex=std::min(vertex,v.rgba>>24);
        if(!(m.textured && batch.texture && m.textureAlpha))return vertex>=0x80;
        if(m.textureFunction!=bozo::render::Material::TextureFunction::Modulate || m.imageProcessing)return false;
        return vertex>=0x80 && leastAlpha(batch.texture)>=0x80;
    }
    // The scene's batches held back for image 13. Drawn once the solid scene's depth is complete, only the surface in front
    // passes the depth test, so a solid batch of alpha 1.0 over an image that is 1.0 everywhere needs no draw at all: most
    // of a cave's batches (issue #37).
    // Each is drawn over the vertices its own draw already put in the frame: copied, they were a tenth of a group shot's work.
    struct HeldAlpha{bozo::render::Material material;std::array<float,16> matrix;std::shared_ptr<const bozo::render::Texture> texture;uint32_t first,count;};
    std::vector<HeldAlpha> filterAlphaHeld;uint64_t filterAlphaPublish=~0ull;
    std::vector<uint32_t> drawnFirst;   // drawModelBatches: where each batch's vertices begin in the frame (~0: drawn with others)
    bool filterAlphaFull=false;   // image 13 held 1.0 everywhere when the held batches began
    void flushFilterAlpha(){
        auto &renderer=bozo::render::Renderer::instance();
        if(renderer.publishes()!=filterAlphaPublish)filterAlphaHeld.clear();   // another frame: image 13 starts afresh in it
        for(const auto &batch:filterAlphaHeld){auto m=batch.material;
            m.target=kFilterAlpha;m.targetWidth=m.targetHeight=0;m.frameDepth=true;m.depthWrite=false;m.alphaBlend=true;
            m.blend=bozo::render::Material::Blend::Alpha;m.gsBlend=true;m.blendA=2;m.blendB=2;m.blendC=0;m.blendD=2;m.colourMask=0xFu;m.fog=false;
            if(batch.texture && !m.tex0)m.tex0=batch.texture->key?batch.texture->key:uint64_t(reinterpret_cast<uintptr_t>(batch.texture.get()));   // as drawTextured
            renderer.drawRange(m,batch.matrix.data(),batch.first,batch.count,batch.texture);}
        if(!filterAlphaHeld.empty())filterAlphaFull=false;
        filterAlphaHeld.clear();
    }
    void mirrorFilterAlpha(const vp2s::NativeModelSubmission &submission){
        if(!filterRunning() || scene.offscreenTarget())return;
        if(filterAlphaFrame!=native.framesEnded()){filterAlphaFrame=native.framesEnded();filterAlphaHeld.clear();solidFrameImage(kFilterAlpha);filterAlphaFull=true;
            filterAlphaPublish=bozo::render::Renderer::instance().publishes();}
        static const bool all=VP2S_ENV("VP2S_BOZO_FILTER_ALPHA_ALL")!=nullptr;   // comparison only: every batch, at once
        for(size_t i=0;i<submission.batches.size();++i){const auto &batch=submission.batches[i];
            const auto &m=batch.material;if(batch.vertices.empty())continue;
            if(!all && filterAlphaFull && m.depthTest && m.depthWrite && !m.alphaBlend && writesFullAlpha(batch))continue;
            uint32_t first=i<drawnFirst.size()?drawnFirst[i]:~0u;
            if(first==~0u){auto &renderer=bozo::render::Renderer::instance();first=renderer.builtVertices();
                std::copy(batch.vertices.begin(),batch.vertices.end(),renderer.appendVertices(uint32_t(batch.vertices.size())));}
            filterAlphaHeld.push_back({m,batch.matrix,batch.texture,first,uint32_t(batch.vertices.size())});
            // One that leaves no depth does not hide what the scene draws behind it later: in its turn.
            if(all || !m.depthTest || !m.depthWrite)flushFilterAlpha();
        }
    }
    // Spell-cast trail 1545f0 (native_trail.h). The frame's GS alpha is 0x80 everywhere for it (G 1, alpha 1.0): on the GS
    // every scene draw sets FBA, the cast's particles included (PCSX2 dump of a battle 0x8f Heal cast: FBA_1 is 0 only
    // for the frame clear and the trail's own passes), so nothing reaches the trail. Images 14 / 15 alternate as the trail
    // image, so last frame's stays readable.
    static constexpr uint8_t kTrailImages=14;
    unsigned trailCurrent=0;bool trailHeld=false;
    void trailQuad(const bozo::render::Material &material,uint32_t colour){
        const auto target=scene.frameTarget();if(!target)throw std::runtime_error("native trail has no frame");
        const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};const float xy[6][2]={{0,0},{1,0},{0,1},{1,0},{1,1},{0,1}};
        bozo::render::Vertex vertices[6];for(unsigned i=0;i<6;++i){auto &v=vertices[i];v.x=2048-target->displayWidth()/2+xy[i][0]*target->displayWidth();
            v.y=2048-target->height/2+xy[i][1]*target->height;v.u=xy[i][0];v.v=xy[i][1];v.rgba=colour;}
        bozo::render::Renderer::instance().draw(material,identity,vertices,6);
    }
    // An image as large as the frame, filled with G 1 and alpha 1.0: the frame's GS alpha where every draw set FBA.
    void solidFrameImage(uint8_t image,bozo::render::Material::Blend blend=bozo::render::Material::Blend::Opaque){
        bozo::render::Material m;m.textured=false;m.depthTest=false;m.depthWrite=false;m.alphaBlend=false;m.blend=blend;
        m.target=image;m.frameDepth=true;trailQuad(m,0x80008000u);
    }
    void drawNativeTrail(const vp2s::NativeTrail &t)override{flushDeferredModels();
        static const bool skipTrail=VP2S_ENV("VP2S_BOZO_TRAIL_SKIP")!=nullptr;   // diagnostic comparison only
        if(skipTrail)return;
        using Material=bozo::render::Material;
        const auto target=scene.frameTarget();
        if(!target || scene.offscreenTarget() || target->width!=t.frameWidth || target->height!=t.frameHeight)
            throw std::runtime_error("native trail has no matching frame");
        auto &renderer=bozo::render::Renderer::instance();
        const uint8_t from=uint8_t(kTrailImages+trailCurrent),to=uint8_t(kTrailImages+(trailCurrent^1u));
        renderer.setTargetSize(from,uint16_t(t.width),uint16_t(t.height));renderer.setTargetSize(to,uint16_t(t.width),uint16_t(t.height));
        const auto image=[&](uint8_t source,uint8_t into){Material m;m.textured=false;m.fromFrame=1;m.source=source;m.target=into;m.depthTest=false;m.depthWrite=false;
            m.clampU=m.clampV=true;m.alphaBlend=true;m.blend=Material::Blend::Alpha;m.gsBlend=true;
            if(into==from || into==to){m.targetWidth=uint16_t(t.width);m.targetHeight=uint16_t(t.height);}return m;};
        const auto gs=[](Material &m,uint8_t a,uint8_t b,uint8_t c,uint8_t d,uint8_t fix){m.blendA=a;m.blendB=b;m.blendC=c;m.blendD=d;m.blendFix=fix;};
        // 1. The image onto itself (the new one, last frame's as the source): colour kept, alpha * decay / 0x80.
        // A cast's first frame clears it: the new image is cleared when this frame first draws into it.
        if(trailHeld && !t.clear){auto m=image(from,to);m.nearest=true;gs(m,0,2,2,2,0x80);trailQuad(m,0x808080u|uint32_t(t.decay)<<24);}
        // The frame with its GS alpha (image 1, scratch within this draw): colour copied, then alpha 1.0.
        {auto m=image(0,1);m.frameDepth=true;m.gsBlend=false;m.alphaBlend=false;m.blend=Material::Blend::Opaque;m.nearest=true;trailQuad(m,0x80808080u);
         solidFrameImage(1,Material::Blend::AlphaOnly);}
        // 2. The frame shrunk into the image where its alpha is below 0x80: Cs + Cd * gain, alpha the frame's.
        {auto m=image(1,to);m.alphaTest=true;m.alphaFunc=Material::AlphaFunc::Less;m.alphaRef=0x80;gs(m,1,2,2,0,t.gain);trailQuad(m,0x80808080u);}
        // 3. The image over the frame (colour only; the frame keeps its coverage alpha) where its alpha is above 0 and
        //    the frame's GS alpha is >= 0x80 (DATE): scratch image 2's G is 1 there, everywhere.
        {solidFrameImage(2);
         auto m=image(to,0);gs(m,0,1,0,1,0);m.alphaTest=true;m.alphaFunc=Material::AlphaFunc::Greater;m.alphaRef=0;m.colourMask=7;
         auto mask=std::make_shared<Material::ImageProcessing>();mask->alphaSource=2;mask->alphaScale=1;m.imageProcessing=mask;
         trailQuad(m,0x808080u|uint32_t(t.opacity)<<24);}
        // Diagnostic only: VP2S_BOZO_DEBUG_TRAIL=1 / 2 / 14 shows that image over the frame (14: this frame's trail image).
        if(const char *show=VP2S_ENV("VP2S_BOZO_DEBUG_TRAIL")){const auto which=uint8_t(std::atoi(show));
            auto m=image(which==14?to:which,0);m.gsBlend=false;m.alphaBlend=false;m.blend=Material::Blend::Opaque;m.nearest=true;trailQuad(m,0x80808080u);}
        trailCurrent^=1u;trailHeld=true;
        if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES"))std::fprintf(stderr,"[vp2s:trail] native object=%x decay=%02x gain=%02x opacity=%02x image=%u frame=%llu\n",
            t.object,t.decay,t.gain,t.opacity,unsigned(to),static_cast<unsigned long long>(native.framesEnded()));
    }
    vp2s::NativeModels models{std::filesystem::path(VP2S_IMAGES).parent_path()/"meshes"};
    vp2s::NativeFrameCopies frameCopies;
    vp2s::NativeFrameCopies &nativeFrameCopies()override{return frameCopies;}
    void drawNativeFrameCopy(const vp2s::NativeFrameCopy &copy)override{flushDeferredModels();vp2s::drawFrameCopy(copy);
        if(VP2S_ENV("VP2S_BOZO_TRACE_ORDER"))std::fprintf(stderr,"[vp2s:order] frame %llu copy %x\n",static_cast<unsigned long long>(native.framesEnded()),copy.object);}
    vp2s::NativeDofs dofs;
    vp2s::NativeDofs &nativeDofs()override{return dofs;}
    void drawNativeDof(const vp2s::NativeDof &effect)override{
        flushDeferredModels();
        if(VP2S_ENV("VP2S_BOZO_TRACE_ORDER"))std::fprintf(stderr,"[vp2s:order] frame %llu dof %x gain %g blocks %zu\n",static_cast<unsigned long long>(native.framesEnded()),effect.object,effect.gain,effect.blocks.size());
        static const unsigned long long traceFrom=[]{const char *v=VP2S_ENV("VP2S_BOZO_TRACE_DOF");return v?std::strtoull(v,nullptr,10):~0ull;}();
        if(native.framesEnded()>=traceFrom)
            std::fprintf(stderr,"[vp2s:dof] frame=%llu size=%ux%u gain=%g blocks=%zu glowA=%d thr=%g weight=%g taps=%zu work=%ux%u gains=%g/%g/%g glareB=%d thr=%g in=%g out=%g work=%u rows=%u rotations=%zu\n",
                static_cast<unsigned long long>(native.framesEnded()),effect.width,effect.height,effect.gain,effect.blocks.size(),effect.glowA,effect.glowThreshold*255.f,effect.glowWeight*128.f,
                effect.glowTaps.size(),effect.glowWidth,effect.glowHeight,effect.glowLevelGain,effect.glowHorizontal,effect.glowVertical,effect.glareB,effect.glareThreshold*255.f,effect.glareIn,effect.glareOut*128.f,effect.glareWork,effect.glareRows,effect.glareCorners.size());
        if(VP2S_ENV("VP2S_BOZO_DOF_SKIP"))return;   // diagnostic: the scene before the DOF chain (GS dump comparisons)
        vp2s::drawDof(effect);}
    void drawNativeHaze(const vp2s::NativeHaze &haze)override{flushDeferredModels();vp2s::drawHaze(haze);
        if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES"))std::fprintf(stderr,"[vp2s:haze] native object=%x vertices=%zu frame=%llu\n",haze.object,haze.vertices.size(),static_cast<unsigned long long>(native.framesEnded()));}
    void drawNativeMapPanel(const vp2s::NativeMapPanel &panel)override{flushDeferredModels();const auto frame=scene.frameTarget();
        if(!frame){vp2s::drawMapPanel(panel);return;}
        // Widescreen: the minimap's panel moves with its corner; grown to the whole frame (R2's overall map) it reaches the
        // shown width.
        const auto box=vp2s::uiBox(panel.vertices.data(),panel.vertices.size());
        const auto place=vp2s::uiShift(vp2s::uiAnchors().mapPanel(box,frame->width,frame->displayWidth()));
        vp2s::drawMapPanel(panel,place.data());}
    // A scene SCISSOR (class 1597e0) clips every later draw of the frame, as on the GS; earlier deferred models
    // are drawn first, and the next native frame starts unclipped.
    void setNativeSceneClip(const vp2s::NativeSceneClip &clip)override{flushDeferredModels();const auto target=scene.frameTarget();
        const float originX=2048.f-float(target->width/2),originY=2048.f-float(target->height/2);const auto &r=clip.rect;
        if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES"))std::fprintf(stderr,"[vp2s:scissor] %d,%d..%d,%d on %.0fx%.0f\n",int(r[0]),int(r[1]),int(r[2]),int(r[3]),target->width,target->height);
        sceneClip={originX+float(r[0]),originY+float(r[1]),originX+float(r[2]+1),originY+float(r[3]+1)};sceneClipBox={};
        if(r[0]<=0 && float(r[2]+1)>=target->width){sceneClip[0]=std::min(sceneClip[0],2048.f-target->displayWidth()/2);sceneClip[2]=std::max(sceneClip[2],2048.f+target->displayWidth()/2);}
        else if(target->displayWidth()!=target->width){auto &box=sceneClipBox;box.add(sceneClip[0],sceneClip[1]);box.add(sceneClip[2],sceneClip[3]);   // a panel's (the field map's)
            const float dx=vp2s::uiAnchors().shifts({box},target->width,target->displayWidth())[0].dx;sceneClip[0]+=dx;sceneClip[2]+=dx;}
        bozo::render::Renderer::instance().setClip(sceneClip[0],sceneClip[1],sceneClip[2],sceneClip[3]);}
    std::array<float,4> sceneClip{};   // the scene SCISSOR in force (x1 <= x0: none)
    vp2s::UiBox sceneClipBox;          // widescreen: a partial one's rectangle as the game set it (a panel's)
    vp2s::NativeFeedbackCopies feedbackCopies;
    vp2s::NativeFeedbackCopies &nativeFeedbackCopies()override{return feedbackCopies;}
    void drawNativeFeedbackCopy(const vp2s::NativeFeedbackCopy &copy)override{flushDeferredModels();vp2s::drawFeedbackCopy(copy);}
    vp2s::NativeModels &nativeModels()override{return models;}
    // Models composed by a shadow owner wait for the owner's shadow pass (see
    // NativeModelSubmission::deferUntil); any other draw or a frame boundary
    // draws them first, so nothing else changes order.
    std::vector<vp2s::NativeModelSubmission> deferredModels;uint32_t deferredOwner=0;
    // This picture's surfaces outside every shadow (nativeShadowExclusions), drawn so far.
    std::vector<vp2s::NativeModelBatch> shadowExclusions;size_t shadowExclusionsUsed=0;uint64_t shadowExclusionsPicture=0;
    // Frame rates above the game's: each one's model, that model's occurrence in the picture and its batch, so it is
    // drawn between two game frames where its model is (user 2026-12-15: a shadow over Alicia's face while she moved,
    // her face drawn between the frames and its footprint where the older frame had it).
    struct ExclusionKey{uint32_t object=0,occurrence=0;};
    std::vector<ExclusionKey> shadowExclusionKeys;std::vector<uint32_t> shadowExclusionSources;
    void excludeFromShadows(const vp2s::NativeModelSubmission &s){
        const auto target=scene.frameTarget();if(!target)return;
        if(shadowExclusionsPicture!=target->picture){shadowExclusionsUsed=0;shadowExclusionsPicture=target->picture;}
        const size_t before=shadowExclusionsUsed;
        vp2s::nativeShadowExclusions(s,shadowExclusions,shadowExclusionsUsed,&shadowExclusionSources);
        const auto seen=keyPicture==target->picture?keyOccurrences.find(s.object):keyOccurrences.end();
        const ExclusionKey key{s.object,seen!=keyOccurrences.end() && seen->second?seen->second-1:0};   // drawModelBatches counted it
        shadowExclusionKeys.resize(std::max(shadowExclusionKeys.size(),shadowExclusionsUsed));
        for(size_t e=before;e<shadowExclusionsUsed;++e)shadowExclusionKeys[e]=key;}
    // The engine maps every target through the main screen rectangle; an offscreen target's GS window (its own size,
    // centred on 2048) is remapped onto that rectangle: x' = main origin + (x - target origin) * main / target size.
    std::array<float,4> offscreenRemap(const vp2s::NativeDrawTarget &t)const{
        const auto main=scene.frameTarget();if(!main)throw std::runtime_error("native offscreen target has no main frame");
        const float kx=main->displayWidth()/float(t.width),ky=main->height/float(t.height);
        return {kx,ky,(2048.f-float(main->displayWidth()/2))-(2048.f-float(t.width/2))*kx,(2048.f-float(main->height/2))-(2048.f-float(t.height/2))*ky};}
    // Widescreen: a camera placed off the frame's centre (+244, the field map's) draws a 2D view, anchored as UI by its centre.
    // Widescreen: an effect laid out on the game's frame (a copy of the whole picture, a fade across it) stretched to the shown width.
    std::array<float,16> frameStretch(){const auto t=scene.frameTarget();vp2s::UiPlace p;if(t && t->displayWidth()>t->width)p.scale=t->displayWidth()/t->width;return vp2s::uiShift(p);}
    float placedViewShift(uint32_t object){
        const auto frame=scene.frameTarget();if(!frame || frame->displayWidth()==frame->width)return 0;
        const auto camera=scene.camera(object);if(!camera || (camera->centre[0]==2048.f && camera->centre[1]==2048.f))return 0;
        // Its panel's scissor when one is set (the view moves with its panel), else its centre.
        vp2s::UiBox box=sceneClipBox;if(box.empty())box.add(camera->centre[0],camera->centre[1]);
        return vp2s::uiAnchors().shifts({box},frame->width,frame->displayWidth())[0].dx;}
    // Frames drawn between the game's (frame rate above the game's): each model batch keyed by the game object, which
    // time this picture it is drawn and the batch, so the renderer finds it in the next game frame and draws it between
    // the two frames' matrices. Keys only serve that: the picture itself does not change.
    std::unordered_map<uint32_t,uint32_t> keyOccurrences;uint64_t keyPicture=~0ull;
    struct ModelKeys{~ModelKeys(){bozo::render::Renderer::instance().setKey(0);}};
    uint64_t keyModelBatch(uint32_t object,uint32_t occurrence,uint32_t batch){
        uint64_t k=(uint64_t(object)<<32)^(uint64_t(occurrence)<<20)^batch;k^=k>>29;k*=0x9e3779b97f4a7c15ull;k^=k>>32;
        bozo::render::Renderer::instance().setKey(k|1);return k|1;}   // its own base: each batch has its own matrix (a limb, a part)
    std::vector<uint64_t> poseIds;
    // A keyed batch: a skinned one with its triangles tracked, so its pose is drawn between the two frames too. With the
    // camera alone between them a character held each pose for two pictures and jumped against the scenery (issue 24).
    void drawKeyed(uint64_t key,const vp2s::NativeModelBatch &batch,const bozo::render::Material &material,const float *matrix){
        if(!key || batch.triangles.empty() || batch.triangles.size()*3!=batch.vertices.size()){
            drawTextured(material,matrix,batch.vertices.data(),batch.vertices.size(),batch.texture);return;}
        poseIds.resize(batch.triangles.size());
        for(size_t t=0;t<poseIds.size();++t)poseIds[t]=batch.triangles[t]?(key^(uint64_t(batch.triangles[t])*0x9e3779b97f4a7c15ull))|1:0;
        auto m=material;const auto &texture=batch.texture;
        if(texture && !m.tex0)m.tex0=texture->key?texture->key:uint64_t(reinterpret_cast<uintptr_t>(texture.get()));
        bozo::render::Renderer::instance().drawTracked(m,matrix,batch.vertices.data(),uint32_t(batch.vertices.size()),texture,poseIds.data());}
    void drawModelBatches(const vp2s::NativeModelSubmission &submission){
        const ModelKeys unkey;uint32_t occurrence=0,batchIndex=0;vp2s::setNativePoseTracking(bozo::render::Renderer::instance().frameRate()!=0);
        if(const auto t=scene.frameTarget();t && bozo::render::Renderer::instance().frameRate()!=0){
            if(keyPicture!=t->picture){keyOccurrences.clear();keyPicture=t->picture;}occurrence=keyOccurrences[submission.object]++;}
        const bool keyed=submission.object && bozo::render::Renderer::instance().frameRate()!=0 && !scene.offscreenTarget();
        uint64_t batchKey=0;
        // By the piece, not its place in the list: a mesh with nothing in view leaves the list, and every later one was
        // then drawn between its own matrix and its neighbour's (issue 24).
        const auto key=[&](const vp2s::NativeModelBatch &b,uint32_t layer=0){const uint32_t index=batchIndex++;
            if(keyed)batchKey=keyModelBatch(submission.object,occurrence,layer|(b.part!=~0u?0x10000000u|b.part:index));};
        const auto &offscreen=scene.offscreenTarget();const float uiDx=offscreen?0.f:placedViewShift(submission.camera);
        if(const auto t=scene.frameTarget();!offscreen && t && t->displayWidth()>t->width)for(const auto &batch:submission.batches)if(batch.backdrop){
            key(batch,0x20000000u);constexpr float kBackdrop=4;   // the sky's lower edge at the picture's sides from near its middle
            auto m=batch.matrix;for(unsigned j=0;j<4;++j)m[4*j]=kBackdrop*m[4*j]+2048.f*(1-kBackdrop)*m[4*j+3];
            auto material=batch.material;material.depthWrite=false;
            drawTextured(material,m.data(),batch.vertices.data(),batch.vertices.size(),batch.texture);}
        const float wide=[&]{const auto t=scene.frameTarget();return !offscreen && t && t->displayWidth()>t->width?t->displayWidth()/t->width:1.f;}();
        drawnFirst.clear();
        for(const auto &batch:submission.batches){
            key(batch);drawnFirst.push_back(bozo::render::Renderer::instance().builtVertices());
            if(!offscreen){
                if(batch.stretch && wide!=1){auto m=batch.matrix;for(unsigned j=0;j<4;++j)m[4*j]=wide*m[4*j]+2048.f*(1-wide)*m[4*j+3];
                    drawTextured(batch.material,m.data(),batch.vertices.data(),batch.vertices.size(),batch.texture);continue;}
                static const bool noExtend=VP2S_ENV("VP2S_BOZO_DEBUG_NO_EXTEND")!=nullptr;   // diagnostic: panels drawn as on 4:3
                if(batch.extend && wide!=1 && !batch.vertices.empty() && !noExtend){
                    // Stretched about the frame's centre and U scaled back about its middle: the same picture where it
                    // was, the clamped edge columns past it.
                    auto m=batch.matrix;for(unsigned j=0;j<4;++j)m[4*j]=wide*m[4*j]+2048.f*(1-wide)*m[4*j+3];
                    float u0=batch.vertices[0].u,u1=u0;for(const auto &v:batch.vertices){u0=std::min(u0,v.u);u1=std::max(u1,v.u);}
                    const float middle=(u0+u1)/2;auto vertices=batch.vertices;for(auto &v:vertices)v.u=middle+(v.u-middle)*wide;
                    auto material=batch.material;material.clampU=true;drawnFirst.back()=~0u;   // other vertices
                    drawTextured(material,m.data(),vertices.data(),vertices.size(),batch.texture);continue;}
                if(uiDx){auto m=batch.matrix;for(unsigned j=0;j<4;++j)m[4*j]+=uiDx*m[4*j+3];   // widescreen: a placed 2D view's anchor
                    drawTextured(batch.material,m.data(),batch.vertices.data(),batch.vertices.size(),batch.texture);continue;}
                drawKeyed(batchKey,batch,batch.material,batch.matrix.data());continue;}
            vp2s::noteOffscreenCamera(submission.camera);
            auto material=batch.material;material.target=offscreen->image;material.targetWidth=uint16_t(offscreen->width);material.targetHeight=uint16_t(offscreen->height);
            if(material.fromFrame && material.source==offscreen->image)throw std::runtime_error("native offscreen target samples itself");
            const auto r=offscreenRemap(*offscreen);auto m=batch.matrix;
            for(unsigned j=0;j<4;++j){m[4*j]=r[0]*m[4*j]+r[2]*m[4*j+3];m[4*j+1]=r[1]*m[4*j+1]+r[3]*m[4*j+3];}
            drawTextured(material,m.data(),batch.vertices.data(),batch.vertices.size(),batch.texture);
        }
    }
    // 153880's chain: its clear (one colour and Z over the whole target, no test), then later draws clipped to its inset.
    void beginNativeDrawTarget(const vp2s::NativeDrawTarget &selected)override{flushDeferredModels();
        auto t=selected;t.image=captureFades.capture(t.object);captureFades.pendingCopy(t.object);
        scene.beginOffscreen(t);const auto r=offscreenRemap(t);const auto main=scene.frameTarget();
        auto &renderer=bozo::render::Renderer::instance();renderer.setTargetSize(t.image,uint16_t(t.width),uint16_t(t.height));
        // The clear writes its colour's alpha too (GS: the frame takes As; a CT16 target keeps A = As >= 0x80): with
        // the opaque default (alpha 1) every cleared texel of the target sampled later (Coriander's 'sPlM' leaves) was opaque black.
        bozo::render::Material m;m.textured=false;m.directColour=true;m.alphaBlend=false;m.blend=bozo::render::Material::Blend::Opaque;
        m.alphaTest=false;m.frameAlpha=true;m.depthTest=false;m.depthWrite=true;m.target=t.image;m.targetWidth=uint16_t(t.width);m.targetHeight=uint16_t(t.height);
        const float x0=2048.f-float(main->displayWidth()/2),y0=2048.f-float(main->height/2),x1=x0+main->displayWidth(),y1=y0+main->height,z=float(t.clearDepth);
        const bozo::render::Vertex v[6]={{.x=x0,.y=y0,.z=z,.rgba=t.clearColour},{.x=x1,.y=y0,.z=z,.rgba=t.clearColour},{.x=x0,.y=y1,.z=z,.rgba=t.clearColour},
            {.x=x1,.y=y0,.z=z,.rgba=t.clearColour},{.x=x1,.y=y1,.z=z,.rgba=t.clearColour},{.x=x0,.y=y1,.z=z,.rgba=t.clearColour}};
        const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
        renderer.clearClip();renderer.draw(m,identity,v,6);
        const float ox=2048.f-float(t.width/2),oy=2048.f-float(t.height/2);
        renderer.setClip(r[0]*(ox+float(t.clip[0]))+r[2],r[1]*(oy+float(t.clip[1]))+r[3],r[0]*(ox+float(t.clip[2]+1))+r[2],r[1]*(oy+float(t.clip[3]+1))+r[3]);
    }
    void endNativeDrawTarget()override{
        if(!deferredModels.empty())throw std::runtime_error("native offscreen target ends with deferred models");
        scene.endOffscreen();auto &renderer=bozo::render::Renderer::instance();
        if(sceneClip[2]>sceneClip[0])renderer.setClip(sceneClip[0],sceneClip[1],sceneClip[2],sceneClip[3]);else renderer.clearClip();
    }
    // `model`: before a scene model's draw; any other draw may write depth over the batches held for the glow's alpha.
    void flushDeferredModels(bool model=false){
        // Every native draw but a plain model's (drawNativeModel) passes here first: none is ported into an offscreen target.
        if(scene.offscreenTarget())throw std::runtime_error("unported native draw into an offscreen target");
        for(const auto &s:deferredModels){drawModelBatches(s);mirrorFilterAlpha(s);excludeFromShadows(s);}
        deferredModels.clear();deferredOwner=0;
        if(!model)flushFilterAlpha();
    }
    void drawNativeModel(const vp2s::NativeModelSubmission &submission)override{
        // Diagnostic only: VP2S_BOZO_DEBUG_BLEND_AD=<ALPHA byte, hex> draws that blend form's model batches as their
        // destination alpha (white times Ad, the frame's alpha kept): the Ad those passes blend by, against a GS dump's.
        // VP2S_BOZO_DEBUG_BLEND_SKIP=<ALPHA byte, hex> drops them.
        static const int blendAd=[]{const char *v=VP2S_ENV("VP2S_BOZO_DEBUG_BLEND_AD");return v?int(std::strtoul(v,nullptr,16)):-1;}();
        static const int blendSkip=[]{const char *v=VP2S_ENV("VP2S_BOZO_DEBUG_BLEND_SKIP");return v?int(std::strtoul(v,nullptr,16)):-1;}();
        // VP2S_BOZO_DEBUG_BATCHES=<hex object>:<first>-<last>: that object draws only those batches.
        static const std::array<uint32_t,3> only=[]{const char *v=VP2S_ENV("VP2S_BOZO_DEBUG_BATCHES");std::array<uint32_t,3> r{0,0,0};
            if(v){char *e;r[0]=uint32_t(std::strtoul(v,&e,16));if(*e==':'){r[1]=uint32_t(std::strtoul(e+1,&e,10));r[2]=*e=='-'?uint32_t(std::strtoul(e+1,nullptr,10)):r[1];}}return r;}();
        static const bool vertexAlpha=VP2S_ENV("VP2S_BOZO_DEBUG_VERTEX_ALPHA")!=nullptr;
        if((only[0] && only[0]==submission.object) || blendAd>=0 || blendSkip>=0 || vertexAlpha){auto copy=submission;
            if(only[0] && only[0]==submission.object){copy.batches.clear();
                for(size_t i=only[1];i<=only[2] && i<submission.batches.size();++i)copy.batches.push_back(submission.batches[i]);}
            std::erase_if(copy.batches,[&](auto &bt){auto &m=bt.material;
                const int form=m.gsBlend?int(m.blendA|m.blendB<<2|m.blendC<<4|m.blendD<<6):-2;if(form==blendSkip)return true;
                if(form==blendAd){m.textured=false;m.directColour=true;m.fog=false;m.blendA=0;m.blendB=2;m.blendC=1;m.blendD=2;m.colourMask=7;
                    for(auto &vx:bt.vertices)vx.rgba=0xffffffffu;}
                // VP2S_BOZO_DEBUG_VERTEX_ALPHA=<0..255>: the other batches' vertex alpha replaced (arithmetic checks).
                else if(static const int va=[]{const char *v=VP2S_ENV("VP2S_BOZO_DEBUG_VERTEX_ALPHA");return v?std::atoi(v):-1;}();va>=0)
                    {for(auto &vx:bt.vertices)vx.rgba=(vx.rgba&0xffffffu)|uint32_t(va)<<24;
                        if(VP2S_ENV("VP2S_BOZO_DEBUG_TEXTURE_ALPHA_OFF"))m.textureAlpha=false;
                        if(VP2S_ENV("VP2S_BOZO_DEBUG_FOG_OFF"))m.fog=false;}
                return false;});
            drawNativeModelChecked(copy);return;}
        // Widescreen: batches that sample the screen copy (image 5) or the frame presented last take U over the shown width
        // (previousFrameUv). Their U is the game frame's x over its width (fitted in 11 scenes: puddles, the forest
        // distortion layer, crystals; e.g. u = (x - 1792) / 512). Taken as it was, the Solde puddles (procedural class
        // 152d50) showed the picture stretched 4/3 about the centre and cut at u = 1, where the 4:3 frame ends.
        if(const auto frame=scene.frameTarget();frame && frame->displayWidth()>frame->width && std::any_of(submission.batches.begin(),submission.batches.end(),samplesShownFrame)){
            auto copy=submission;for(auto &bt:copy.batches)if(samplesShownFrame(bt))previousFrameUv(bt.vertices.data(),bt.vertices.size());
            drawNativeModelChecked(copy);return;}
        drawNativeModelChecked(submission);
    }
    static bool samplesShownFrame(const vp2s::NativeModelBatch &bt){
        return bt.material.fromFrame && (bt.material.source==5 || bt.material.source==bozo::render::Material::kPreviousFrame);}
    void drawNativeModelChecked(const vp2s::NativeModelSubmission &submission){
        // Diagnostic only: VP2S_BOZO_DEBUG_HIDE_MODELS=hex[,hex...] skips those model objects' draws (comparisons).
        static const std::set<uint32_t> hidden=[]{std::set<uint32_t> h;if(const char *v=VP2S_ENV("VP2S_BOZO_DEBUG_HIDE_MODELS"))
            for(const char *p=v;*p;){char *e;const auto x=uint32_t(std::strtoul(p,&e,16));if(e==p)break;h.insert(x);p=*e==','?e+1:e;}return h;}();
        if(!hidden.empty() && hidden.contains(submission.object))return;
        // VP2S_BOZO_TRACE_OBJECTS_AT=<frame>: each submission at that frame, in draw order (object, batches, blend forms).
        if(static const unsigned long long objectsAt=[]{const char *v=VP2S_ENV("VP2S_BOZO_TRACE_OBJECTS_AT");return v?std::strtoull(v,nullptr,10):~0ull;}();
           native.framesEnded()==objectsAt){std::string forms;size_t verts=0;
            for(const auto &bt:submission.batches){verts+=bt.vertices.size();const auto &m=bt.material;
                forms+=std::format(" {:02x}{}",m.gsBlend?unsigned(m.blendA|m.blendB<<2|m.blendC<<4|m.blendD<<6):0xffu,m.textured?"t":"");}
            std::fprintf(stderr,"[vp2s:object] frame %llu object %x batches %zu tris %zu forms%s\n",objectsAt,submission.object,submission.batches.size(),verts/3,forms.c_str());}
        // VP2S_BOZO_DEBUG_ONLY_MODELS=hex[,hex...]: only those objects draw (every native model, particle and procedural draw).
        static const std::set<uint32_t> onlyObjects=[]{std::set<uint32_t> h;if(const char *v=VP2S_ENV("VP2S_BOZO_DEBUG_ONLY_MODELS"))
            for(const char *p=v;*p;){char *e;const auto x=uint32_t(std::strtoul(p,&e,16));if(e==p)break;h.insert(x);p=*e==','?e+1:e;}return h;}();
        if(!onlyObjects.empty() && !onlyObjects.contains(submission.object))return;
        // Diagnostic only: VP2S_BOZO_TRACE_BLEND=1 prints the first uses of each GS blend form (A B C D) by model batches.
        if(static const bool traceBlend=VP2S_ENV("VP2S_BOZO_TRACE_BLEND")!=nullptr;traceBlend){static std::map<unsigned,unsigned> seen;
            for(const auto &bt:submission.batches)if(bt.material.gsBlend){const unsigned form=bt.material.blendA|bt.material.blendB<<2|bt.material.blendC<<4|bt.material.blendD<<6;
                if(seen[form]++<3)std::fprintf(stderr,"[vp2s:blend] frame %llu object %x ALPHA %02x textured %d verts %zu\n",static_cast<unsigned long long>(native.framesEnded()),
                    submission.object,form,int(bt.material.textured),bt.vertices.size());}}
        // VP2S_BOZO_DEBUG_DUMP_FRAME=<frame>: dump at that frame instead of the object's first submission.
        static const unsigned long long dumpFrame=[]{const char *v=VP2S_ENV("VP2S_BOZO_DEBUG_DUMP_FRAME");return v?std::strtoull(v,nullptr,10):0ull;}();
        if(const char *v=VP2S_ENV("VP2S_BOZO_DEBUG_DUMP_MODEL");v && std::strtoul(v,nullptr,16)==submission.object &&
           (!dumpFrame || native.framesEnded()==dumpFrame)){static int once=0;if(once++<1)
            for(size_t i=0;i<submission.batches.size();++i){const auto &bt=submission.batches[i];std::set<uint32_t> c;for(const auto &vx:bt.vertices)if(c.size()<12)c.insert(vx.rgba);
                std::string t;for(auto x:c)t+=std::format(" {:08x}",x);
                std::fprintf(stderr,"[vp2s:dump] batch %zu verts %zu textured %d blend %d gs %d %u%u%u%u alphaTest %d fog %d rgba%s\n",i,bt.vertices.size(),bt.material.textured,int(bt.material.blend),
                    bt.material.gsBlend,bt.material.blendA,bt.material.blendB,bt.material.blendC,bt.material.blendD,bt.material.alphaTest,bt.material.fog,t.c_str());}}
        // Diagnostic only: VP2S_BOZO_DEBUG_COLOUR_STATS=<frame> prints each model batch's vertex colour means (0x80 neutral)
        // at that frame, to compare scene lighting with a GS dump's vertex RGBAQ.
        // A range FROM-TO prints every frame in it.
        static const std::pair<unsigned long long,unsigned long long> statsFrames=[]{const char *v=VP2S_ENV("VP2S_BOZO_DEBUG_COLOUR_STATS");if(!v)return std::pair{~0ull,0ull};
            char *e=nullptr;const auto a=std::strtoull(v,&e,10);return std::pair{a,e && *e=='-'?std::strtoull(e+1,nullptr,10):a};}();
        if(native.framesEnded()>=statsFrames.first && native.framesEnded()<=statsFrames.second)
            for(size_t i=0;i<submission.batches.size();++i){const auto &bt=submission.batches[i];double s[4]={},fogSum=0;
                for(const auto &vx:bt.vertices){for(unsigned k=0;k<4;++k)s[k]+=(vx.rgba>>(8*k))&255;fogSum+=vx.fog;}
                const double n=std::max<size_t>(1,bt.vertices.size());
                std::fprintf(stderr,"[vp2s:colours] object %x batch %zu verts %zu textured %d fog %d mean %.1f %.1f %.1f %.1f fogmean %.1f\n",submission.object,i,bt.vertices.size(),
                    int(bt.material.textured),int(bt.material.fog),s[0]/n,s[1]/n,s[2]/n,s[3]/n,255*fogSum/n);
                // VP2S_BOZO_DEBUG_COLOUR_VERTS=<hex object>: that object's vertex colours, in order.
                if(const char *v=VP2S_ENV("VP2S_BOZO_DEBUG_COLOUR_VERTS");v && (!std::strcmp(v,"all") || std::strtoul(v,nullptr,16)==submission.object)){
                    std::string t;const auto &M=bt.matrix;
                    for(const auto &vx:bt.vertices){const float w=M[3]*vx.x+M[7]*vx.y+M[11]*vx.z+M[15];
                        const float sx=w?(M[0]*vx.x+M[4]*vx.y+M[8]*vx.z+M[12])/w:0,sy=w?(M[1]*vx.x+M[5]*vx.y+M[9]*vx.z+M[13])/w:0;
                        t+=std::format(" {:08x}/{:.3f}/{:.2f}/{:.2f}/{:.4f}/{:.4f}",vx.rgba,vx.fog,sx,sy,vx.u,vx.v);}
                    std::fprintf(stderr,"[vp2s:verts] frame %llu object %x batch %zu%s\n",static_cast<unsigned long long>(native.framesEnded()),submission.object,i,t.c_str());}}
        if(scene.offscreenTarget()){
            if(submission.shadow || submission.deferUntil)throw std::runtime_error("unported native shadow / deferred model in an offscreen target");
            drawModelBatches(submission);
            if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES"))std::fprintf(stderr,"[vp2s:models] native object=%x camera=%x batches=%zu offscreen image=%u\n",submission.object,submission.camera,
                submission.batches.size(),unsigned(scene.offscreenTarget()->image));
            return;
        }
        if(submission.shadow){
            if(deferredOwner && deferredOwner!=submission.object)flushDeferredModels();
            const auto target=scene.frameTarget();if(!target)throw std::runtime_error("native shadow has no active frame");
            const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
            const auto pass=vp2s::nativeShadowPass(submission,target->displayWidth(),target->height);
            for(size_t i=0;i<pass.size();++i){
                if(i+1==pass.size() && shadowExclusionsPicture==target->picture)   // before the darkening
                    for(size_t e=0;e<shadowExclusionsUsed;++e){const auto &m=shadowExclusions[e];const auto &k=shadowExclusionKeys[e];
                        uint64_t own=0;   // the piece's own number and pose: the footprint stays on the face between the frames
                        if(k.object && bozo::render::Renderer::instance().frameRate()!=0)
                            own=keyModelBatch(k.object,k.occurrence,0x40000000u|(m.part!=~0u?0x10000000u|m.part:shadowExclusionSources[e]));
                        drawKeyed(own,m,m.material,m.matrix.data());
                        bozo::render::Renderer::instance().setKey(0);}
                bozo::render::Renderer::instance().draw(pass[i].material,identity,pass[i].vertices.data(),pass[i].vertices.size());
            }
            flushDeferredModels();
        }
        else if(submission.destinationAlpha){
            // Over the deferred models' pixels, which take the darkening too.
            flushDeferredModels();drawModelBatches(submission);excludeFromShadows(submission);
        }
        else if(submission.deferUntil){
            if(deferredOwner && deferredOwner!=submission.deferUntil)flushDeferredModels(true);
            deferredModels.push_back(submission);deferredOwner=submission.deferUntil;
        }
        else{flushDeferredModels(true);drawModelBatches(submission);mirrorFilterAlpha(submission);excludeFromShadows(submission);}
        if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES"))std::fprintf(stderr,"[vp2s:models] native object=%x camera=%x batches=%zu shadow=%zu/%zu defer=%x\n",submission.object,submission.camera,
            submission.batches.size(),submission.shadowIncrement.size()/3,submission.shadowDecrement.size()/3,submission.deferUntil);
    }
    std::set<uint32_t> overlayExternals;
    vp2s::NativeMediaBuffers mediaBuffers;
    vp2s::NativeMediaBuffers &nativeMediaBuffers()override{return mediaBuffers;}
    void presentNativeMovie(uint32_t object,const bozo::libs::YuvPicture &picture,uint64_t version,std::array<float,2> scale)override{flushDeferredModels();
        const auto target=scene.frameTarget();if(!target)throw std::runtime_error("native movie has no active presentation target");
        // The movies are 16:9 pictures: Widescreen shows them as wide as that, a 4:3 screen between the game's black bars.
        bozo::render::Screen screen;screen.width=target->displayWidth();screen.height=target->height;
        screen.originX=2048-target->displayWidth()/2;screen.originY=2048-target->height/2;
        const float width=std::min(target->displayWidth(),target->width*4/3.f)*scale[0],height=target->height*scale[1];
        const auto texture=vp2s::nativeMoviePicture(picture,0x5650325300000000ull|object,version);
        if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES") && (version<=2 || version%30==0)){
            uint64_t sum=0;uint32_t lit=0;
            for(const auto rgba:texture->rgba){const auto rgb=(rgba&255)+((rgba>>8)&255)+((rgba>>16)&255);sum+=rgb;if(rgb>30)++lit;}
            std::fprintf(stderr,"[vp2s:media] native movie pixels version=%llu meanRGB=%.3f lit=%u\n",(unsigned long long)version,double(sum)/(texture->rgba.size()*3),lit);
        }
        bozo::render::Renderer::instance().setBackdrop(texture,screen,2048-width/2,2048-height/2,width,height,true);
    }
    void closeNativeMovie(uint32_t)override{bozo::render::Renderer::instance().clearBackdrop();}
    vp2s::NativeUiSprites sprites;
    vp2s::NativeUiSprites &nativeUiSprites()override{return sprites;}
    vp2s::NativeGlyphs glyphs{std::filesystem::path(VP2S_IMAGES).parent_path()/"glyphs"};
    vp2s::NativeUiTexts uiTexts;
    vp2s::NativeUiTexts &nativeUiTexts()override{return uiTexts;}
    vp2s::NativeGlyphs &nativeGlyphs()override{return glyphs;}
    void drawNativeUiLayer(const vp2s::NativeUiLayer &layer)override{flushDeferredModels();
        if(!scene.frameTarget())throw std::runtime_error("native UI layer has no active frame");
        bozo::render::Material material;material.blend=bozo::render::Material::Blend::Alpha;
        material.alphaTest=true;material.alphaRef=0;
        // A scissor element (15a420) clips everything after it in this layer;
        // the layer starts and ends unclipped. Frame pixels map onto primitive
        // coordinates from the frame's origin, as the presenter expects.
        auto &renderer=bozo::render::Renderer::instance();renderer.clearClip();sceneClip={};sceneClipBox={};
        const auto frame=scene.frameTarget();
        const float originX=2048.f-float(frame->width/2),originY=2048.f-float(frame->height/2);
        // Widescreen: each element's place (a scissor's rectangle, or all it draws) anchors it (native_ui_anchor.h).
        // shown: a piece as far as the scissor before it lets it show. A list's rows scrolled out of their panel reached
        // into the panel below and joined its texts.
        std::vector<vp2s::UiBox> boxes;boxes.reserve(layer.texts.size());vp2s::UiBox shownIn;
        std::vector<vp2s::UiBox> shown,scissors;shown.reserve(layer.texts.size());std::vector<std::pair<size_t,vp2s::UiBox>> pointers;
        for(const auto &text:layer.texts){vp2s::UiBox box;
            if(text->window && text->window->scissor){const auto &s=*text->window->scissor;
                box.add(originX+float(s[0]),originY+float(s[1]));box.add(originX+float(s[2]+1),originY+float(s[3]+1));shownIn=box;scissors.push_back(box);boxes.push_back(box);shown.push_back(box);continue;}
            for(const auto &glyph:text->glyphs)for(bool shadow:{true,false}){if(shadow && !glyph.shadow)continue;
                const auto v=vp2s::nativeUiGlyphVertices(glyph,shadow);box=vp2s::uiBox(v.data(),v.size(),box);}
            if(text->window){
                for(const auto &strip:text->window->background){const auto v=vp2s::nativeUiStripVertices(strip);box=vp2s::uiBox(v.data(),v.size(),box);}
                for(const auto &sprite:text->window->border){const auto v=vp2s::nativeUiSpriteVertices(sprite);box=vp2s::uiBox(v.data(),v.size(),box);}}
            box=vp2s::uiBox(text->additiveTriangles.data(),text->additiveTriangles.size(),box);
            box=vp2s::uiBox(text->alphaTriangles.data(),text->alphaTriangles.size(),box);
            for(const auto &icon:text->icons){const auto v=vp2s::nativeUiSpriteVertices(icon);box=vp2s::uiBox(v.data(),v.size(),box);}
            for(const auto &icon:text->lateIcons){const auto v=vp2s::nativeUiSpriteVertices(icon);box=vp2s::uiBox(v.data(),v.size(),box);}
            // The menus' pointer joins no cluster: it follows the window it points at.
            if(!text->window && text->glyphs.empty() && !text->icons.empty() && std::all_of(text->icons.begin(),text->icons.end(),[](const auto &icon){return vp2s::uiPointerPicture(icon.uv);})){
                pointers.push_back({boxes.size(),box});box={};}
            // The battle's words over a character ("Target", "Stun") stand on the scene, as the marker below them does.
            if(vp2s::uiSceneTextClass(text->type) || vp2s::uiMovieTextClass(text->type))box={};
            boxes.push_back(box);shown.push_back(vp2s::uiShownBox(box,shownIn));}
        if(vp2s::uiSideBarLayer(layer.type)){for(auto &b:boxes)b=vp2s::uiInFrame(b,float(frame->width));for(auto &b:shown)b=vp2s::uiInFrame(b,float(frame->width));}
        if(vp2s::uiOneLineLayer(layer.type)){vp2s::uiJoin(boxes);vp2s::uiJoin(shown);}
        auto shifts=vp2s::uiAnchors().shifts(boxes,frame->width,frame->displayWidth(),false,shown,scissors);
        for(size_t t=0;t<layer.texts.size();++t)if(vp2s::uiMovieTextClass(layer.texts[t]->type))shifts[t]={0,std::min(float(frame->displayWidth())/frame->width,4/3.f)};
        for(const auto &[at,box]:pointers)shifts[at]=vp2s::uiAnchors().pointerPlace(box,frame->width,frame->displayWidth());
        for(size_t t=0;t<layer.texts.size();++t){const auto &text=layer.texts[t];
        const auto shift=vp2s::uiShift(shifts[t]);const float *identity=shift.data();
        if(text->window && text->window->scissor){const auto &s=*text->window->scissor;
            renderer.setClip(shifts[t].x(originX+float(s[0])),originY+float(s[1]),shifts[t].x(originX+float(s[2]+1)),originY+float(s[3]+1));continue;}
        material.blend=bozo::render::Material::Blend::Alpha;for(const auto &glyph:text->glyphs){
            for(bool shadow:{true,false}){
                if(shadow && !glyph.shadow)continue;
                const auto vertices=vp2s::nativeUiGlyphVertices(glyph,shadow);
                drawTextured(material,identity,vertices.data(),vertices.size(),shadow?glyph.shadow:glyph.picture);
            }
        }
        if(text->window){
            const auto flat=vp2s::nativeUiFlatMaterial(bozo::render::Material::Blend::Alpha);
            for(const auto &strip:text->window->background){const auto vertices=vp2s::nativeUiStripVertices(strip);bozo::render::Renderer::instance().draw(flat,identity,vertices.data(),vertices.size());}
            for(const auto &sprite:text->window->border){const auto vertices=vp2s::nativeUiSpriteVertices(sprite);drawTextured(material,identity,vertices.data(),vertices.size(),sprite.picture);}
        }
        if(!text->additiveTriangles.empty()){
            const auto additive=vp2s::nativeUiFlatMaterial(bozo::render::Material::Blend::Additive);
            bozo::render::Renderer::instance().draw(additive,identity,text->additiveTriangles.data(),text->additiveTriangles.size());
        }
        // A picture on a plate stretched from edge to edge, in the plate's own element (a shop's portrait, 167cf0): the
        // plate is stretched, the picture keeps its shape and its place in the middle.
        vp2s::UiBox plate;if(shifts[t].scale!=1)for(const auto &icon:text->icons)if(icon.picture==text->icons.front().picture){
            const auto v=vp2s::nativeUiSpriteVertices(icon);plate=vp2s::uiBox(v.data(),v.size(),plate);}
        for(const auto &icon:text->icons){
            material.blend=icon.additive?bozo::render::Material::Blend::Additive:bozo::render::Material::Blend::Alpha;
            const auto vertices=vp2s::nativeUiSpriteVertices(icon);
            const bool onPlate=shifts[t].scale!=1 && icon.picture!=text->icons.front().picture &&
                vp2s::uiPictureOnPlate(vp2s::uiBox(vertices.data(),vertices.size()),plate,float(frame->width));
            static constexpr auto kKept=std::array<float,16>{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
            drawTextured(material,onPlate?kKept.data():identity,vertices.data(),vertices.size(),icon.picture);
        }
        if(!text->alphaTriangles.empty()){
            const auto flat=vp2s::nativeUiFlatMaterial(bozo::render::Material::Blend::Alpha);
            bozo::render::Renderer::instance().draw(flat,identity,text->alphaTriangles.data(),text->alphaTriangles.size());
        }
        for(const auto &icon:text->lateIcons){
            material.blend=bozo::render::Material::Blend::Alpha;
            const auto vertices=vp2s::nativeUiSpriteVertices(icon);
            drawTextured(material,identity,vertices.data(),vertices.size(),icon.picture);
        }}
        renderer.clearClip();sceneClip={};sceneClipBox={};
        if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES"))std::fprintf(stderr,"[vp2s:UI] native layer=%x texts=%zu frame=%llu\n",layer.layer,layer.texts.size(),static_cast<unsigned long long>(native.framesEnded()));
    }
    vp2s::NativeBattleSprites battleSprites;
    vp2s::NativeBattleSprites &nativeBattleSprites()override{return battleSprites;}
    // The battle UI's sprite list (class 174e30): textured, ALPHA_2 = 0x44, the UI material.
    // Widescreen: a draw that samples the frame presented last at its own place (U = the 4:3 frame's x over its width,
    // as the PS2 gives it) gets U over the shown width, where that presentation spans it. Taken as it was, a battle
    // hit's shockwave (1746d0) and the screen lenses (16e9e0) showed the picture from nearer the centre than they sit.
    void previousFrameUv(bozo::render::Vertex *vertices,size_t count){const auto frame=scene.frameTarget();
        if(!frame || !(frame->displayWidth()>frame->width))return;
        const float game=float(frame->width),shown=frame->displayWidth(),margin=(shown-game)/2;
        for(size_t i=0;i<count;++i)vertices[i].u=(vertices[i].u*game+margin)/shown;
    }
    // Co-op player tags (user 2026-12-16: "player tags"): "P1".."P4" in the player's colour (as their field ghost) over
    // each battle unit's button disc, the battle HUD's party slots (page 6972756b:11c, discs 24 square at u 2 / 28 / 54
    // / 80: square, cross, triangle, circle; native_pad_icons.cpp). Drawn only: no game state, each machine alike.
    // Players' names (user 2026-12-16: "a way for players to pick a name"): drawn by the window over the picture
    // (bozo::app::setPictureLabels, its font), each at a frame position (2048-centred, as the frame draws). Collected
    // through a frame, handed over when it is published (beginNativeFrame). Drawing only.
#if defined(VP2S_BOZO_WINDOW) && defined(BOZO_NET_PLAYER_NAMES)
    std::vector<bozo::app::PictureLabel> coopLabels;bool coopLabelsShown=false;
#endif
    void coopLabel(float x,float y,const std::string &text,uint32_t rgb,float shown=1.f){
#if defined(VP2S_BOZO_WINDOW) && defined(BOZO_NET_PLAYER_NAMES)
        const auto frame=scene.frameTarget();if(!frame || text.empty())return;
        const float w=float(frame->displayWidth()),h=float(frame->height);if(!(w>0 && h>0))return;
        coopLabels.push_back({.x=(x-(2048-w/2))/w,.y=(y-(2048-h/2))/h,.text=text,.rgba=uint32_t(255.f*shown)<<24|(rgb&0xffffffu),.height=16.f/448});
#else
        (void)x;(void)y;(void)text;(void)rgb;(void)shown;
#endif
    }
    void publishCoopLabels(){
#if defined(VP2S_BOZO_WINDOW) && defined(BOZO_NET_PLAYER_NAMES)
        if(coopLabels.empty() && !coopLabelsShown)return;
        coopLabelsShown=!coopLabels.empty();bozo::app::setPictureLabels(std::move(coopLabels));coopLabels.clear();
#endif
    }
    void drawCoopTags(const vp2s::NativeBattleSpriteBuild &build,const std::vector<vp2s::UiPlace> &shifts){
        const auto owners=vp2s::coop::buttonPlayers();
        if(owners==std::array<int8_t,4>{-1,-1,-1,-1})return;
        // Strokes on a unit box (x right, y down).
        using Line=std::vector<std::array<float,2>>;
        static const std::array<std::vector<Line>,5> glyphs={{
            {{{0,1},{0,0},{0.7f,0},{0.95f,0.13f},{0.95f,0.37f},{0.7f,0.5f},{0,0.5f}}},                                // P
            {{{0.2f,0.22f},{0.55f,0},{0.55f,1}},{{0.15f,1},{0.95f,1}}},                                                 // 1
            {{{0.05f,0.2f},{0.3f,0},{0.7f,0},{0.95f,0.2f},{0.95f,0.4f},{0.05f,1},{0.95f,1}}},                            // 2
            {{{0.05f,0},{0.9f,0},{0.4f,0.42f},{0.75f,0.47f},{0.95f,0.7f},{0.75f,1},{0.05f,1}}},                          // 3
            {{{0.72f,1},{0.72f,0},{0.02f,0.68f},{0.98f,0.68f}}}}};                                                      // 4
        static constexpr float kDisc[4]={2,28,54,80};static constexpr int kBit[4]={3,2,0,1};   // disc -> buttonPlayers index
        static constexpr uint32_t kTint[4]={0x80ffffffu,0x8060ff30u,0x80ff6030u,0x803060ffu};   // white, green, blue, orange (R low byte)
        bozo::render::Material m;m.textured=false;m.directColour=true;m.blend=bozo::render::Material::Blend::Alpha;
        m.depthTest=false;m.depthWrite=false;m.colourMask=7;
        std::vector<bozo::render::Vertex> tris;
        const auto segment=[&](float ax,float ay,float bx,float by,float t,uint32_t rgba){
            float dx=bx-ax,dy=by-ay;const float len=std::sqrt(dx*dx+dy*dy);if(len<1e-4f)return;dx/=len;dy/=len;
            ax-=dx*t;ay-=dy*t;bx+=dx*t;by+=dy*t;const float nx=-dy*t,ny=dx*t;
            const float q[4][2]={{ax+nx,ay+ny},{bx+nx,by+ny},{ax-nx,ay-ny},{bx-nx,by-ny}};
            for(const int k:{0,1,2,1,3,2}){bozo::render::Vertex v{};v.x=q[k][0];v.y=q[k][1];v.rgba=rgba;tris.push_back(v);}};
        for(size_t i=0;i<build.sprites.size();++i){
            const auto &s=build.sprites[i];if(build.spriteTextures.at(i)>=build.textures.size() || s.freeUv || s.line)continue;
            const auto &c=s.fixedCorners;const float w=float(c[1][0]-c[0][0])/16,h=float(c[2][1]-c[0][1])/16;
            if(w<18 || w>30 || h<18 || h>30 || std::fabs(s.uv[1]*256-1.5f)>1)continue;
            int disc=-1;for(int d=0;d<4;++d)if(std::fabs(s.uv[0]*256-(kDisc[d]-0.5f))<1)disc=d;
            if(disc<0)continue;
            const int player=owners[size_t(kBit[disc])];if(player<0 || player>3)continue;
            // As far in as its disc: the party panel fades out while the leader walks.
            const float shown=std::min(1.f,float(s.colour>>24)/128.f);if(shown<0.02f)continue;
            const auto faded=[&](uint32_t rgba){return uint32_t(float(rgba>>24)*shown)<<24|(rgba&0xffffffu);};
            // Above the disc, centred: the player's name when they chose one, else two glyphs 6 x 9 with a gap of 2.
            const float x0=float(c[0][0])/16,y0=float(c[0][1])/16,gw=6,gh=9,gap=2,left=x0+w/2-(2*gw+gap)/2,top=y0-gh-3;
            if(const auto name=vp2s::coop::playerName(player);!name.empty()){
                const auto shift=vp2s::uiShift(shifts[i]);
                coopLabel(shift[0]*(x0+w/2)+shift[12],y0-2,name,kTint[player],shown);continue;}
            tris.clear();
            for(const auto [t,rgba]:{std::pair{1.6f,0x80000000u},std::pair{0.75f,kTint[player]}})
                for(int g=0;g<2;++g){const float ox=left+g*(gw+gap);
                    for(const auto &line:glyphs[g==0?0:size_t(player+1)])for(size_t k=1;k<line.size();++k)
                        segment(ox+line[k-1][0]*gw,top+line[k-1][1]*gh,ox+line[k][0]*gw,top+line[k][1]*gh,t,faded(rgba));}
            const auto shift=vp2s::uiShift(shifts[i]);
            bozo::render::Renderer::instance().draw(m,shift.data(),tris.data(),tris.size());
            if(VP2S_ENV("VP2S_COOP_TRACE"))std::fprintf(stderr,"[vp2s:coop] tag P%d over disc %d at %.0f,%.0f\n",player+1,disc,x0-1728,y0-1824);
        }
    }
    void drawNativeBattleSprites(const vp2s::NativeBattleSpriteBuild &build)override{flushDeferredModels();
        if(!scene.frameTarget())throw std::runtime_error("native battle sprites have no active frame");
        const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
        bozo::render::Material material;material.blend=bozo::render::Material::Blend::Alpha;material.alphaTest=true;material.alphaRef=0;
        // Flat polygons (42df80) carry no picture: untextured, the same blend.
        // Screen lenses (class 16e9e0) sample the frame presented last, nearest, depth-tested GREATER with depth
        // writes (TEST_2 70000, ZBUF_2 without ZMSK); their vertex alpha already carries TEXA's 0x60.
        bozo::render::Material lens;lens.textured=false;lens.fromFrame=1;lens.source=bozo::render::Material::kPreviousFrame;lens.nearest=true;
        lens.textureAlpha=false;lens.depthTest=true;lens.depthGreater=true;lens.depthWrite=true;
        // Widescreen: the HUD's clusters anchored (native_ui_anchor.h); a lens stays where it samples the frame.
        const auto frame=scene.frameTarget();std::vector<vp2s::UiBox> boxes(build.sprites.size());
        for(size_t i=0;i<build.sprites.size();++i)if(build.spriteTextures.at(i)!=vp2s::NativeBattleSpriteBuild::kPreviousFrame && !build.sprites[i].overDepth){
            const auto v=vp2s::nativeUiSpriteVertices(build.sprites[i]);boxes[i]=vp2s::uiBox(v.data(),v.size());}
        if(build.menu && std::any_of(build.sprites.begin(),build.sprites.end(),[](const auto &s){return (s.colour>>24)!=0;}))vp2s::uiAnchors().battleMenu(boxes);
        auto shifts=vp2s::uiAnchors().shifts(boxes,frame->width,frame->displayWidth(),build.scene || build.centred);
        // The corner shade's strips sweep over the whole frame: a backdrop, stretched. Placed as HUD pieces, each strip
        // near a side moved out on its own and the wipe tore.
        for(size_t i=0;i<build.sprites.size();++i)if(build.sprites[i].overDepth)shifts[i].scale=frame->displayWidth()/frame->width;
        // SCISSOR_2 writes (the radar's R2 view): from their sprite index on, frame pixels clip, moved with each sprite's anchor.
        auto &renderer=bozo::render::Renderer::instance();const std::array<int32_t,4> *clip=nullptr;size_t nextClip=0;
        const float originX=2048.f-float(frame->width/2),originY=2048.f-float(frame->height/2);
        for(size_t i=0;i<build.sprites.size();++i){const auto &sprite=build.sprites[i];const auto vertices=vp2s::nativeUiSpriteVertices(sprite);
            while(nextClip<build.clips.size() && build.clips[nextClip].first<=i)clip=&build.clips[nextClip++].second;
            if(clip){const auto &r=*clip;renderer.setClip(shifts[i].x(originX+float(r[0])),originY+float(r[1]),shifts[i].x(originX+float(r[2]+1)),originY+float(r[3]+1));}
            const auto blend=sprite.additive?bozo::render::Material::Blend::Additive:bozo::render::Material::Blend::Alpha;
            if(build.spriteTextures.at(i)==vp2s::NativeBattleSpriteBuild::kPreviousFrame){lens.blend=blend;auto picture=vertices;
                // Widescreen: strips over the whole frame reach the shown picture's sides; a round lens stays where it is.
                if(sprite.wholeFrame){const auto whole=frameStretch();
                    if(VP2S_ENV("VP2S_BOZO_TRACE_ORDER") && !build.sprites[i-(i?1:0)].wholeFrame)std::fprintf(stderr,"[vp2s:order] frame %llu lens strips v %g..%g\n",
                        static_cast<unsigned long long>(native.framesEnded()),double(sprite.cornerUv[0][1]),double(sprite.cornerUv[3][1]));
                    renderer.draw(lens,whole.data(),picture.data(),picture.size());continue;}
                previousFrameUv(picture.data(),picture.size());
                bozo::render::Renderer::instance().draw(lens,identity,picture.data(),picture.size());continue;}
            const auto shift=vp2s::uiShift(shifts[i]);const float *identity=shift.data();
            // Untextured (flat polygons, bands, gauge bars): the GS writes the vertex colour itself, not x 255 / 128
            // (PCSX2 GS dump of battle 0x8f: the AP bar's blue is 16, ours was 32).
            material.textured=bool(sprite.picture);material.directColour=!sprite.picture;material.blend=blend;
            // The corner shade (175600: the wipe that ends a battle) sits at depth 0 with its depth test off, over the scene.
            material.depthTest=material.depthWrite=!sprite.overDepth;
            // TEST_2 AFAIL ZB_ONLY (battle 0x11's gauge face): every texel writes its depth, those failing the alpha
            // test only that; so a depth-only pass of the whole quad first, then the sprite as usual.
            if(sprite.line){auto line=material;line.lines=true;bozo::render::Renderer::instance().draw(line,identity,vertices.data(),2);continue;}   // corners 0, 1
            if(sprite.depthMask){auto depth=material;depth.alphaTest=false;depth.colourMask=0;
                drawTextured(depth,identity,vertices.data(),vertices.size(),sprite.picture);}
            drawTextured(material,identity,vertices.data(),vertices.size(),sprite.picture);}
        drawCoopTags(build,shifts);
        if(clip){   // the scene SCISSOR in force again (the game's own restore is in the packet, already drawn)
            if(sceneClip[2]>sceneClip[0])renderer.setClip(sceneClip[0],sceneClip[1],sceneClip[2],sceneClip[3]);else renderer.clearClip();}
    }
    // Screen shockwave 1746d0: the frame presented last, redrawn displaced. TEX1_2 61 (bilinear) or 1; TEXA 80 with a
    // PSMCT24 texture, so the vertex alpha is the blend's As (ALPHA_2 44); the fan depth-tests always, the ring GREATER;
    // depth writes unless ZBUF_2 has ZMSK.
    void drawNativeShockwave(const vp2s::NativeShockwave &wave)override{flushDeferredModels();
        if(!scene.frameTarget())throw std::runtime_error("native screen shockwave has no active frame");
        const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
        bozo::render::Material m;m.textured=false;m.fromFrame=1;m.source=bozo::render::Material::kPreviousFrame;m.nearest=!wave.linear;
        m.textureAlpha=false;m.blend=bozo::render::Material::Blend::Alpha;
        const auto draw=[&](const std::vector<vp2s::NativeUiSprite> &sprites,bool greater,bool write){
            m.depthTest=greater;m.depthGreater=greater;m.depthWrite=write;
            for(const auto &s:sprites){auto v=vp2s::nativeUiSpriteVertices(s);previousFrameUv(v.data(),v.size());bozo::render::Renderer::instance().draw(m,identity,v.data(),v.size());}};
        draw(wave.fan,false,wave.fanDepthWrite);draw(wave.strips,true,wave.stripDepthWrite);
    }
    vp2s::NativeScreenRects screenRects;
    unsigned screenRectDraws=0;
    vp2s::NativeScreenRects &nativeScreenRects()override{return screenRects;}
    void drawNativeScreenRect(const vp2s::NativeScreenRect &rect)override{flushDeferredModels();
        if(!scene.frameTarget())throw std::runtime_error("native screen rectangle has no source frame");
        if(VP2S_ENV("VP2S_BOZO_TRACE_ORDER"))std::fprintf(stderr,"[vp2s:order] frame %llu screen rect x %g..%g source width %g fan %d wipe %d alpha %llx\n",
            static_cast<unsigned long long>(native.framesEnded()),double(rect.x),double(rect.right),double(rect.sourceWidth),int(rect.fan),int(rect.wipe),static_cast<unsigned long long>(rect.alpha));
        bozo::render::Material material;material.textured=false;material.alphaTest=true;
        material.blend=bozo::render::Material::Blend::Alpha;
        if(rect.alpha!=0x44){   // the fade's own ALPHA_2 (+f4: e.g. 0x148, Cs As + Cd)
            material.gsBlend=true;material.blendA=rect.alpha&3;material.blendB=(rect.alpha>>2)&3;material.blendC=(rect.alpha>>4)&3;material.blendD=(rect.alpha>>6)&3;
            material.blendFix=(rect.alpha>>32)&0xff;}
        // A context-2 fade ignores the scene clip (SCISSOR_1, e.g. the minimap's); it is restored after the draw.
        auto &renderer=bozo::render::Renderer::instance();const bool unclip=rect.context2 && sceneClip[2]>sceneClip[0];
        if(unclip)renderer.clearClip();
        struct Reclip{bool on;const std::array<float,4> &c;~Reclip(){if(on)bozo::render::Renderer::instance().setClip(c[0],c[1],c[2],c[3]);}} reclip{unclip,sceneClip};
        // Widescreen: a fade's fan or wipe, or a rectangle across the whole frame, stretched to the shown width.
        const bool across=rect.fan || rect.wipe || (rect.sourceWidth>0 && rect.x<=2 && rect.right+2>=rect.sourceWidth);
        const auto stretch=across?frameStretch():vp2s::uiShift({});const float *identity=stretch.data();
        if(rect.fan){
            // Mode 2's fan (PRIM 24d): triangles (centre, k, k + 1).
            std::vector<bozo::render::Vertex> triangles;for(unsigned k=1;k+1<rect.fanVertices.size();++k){
                triangles.push_back(rect.fanVertices[0]);triangles.push_back(rect.fanVertices[k]);triangles.push_back(rect.fanVertices[k+1]);}
            bozo::render::Renderer::instance().draw(material,identity,triangles.data(),triangles.size());
        }else if(rect.wipe){
            // The fade's Gouraud strip (PRIM 24c) as triangles: 10 for the wipe, 2 for mode 1.
            std::vector<bozo::render::Vertex> triangles;for(unsigned k=0;k+2<rect.stripVertices && k+2<rect.strip.size();++k)for(unsigned j=0;j<3;++j)triangles.push_back(rect.strip[k+j]);
            bozo::render::Renderer::instance().draw(material,identity,triangles.data(),triangles.size());
        }else{
            const auto vertices=vp2s::nativeScreenRectangleVertices(rect);
            bozo::render::Renderer::instance().draw(material,identity,vertices.data(),vertices.size());
        }
        // VP2S_BOZO_TRACE_RECTS_FROM=<frame>: every rectangle from that frame on (fades, curtains).
        static const unsigned long long rectsFrom=[]{const char *v=VP2S_ENV("VP2S_BOZO_TRACE_RECTS_FROM");return v?std::strtoull(v,nullptr,10):~0ull;}();
        if((++screenRectDraws<=4 && VP2S_ENV("VP2S_BOZO_TRACE_QUEUES")) || native.framesEnded()>=rectsFrom)
            std::fprintf(stderr,"[vp2s:screen] native rect object=%x colour=%08x box=%d,%d,%d,%d frame=%llu\n",rect.object,rect.colour,rect.x,rect.y,rect.right,rect.bottom,
                (unsigned long long)native.framesEnded());
    }
    vp2s::NativeCaptureFades captureFades;
    vp2s::NativeCaptureFades &nativeCaptureFades()override{return captureFades;}
    // The frame the GS held when the capture fade began: the previous presentation,
    // copied once into a kept engine image at the main frame's own resolution.
    void copyNativeFrameToImage(uint8_t image)override{flushDeferredModels();
        if(!scene.frameTarget())throw std::runtime_error("native capture fade has no frame to copy");
        bozo::render::Material material;material.textured=false;material.fromFrame=1;material.source=bozo::render::Material::kPreviousFrame;
        material.target=image;material.nearest=true;material.alphaBlend=false;material.blend=bozo::render::Material::Blend::Opaque;
        material.depthTest=false;material.depthWrite=false;
        vp2s::NativeCaptureFadeDraw whole{.colour=0x80808080,.width=int32_t(scene.frameTarget()->displayWidth()),.height=int32_t(scene.frameTarget()->height)};
        const auto vertices=vp2s::nativeCaptureFadeVertices(whole);
        const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
        // The image keeps the copied frame's size when the frame changes (the battle
        // entry goes from 512x512 to 576x416): otherwise a later frame recreates it empty.
        auto &renderer=bozo::render::Renderer::instance();
        renderer.setTargetSize(image,uint16_t(whole.width),uint16_t(whole.height));
        // A GS readback ignores the scissor: the field pause captures while the map panel's
        // clip is still set (the copy held only the minimap, the rest black).
        renderer.clearClip();
        renderer.draw(material,identity,vertices.data(),vertices.size());
        if(sceneClip[2]>sceneClip[0])renderer.setClip(sceneClip[0],sceneClip[1],sceneClip[2],sceneClip[3]);
        if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES"))
            std::fprintf(stderr,"[vp2s:screen] native capture copy image=%u frame=%llu\n",image,(unsigned long long)native.framesEnded());
    }
    void drawNativeCaptureFade(const vp2s::NativeCaptureFadeDraw &draw)override{flushDeferredModels();
        const auto target=scene.frameTarget();
        if(!target || int32_t(target->width)!=draw.width || int32_t(target->height)!=draw.height)
            throw std::runtime_error("native capture fade has no matching frame");
        // TEX0.TCC 0 and modulate: the vertex alpha; ALPHA 0x44; ZTST always, ZMSK.
        bozo::render::Material material;material.textured=false;material.fromFrame=1;material.source=draw.image;material.target=0;material.nearest=true;
        material.textureAlpha=false;material.blend=bozo::render::Material::Blend::Alpha;material.depthTest=false;material.depthWrite=false;
        // Widescreen: the copied frame (copyNativeFrameToImage) and its fade cover the shown width.
        auto shown=draw;if(target->displayWidth()!=target->width){shown.width=int32_t(target->displayWidth());
            if(draw.imageWidth)shown.imageWidth=int32_t(std::lround(draw.imageWidth*target->displayWidth()/target->width));
            shown.strips=(shown.shownWidth()+63)/64;}
        const auto vertices=vp2s::nativeCaptureFadeVertices(shown);
        const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
        // Its own SCISSOR (3d3500 defaults: the whole frame), not the map panel's clip left in
        // force (the field pause showed its frozen frame only inside the minimap's box).
        auto &renderer=bozo::render::Renderer::instance();renderer.clearClip();
        renderer.draw(material,identity,vertices.data(),vertices.size());
        // The field pause's copies (452040): the same sprite state, after the strips.
        if(const auto trail=vp2s::nativeCaptureFadeTrail(shown);!trail.empty())
            renderer.draw(material,identity,trail.data(),trail.size());
        if(sceneClip[2]>sceneClip[0])renderer.setClip(sceneClip[0],sceneClip[1],sceneClip[2],sceneClip[3]);
        static const unsigned long long rectsFrom=[]{const char *v=VP2S_ENV("VP2S_BOZO_TRACE_RECTS_FROM");return v?std::strtoull(v,nullptr,10):~0ull;}();
        if(native.framesEnded()>=rectsFrom)
            std::fprintf(stderr,"[vp2s:screen] native capture fade object=%x image=%u colour=%08x copies alpha=%u frame=%llu\n",draw.object,draw.image,draw.colour,draw.trailAlpha,(unsigned long long)native.framesEnded());
    }
    // Battle-entry capture (class 15a850): the capture fade's snapshot slots and copy.
    std::map<uint32_t,uint32_t> entryGroups;   // readback group -> capture object
    uint8_t claimNativeEntryFrame(uint32_t object,uint32_t group)override{
        if(!group)throw std::runtime_error("native entry capture has no readback group");
        entryGroups[group]=object;return captureFades.capture(object);
    }
    // At the group's submit: the last complete frame (the previous presentation; the
    // frame drawn so far holds only what its scene drew before the group, e.g. the map
    // panel without the field), copied into the claimed image at its size, which the
    // image keeps when the frame changes size.
    void copyNativeEntryFrame(uint32_t group)override{flushDeferredModels();
        const auto it=entryGroups.find(group);if(it==entryGroups.end())return;   // another group
        const auto object=it->second;entryGroups.erase(it);
        const auto image=captureFades.pendingCopy(object);if(!image)throw std::runtime_error("native entry capture group has no claimed image");
        const auto target=scene.frameTarget();if(!target)throw std::runtime_error("native entry capture has no frame to copy");
        bozo::render::Material material;material.textured=false;material.fromFrame=1;material.source=bozo::render::Material::kPreviousFrame;
        material.textureAlpha=false;   // the field's alpha is 0 (the display ignores it): copy the colour as shown
        material.target=*image;material.nearest=true;material.alphaBlend=false;material.blend=bozo::render::Material::Blend::Opaque;
        material.depthTest=false;material.depthWrite=false;
        // Widescreen: the shown width (the draws stretch the game's frame over it); the size kept stays the game's.
        vp2s::NativeCaptureFadeDraw whole{.colour=0x80808080,.width=int32_t(target->displayWidth()),.height=int32_t(target->height)};
        const auto vertices=vp2s::nativeCaptureFadeVertices(whole);
        const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
        bozo::render::Renderer::instance().setTargetSize(*image,uint16_t(whole.width),uint16_t(whole.height));
        // A GS readback ignores the scissor: no scene clip (the map panel's) on the copy.
        auto &renderer=bozo::render::Renderer::instance();renderer.clearClip();
        renderer.draw(material,identity,vertices.data(),vertices.size());
        if(sceneClip[2]>sceneClip[0])renderer.setClip(sceneClip[0],sceneClip[1],sceneClip[2],sceneClip[3]);
        if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES"))
            std::fprintf(stderr,"[vp2s:screen] native entry capture copy object=%x image=%u frame=%llu\n",object,*image,(unsigned long long)native.framesEnded());
    }
    std::optional<uint8_t> nativeEntryFrame(uint32_t object)override{return captureFades.image(object);}
    void drawNativeEntryCapture(const vp2s::NativeEntryCaptureDraw &draw)override{flushDeferredModels();
        const auto target=scene.frameTarget();
        if(!target || int32_t(target->width)!=draw.frameWidth || int32_t(target->height)!=draw.frameHeight)
            throw std::runtime_error(std::format("native entry capture frame {}x{} has no matching target",draw.frameWidth,draw.frameHeight));
        // TEX0.TCC 0, modulate; TEX1 MMAG linear; ALPHA 0x44 with PRIM ABE; ZTE off.
        bozo::render::Material material;material.textured=false;material.fromFrame=1;material.source=draw.image;material.target=0;material.nearest=false;
        material.textureAlpha=false;material.depthTest=false;material.depthWrite=false;
        if(VP2S_ENV("VP2S_BOZO_DEBUG_ENTRY_SHOW")){   // diagnostic: the snapshot itself, 1:1 over the frame
            vp2s::NativeCaptureFadeDraw whole{.colour=0x80808080,.width=draw.frameWidth,.height=draw.frameHeight};
            const auto quad=vp2s::nativeCaptureFadeVertices(whole);const float id[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
            bozo::render::Renderer::instance().draw(material,id,quad.data(),quad.size());return;}
        if(draw.blend)material.blend=bozo::render::Material::Blend::Alpha;else{material.alphaBlend=false;material.blend=bozo::render::Material::Blend::Opaque;}
        const auto stretch=frameStretch();const float *identity=stretch.data();
        // The strips are laid out for the battle's 576 x 416 frame, but their first two frames still draw into the
        // field's 512 x 512 one (the frame changes size a frame later): there the picture covered the middle 416 rows
        // over the old field, a rectangle for two frames. The PS2 repaints the capture into the new frame at once (the
        // patched-out immediate repaint) and shows it whole: the strips' frame maps onto the frame drawn.
        auto vertices=draw.vertices;
        const float kx=float(target->width)/float(draw.stripWidth),ky=float(target->height)/float(draw.stripHeight);
        for(auto &v:vertices){v.x=2048.f+(v.x-2048.f)*kx;v.y=2048.f+(v.y-2048.f)*ky;}
        if(!vertices.empty())bozo::render::Renderer::instance().draw(material,identity,vertices.data(),vertices.size());
        if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES"))std::fprintf(stderr,"[vp2s:screen] native entry capture object=%x image=%u strips=%zu colour=%08x blend=%d grid=%zu frame=%llu\n",
            draw.object,draw.image,draw.vertices.size()/6,draw.colour,int(draw.blend),draw.grid.size(),(unsigned long long)native.framesEnded());
        if(!draw.grid.empty()){
            // The trail: the previous presentation, 1:1, alpha-blended (TEX1 nearest).
            bozo::render::Material trail;trail.textured=false;trail.fromFrame=1;trail.source=bozo::render::Material::kPreviousFrame;trail.target=0;trail.nearest=true;
            trail.textureAlpha=false;trail.blend=bozo::render::Material::Blend::Alpha;trail.depthTest=false;trail.depthWrite=false;
            bozo::render::Renderer::instance().draw(trail,identity,draw.grid.data(),draw.grid.size());
        }
    }
    vp2s::NativeScreenZooms screenZooms;
    vp2s::NativeFlares flares;
    vp2s::NativeFlares &nativeFlares()override{return flares;}
    // The lens flare's triangles, in GS window pixels: untextured, Gouraud, ALPHA_1 0x48 (Cs As + Cd), depth test always,
    // no depth write (its ZBUF_1 has ZMSK).
    void drawNativeFlare(const std::vector<bozo::render::Vertex> &vertices)override{flushDeferredModels();
        if(vertices.empty())return;
        if(VP2S_ENV("VP2S_BOZO_TRACE_ORDER")){const auto box=vp2s::uiBox(vertices.data(),vertices.size());
            std::fprintf(stderr,"[vp2s:order] frame %llu flare %zu vertices x %g..%g y %g..%g rgba %08x\n",static_cast<unsigned long long>(native.framesEnded()),vertices.size(),
                double(box.x0),double(box.x1),double(box.y0),double(box.y1),vertices[0].rgba);}
        bozo::render::Material material;material.textured=false;material.alphaBlend=true;material.blend=bozo::render::Material::Blend::Alpha;material.gsBlend=true;
        material.blendA=0;material.blendB=2;material.blendC=0;material.blendD=1;material.depthTest=false;material.depthWrite=false;material.alphaTest=false;
        // Untextured (PRIM TME 0): the GS writes the vertex RGB as it is. Without directColour the shader scaled it as a
        // modulated texel (x 255/128), so every element above 0x80 saturated (event 519: the disc came out yellow-green
        // where the GS's software render of the PCSX2 dump shows a faint fill with an amber rim). Alpha stays As / 0x80.
        material.directColour=true;
        const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
        bozo::render::Renderer::instance().draw(material,identity,vertices.data(),vertices.size());
    }
    unsigned screenZoomDraws=0;
    vp2s::NativeScreenZooms &nativeScreenZooms()override{return screenZooms;}
    void drawNativeScreenZoom(const vp2s::NativeScreenZoom &zoom)override{flushDeferredModels();
        const auto target=scene.frameTarget();
        if(!target || int32_t(target->width)!=zoom.width || int32_t(target->height)!=zoom.height)throw std::runtime_error("native screen zoom has no matching source frame");
        // The previous presentation is the texture (the display buffer the GS
        // pages come from): nearest, vertex alpha only (TEXA 0x60 already folded
        // in), GS alpha blend, depth test always with the game's depth written.
        bozo::render::Material material;material.fromFrame=1;material.source=bozo::render::Material::kPreviousFrame;material.target=0;material.nearest=true;
        material.textureAlpha=false;material.blend=bozo::render::Material::Blend::Alpha;material.depthTest=false;material.depthWrite=true;
        std::vector<bozo::render::Vertex> vertices;vertices.reserve(zoom.strips.size()*6);
        for(const auto &strip:zoom.strips){const auto quad=vp2s::nativeScreenZoomVertices(zoom,strip);vertices.insert(vertices.end(),quad.begin(),quad.end());}
        const auto stretch=frameStretch();const float *identity=stretch.data();
        bozo::render::Renderer::instance().draw(material,identity,vertices.data(),vertices.size());
        if(++screenZoomDraws<=4 && VP2S_ENV("VP2S_BOZO_TRACE_QUEUES"))
            std::fprintf(stderr,"[vp2s:screen] native zoom object=%x alpha=%u strips=%zu first=%g,%g,%g,%g\n",zoom.object,zoom.alpha,zoom.strips.size(),
                zoom.strips[0].x0,zoom.strips[0].y0,zoom.strips[0].x1,zoom.strips[0].y1);
    }
    vp2s::NativeDepthProbes depthProbes;
    vp2s::NativeDepthProbes &nativeDepthProbes()override{return depthProbes;}
    vp2s::NativeDepthProbeFrame nativeDepthProbeFrame()override{
        const auto target=scene.frameTarget();
        if(!target)throw std::runtime_error("native depth probe has no frame");
        return {int32_t(target->width),int32_t(target->height)};
    }
    // Colour readbacks: the battle column capture's (native_column_capture.h); others refuse.
    bool nativeColourReadback(uint32_t node,const vp2s::NativeDepthProbeRequest &q,uint32_t destination)override{
        auto column=columnCaptures.column(node,q,destination);if(!column)return false;
        auto &capture=*column->first;
        if(!capture.copied){copyNativeColumnFrame(capture);capture.copied=true;}
        return true;
    }
    vp2s::NativeColumnCaptures columnCaptures;
    vp2s::NativeColumnCaptures &nativeColumnCaptures()override{return columnCaptures;}
    uint8_t claimNativeColumnImage(uint32_t object)override{return captureFades.capture(object);}
    void copyNativeColumnFrame(vp2s::NativeColumnCapture &capture)override{flushDeferredModels();
        const auto image=captureFades.pendingCopy(capture.object);if(!image || *image!=capture.image)throw std::runtime_error("native column capture has no claimed image");
        const auto target=scene.frameTarget();if(!target)throw std::runtime_error("native column capture has no frame to copy");
        // The frame drawn so far (source 0): the readback's place in the scene's list.
        bozo::render::Material material;material.textured=false;material.fromFrame=1;material.source=0;
        material.textureAlpha=false;material.target=*image;material.nearest=true;material.alphaBlend=false;material.blend=bozo::render::Material::Blend::Opaque;
        material.depthTest=false;material.depthWrite=false;
        vp2s::NativeCaptureFadeDraw whole{.colour=0x80808080,.width=int32_t(target->displayWidth()),.height=int32_t(target->height)};   // widescreen: as the entry copy
        const auto vertices=vp2s::nativeCaptureFadeVertices(whole);
        const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
        auto &renderer=bozo::render::Renderer::instance();renderer.setTargetSize(*image,uint16_t(whole.width),uint16_t(whole.height));
        renderer.clearClip();renderer.draw(material,identity,vertices.data(),vertices.size());
        if(sceneClip[2]>sceneClip[0])renderer.setClip(sceneClip[0],sceneClip[1],sceneClip[2],sceneClip[3]);
        capture.frameWidth=int32_t(target->width);capture.frameHeight=whole.height;
        if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES"))
            std::fprintf(stderr,"[vp2s:screen] native column capture copy object=%x image=%u size=%dx%d frame=%llu\n",capture.object,*image,whole.width,whole.height,(unsigned long long)native.framesEnded());
    }
    // One column of the battle column capture: a sprite from column k of the copied frame.
    // TEX1_2 1 (nearest), TCC 0 and modulate (the vertex colour, alpha from the vertex),
    // ALPHA 0x44 with PRIM ABE, ZTST always with ZMSK.
    void drawNativeColumn(const vp2s::NativeColumnCapture &capture,unsigned k)override{flushDeferredModels();
        const auto target=scene.frameTarget();if(!target)throw std::runtime_error("native column draw has no frame");
        // Rows the readback takes past the frame (the game asks for 1 + 224 * +1dc = 417 of a
        // 416-row frame) clamp to its last row, the battle entry capture's rule for texels past
        // its snapshot (the PS2 would read the graphics memory below the frame).
        if(capture.frameWidth<64*9 || capture.frameHeight<1 || capture.height>capture.frameHeight+16)throw std::runtime_error(std::format("native column draw has no copied frame of its size (object {:x} copied {} frame {}x{} height {})",capture.object,capture.copied,capture.frameWidth,capture.frameHeight,capture.height));
        const auto &s=capture.sprites[k];
        bozo::render::Material material;material.textured=false;material.fromFrame=1;material.source=capture.image;material.target=0;material.nearest=true;
        material.textureAlpha=false;material.blend=bozo::render::Material::Blend::Alpha;material.depthTest=false;material.depthWrite=false;
        material.clampU=material.clampV=true;   // the clamp rule above
        const float W=float(capture.frameWidth),H=float(capture.frameHeight);
        const bool right[6]={false,true,false,true,true,false},bottom[6]={false,false,true,false,true,true};
        std::array<bozo::render::Vertex,6> vertices;
        for(unsigned i=0;i<6;++i){auto &v=vertices[i];v.x=float(right[i]?s.x1:s.x0);v.y=float(bottom[i]?s.y1:s.y0);v.z=float(s.z);v.rgba=s.colour;
            v.u=(64.f*float(k)+(right[i]?s.u1:s.u0))/W;v.v=(bottom[i]?s.v1:s.v0)/H;}
        const auto stretch=frameStretch();const float *identity=stretch.data();
        bozo::render::Renderer::instance().draw(material,identity,vertices.data(),vertices.size());
        static unsigned traced=0;
        if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES") && traced++<12)
            std::fprintf(stderr,"[vp2s:screen] native column object=%x column=%u box=%d,%d,%d,%d colour=%08x frame=%llu\n",capture.object,k,s.x0,s.y0,s.x1,s.y1,s.colour,(unsigned long long)native.framesEnded());
    }
    // Headless runs with captures: probes read the newest published frame's depth at once (blocking reads), so the
    // same frames give the same lens flares on every run. Set at start-up (main).
    bool depthByPresent=false;
    bool nativeDepthSample(float gsX,float gsY,uint32_t &gsZ)override{
        // The window: the frame presented last, read back by tiles one present late (false before the
        // tile has been read; the probe then counts the sample as hidden). Headless without captures: no
        // renderer depth, every sample hidden.
        auto &renderer=bozo::render::Renderer::instance();
        if(!depthByPresent)return renderer.depthAt(gsX,gsY,gsZ);
#ifdef VP2S_BOZO_CAPTURE
        // Headless with captures: the frame published last (the PS2 reads the frame it just drew; the
        // native probe runs before this frame is drawn). A miss or an older frame's tile: the depthAt
        // call asked for this point's tiles; one present of that frame reads them, then answer.
        const auto published=renderer.published();if(!published)return false;
        if(renderer.depthAt(gsX,gsY,gsZ) && renderer.depthFrame()==published->serial)return true;
        if(!vp2s::presentNativeFrameForDepth())return false;
        return renderer.depthAt(gsX,gsY,gsZ) && renderer.depthFrame()==published->serial;
#else
        return false;
#endif
    }
    vp2s::NativeDepthBlurs depthBlurs;
    unsigned depthBlurDraws=0;
    vp2s::NativeDepthBlurs &nativeDepthBlurs()override{return depthBlurs;}
    void drawNativeDepthBlur(const vp2s::NativeDepthBlur &blur)override{flushDeferredModels();
        // Main 1152c0's multi-copy depth blur. The markers live in image 6, drawn
        // with the main frame's depth (the GS writes them into the frame's alpha,
        // which here is the presentation's coverage). Before each copy the frame's
        // RGB is snapshotted into image 6's RGB; the copy samples image 6 (RGB and
        // markers), offset, alpha-tested against AREF and depth-tested at its Z, into
        // the frame's RGB with ALPHA 0x44, and into image 6's alpha (As), as the GS
        // write of one RGBA frame would leave both.
        const auto target=scene.frameTarget();
        if(!target || int32_t(target->width)!=blur.width || int32_t(target->height)!=blur.height)
            throw std::runtime_error("native depth blur has no matching frame");
        static const bool skip=VP2S_ENV("VP2S_BOZO_DEPTH_BLUR_SKIP")!=nullptr;   // diagnostic comparison only
        if(skip)return;
        auto shown=blur;shown.width=int32_t(target->displayWidth());   // widescreen: the passes cover the shown width
        using bozo::render::Material;auto &renderer=bozo::render::Renderer::instance();
        const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
        constexpr uint8_t image=6;
        Material plane;plane.textured=false;plane.target=image;plane.frameDepth=true;plane.depthTest=true;plane.depthWrite=false;
        plane.gsBlend=true;plane.blendA=2;plane.blendB=2;plane.blendC=0;plane.blendD=0;plane.colourMask=8;   // alpha replaced
        Material snapshot;snapshot.textured=false;snapshot.fromFrame=1;snapshot.source=0;snapshot.target=image;snapshot.frameDepth=true;
        snapshot.nearest=true;snapshot.depthTest=false;snapshot.depthWrite=false;snapshot.blend=Material::Blend::Opaque;snapshot.colourMask=7;
        // The snapshot goes through a GS-size picture (image 1, the frame filter's scratch, written there before each
        // read): the frame's pixels averaged under each of its own (frameAverage; point samples sparkle as the camera
        // moves), then bilinear back to the frame's size. The copies are offset in GS pixels; from a picture sharper
        // than the GS's (a window's render scale) each offset copy showed as a doubled edge where the PS2 shows blur.
        // At GS size the two draws are an exact copy (checked: same pixels).
        Material reduce=snapshot;reduce.target=1;reduce.frameDepth=false;reduce.colourMask=0xf;reduce.nearest=false;reduce.frameAverage=true;
        reduce.targetWidth=uint16_t(std::lround(shown.width));reduce.targetHeight=uint16_t(blur.height);
        Material expand=snapshot;expand.source=1;expand.nearest=false;
        Material copy;copy.textured=false;copy.fromFrame=1;copy.source=image;copy.nearest=!blur.bilinear;copy.clampU=copy.clampV=true;
        copy.alphaTest=true;copy.alphaFunc=Material::AlphaFunc::GreaterEqual;copy.depthTest=true;copy.depthWrite=false;
        copy.gsBlend=true;copy.blendA=0;copy.blendB=1;copy.blendC=0;copy.blendD=1;copy.colourMask=7;
        bozo::render::Vertex whole[6];const float xy[6][2]={{0,0},{1,0},{0,1},{1,0},{1,1},{0,1}};
        for(unsigned i=0;i<6;++i){auto &v=whole[i];v.x=2048-shown.width/2+xy[i][0]*shown.width;v.y=2048-blur.height/2+xy[i][1]*blur.height;
            v.u=xy[i][0];v.v=xy[i][1];v.rgba=0x80808080;}
        for(const auto &pass:blur.passes){
            if(!pass.copy){const auto v=vp2s::nativeDepthBlurPlaneVertices(shown,pass);renderer.draw(plane,identity,v.data(),uint32_t(v.size()));continue;}
            renderer.draw(reduce,identity,whole,6);renderer.draw(expand,identity,whole,6);
            const auto v=vp2s::nativeDepthBlurCopyVertices(shown,pass);
            auto rgb=copy;rgb.alphaRef=pass.reference;renderer.draw(rgb,identity,v.data(),uint32_t(v.size()));
            auto alpha=rgb;alpha.target=image;alpha.frameDepth=true;alpha.colourMask=8;renderer.draw(alpha,identity,v.data(),uint32_t(v.size()));
        }
        if(++depthBlurDraws<=4 && VP2S_ENV("VP2S_BOZO_TRACE_QUEUES"))
            std::fprintf(stderr,"[vp2s:depth-blur] native context=%x passes=%zu %dx%d\n",blur.context,blur.passes.size(),blur.width,blur.height);
    }
    vp2s::NativeStateSetups stateSetups;
    vp2s::NativeStateSetups &nativeStateSetups()override{return stateSetups;}
    vp2s::NativeDebugFonts fonts;
    vp2s::NativeDebugFonts &nativeDebugFonts()override{return fonts;}
    vp2s::NativeAssets assets;
    vp2s::NativeAssets &nativeAssets()override{return assets;}
    vp2s::NativeScene scene;
    vp2s::NativeScene &nativeScene()override{return scene;}
    vp2s::NativeFramePublisher publisher;
    uint8_t displayPersistence=0x80;float buildingWidth=0,buildingHeight=0;
    // Co-op field ghosts (bozo/native_coop.h): each guest's see-through round token where their ghost flies, over the
    // finished frame (the frame's camera and target).
    void drawCoopGhosts(){
        if(vp2s::coop::players()<2)return;
        auto *rt=vp2s::coop::boundRuntime();const auto camera=scene.drawingCamera();const auto target=scene.frameTarget();
        if(!rt || !camera || !target)return;
        const auto list=vp2s::coop::ghosts(rt);if(list.empty())return;
        if(VP2S_ENV("VP2S_COOP_TRACE"))std::fprintf(stderr,"[vp2s:coop] draw camera %x target %ux%u\n",camera->object,unsigned(target->width),unsigned(target->height));
        const float width=2*(2048.f-camera->viewport[0]),height=2*(2048.f-camera->viewport[1]);
        if(width<=16 || height<=16 || width>=4096 || height>=4096)return;
        float m[16];const auto &sc=camera->screen;
        for(unsigned c=0;c<4;++c){m[4*c]=sc[c]*target->width/width+(1-target->width/width)*2048.f*sc[12+c];
            m[4*c+1]=sc[4+c]*target->height/height+(1-target->height/height)*2048.f*sc[12+c];m[4*c+2]=sc[8+c];m[4*c+3]=sc[12+c];}
        const auto &vw=camera->view;
        for(const auto &g:list){
            float v[3];for(int r=0;r<3;++r)v[r]=vw[4*r]*g.x+vw[4*r+1]*g.y+vw[4*r+2]*g.z+vw[4*r+3];   // row-major (native_models.cpp)
            // A disc (user 2026-12-16: "a circle mask"): a fan of kSegments around the centre, the portrait's UVs on the
            // same circle. Rim points first, then the centre (index kSegments). Its height is the projected kGhostHalfSize;
            // clamped to 5..10 % of the frame height (a near ghost must not cover the screen, a far one stays visible);
            // its width makes it round as shown (the frame's GS pixels are not square: target width x height is shown 4:3).
            constexpr float half=vp2s::coop::kGhostHalfSize;constexpr int kSegments=24;
            const auto project=[&](float px,float py,float pz,float &x,float &y){
                const float cx=m[0]*px+m[4]*py+m[8]*pz+m[12],cy=m[1]*px+m[5]*py+m[9]*pz+m[13],w=m[3]*px+m[7]*py+m[11]*pz+m[15];
                if(!(w>1e-3f))return false;x=cx/w;y=cy/w;return true;};
            float sx[kSegments+1],sy[kSegments+1],cu[kSegments+1],cv[kSegments+1],topX,topY;
            const bool behind=!project(v[0],v[1],v[2],sx[kSegments],sy[kSegments]) || !project(v[0],v[1]-half,v[2],topX,topY);
            if(!behind){
                const float ry=std::clamp(std::abs(sy[kSegments]-topY),0.05f*target->height,0.10f*target->height),rx=ry*target->width/(4.f/3.f*target->height);
                cu[kSegments]=cv[kSegments]=0.5f;
                for(int k=0;k<kSegments;++k){const float a=6.2831853f*k/kSegments,c=std::cos(a),sn=std::sin(a);
                    sx[k]=sx[kSegments]+c*rx;sy[k]=sy[kSegments]+sn*ry;cu[k]=0.5f+0.5f*c;cv[k]=0.5f+0.5f*sn;}}
            if(VP2S_ENV("VP2S_COOP_TRACE"))std::fprintf(stderr,"[vp2s:coop] ghost %d world %.0f %.0f %.0f view %.0f %.0f %.0f screen %.0f %.0f portrait %u%s\n",
                g.player,g.x,g.y,g.z,v[0],v[1],v[2],behind?0.f:sx[kSegments],behind?0.f:sy[kSegments],unsigned(g.portrait),behind?" behind":"");
            if(behind)continue;
            {const uint32_t tint[4]={0xffffff,0x30ff60,0xff6030,0x3060ff};   // the token's colour (R low byte)
             const float ry=std::abs(sy[0+kSegments/4]-sy[kSegments]);
             coopLabel(sx[kSegments],sy[kSegments]-ry-2,vp2s::coop::playerName(g.player),tint[g.player&3]);}
            bozo::render::Material mat;mat.depthTest=false;mat.depthWrite=false;mat.alphaBlend=true;mat.blend=bozo::render::Material::Blend::Alpha;mat.colourMask=7;
            std::shared_ptr<const bozo::render::Texture> picture;
            if(g.portrait)try{picture=textures.load({0x30327076,g.portrait})->picture(0);}catch(const std::exception &){}
            // The player's colour (R low byte) as a disc, and the portrait (a cut-out head) over it, cut to the same circle:
            // a round token. Without a known portrait the disc alone, stronger.
            const uint32_t tint[4]={0,0x30ff60,0xff6030,0x3060ff};
            const auto fan=[&](uint32_t rgba,bozo::render::Vertex *q){
                for(int t=0;t<kSegments;++t)for(int i=0;i<3;++i){const int k=i==0?kSegments:(t+i-1)%kSegments;auto &o=q[3*t+i];
                    o.x=sx[k];o.y=sy[k];o.u=cu[k];o.v=cv[k];o.rgba=rgba;}};
            const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
            bozo::render::Vertex q[3*kSegments];
            mat.textured=false;fan((picture?0x30000000u:0x50000000u)|tint[g.player&3],q);bozo::render::Renderer::instance().draw(mat,identity,q,3*kSegments);
            if(picture){mat.textured=true;mat.textureAlpha=true;mat.clampU=true;mat.clampV=true;fan(0x60808080u,q);drawTextured(mat,identity,q,3*kSegments,std::move(picture));}
        }
    }
    void setNativeDisplayPersistence(uint8_t alpha)override{displayPersistence=alpha;}
    bool displayOff=false;   // the finished frame's display output is off (PMODE): it shows black
    void setNativeDisplayOff(bool off)override{displayOff=off;}
    void beginNativeFrame(const vp2s::NativeFrameTarget &target)override{
        if(scene.offscreenTarget())throw std::runtime_error("native offscreen target still selected at the next frame");
        flushDeferredModels();
        drawCoopGhosts();publishCoopLabels();
        // The display copy's afterimage (see setNativeDisplayPersistence): shown = previous + (new - previous) a / 128.
        // Natively the previous presentation goes over the finished frame with weight (128 - a) / 128, colour only (the
        // frame's alpha is the presenter's circuit flag); the next presentation then holds the blend, as the display
        // buffers do. GS arithmetic truncates on the other side of the sum: at most one step apart.
        if(displayPersistence<0x80 && buildingWidth>0 && buildingHeight>0){
            bozo::render::Material m;m.textured=false;m.fromFrame=1;m.source=bozo::render::Material::kPreviousFrame;m.target=0;m.nearest=true;
            m.textureAlpha=false;m.blend=bozo::render::Material::Blend::Alpha;m.depthTest=false;m.depthWrite=false;m.colourMask=7;
            const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};const float xy[6][2]={{0,0},{1,0},{0,1},{1,0},{1,1},{0,1}};
            const uint32_t weight=uint32_t(0x80-displayPersistence);
            bozo::render::Vertex v[6];for(unsigned i=0;i<6;++i){v[i].x=2048-buildingWidth/2+xy[i][0]*buildingWidth;v[i].y=2048-buildingHeight/2+xy[i][1]*buildingHeight;
                v[i].u=xy[i][0];v[i].v=xy[i][1];v[i].rgba=0x808080u|weight<<24;}
            bozo::render::Renderer::instance().draw(m,identity,v,6);
        }
        displayPersistence=0x80;
        if(displayOff && buildingWidth>0 && buildingHeight>0){
            bozo::render::Material m;m.textured=false;m.directColour=true;m.depthTest=false;m.depthWrite=false;m.alphaBlend=false;
            m.blend=bozo::render::Material::Blend::Opaque;
            const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};const float xy[6][2]={{0,0},{1,0},{0,1},{1,0},{1,1},{0,1}};
            bozo::render::Vertex v[6];for(unsigned i=0;i<6;++i){v[i].x=2048-buildingWidth/2+xy[i][0]*buildingWidth;
                v[i].y=2048-buildingHeight/2+xy[i][1]*buildingHeight;v[i].rgba=0x80000000u;}
            bozo::render::Renderer::instance().clearClip();bozo::render::Renderer::instance().draw(m,identity,v,6);
            if(VP2S_ENV("VP2S_BOZO_TRACE_ORDER"))std::fprintf(stderr,"[vp2s:order] frame %llu display off\n",static_cast<unsigned long long>(native.framesEnded()));
        }
        displayOff=false;
        if(VP2S_ENV("VP2S_BOZO_TRACE_ORDER"))std::fprintf(stderr,"[vp2s:order] frame %llu begin (publishes the list so far)\n",static_cast<unsigned long long>(native.framesEnded()));
        publisher.next(target);buildingWidth=float(target.displayWidth());buildingHeight=float(target.height);bozo::render::Renderer::instance().clearClip();sceneClip={};sceneClipBox={};vp2s::uiAnchors().nextFrame();
        // The target's own clear, first in the frame (its packet: sprite strips over the frame, TEST ALWAYS, Z 0 = the
        // renderer's cleared depth). Colour only: the presenter reads the frame's alpha 0 as "circuit 2 shows" (menus).
        bozo::render::Material m;m.textured=false;m.directColour=true;m.depthTest=false;m.depthWrite=false;m.alphaBlend=false;
        m.blend=bozo::render::Material::Blend::Opaque;m.colourMask=7;
        const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};const float xy[6][2]={{0,0},{1,0},{0,1},{1,0},{1,1},{0,1}};
        bozo::render::Vertex v[6];for(unsigned i=0;i<6;++i){v[i].x=2048-target.displayWidth()/2+xy[i][0]*target.displayWidth();v[i].y=2048-target.height/2+xy[i][1]*target.height;
            v[i].rgba=target.clearColour;}
        bozo::render::Renderer::instance().draw(m,identity,v,6);
    }
    void drawNativeBrightness(const vp2s::NativeBrightness &effect)override{flushDeferredModels();
        if(VP2S_ENV("VP2S_BOZO_TRACE_ORDER"))std::fprintf(stderr,"[vp2s:order] frame %llu brightness %x enabled %d gain %g/%g/%g high %g low %g\n",static_cast<unsigned long long>(native.framesEnded()),effect.object,int(effect.enabled),
            effect.gain[0],effect.gain[1],effect.gain[2],effect.high[0]*255,effect.low[0]*255);
        const auto target=scene.frameTarget();
        if(!target)throw std::runtime_error("native brightness has no active frame");
        static const bool skipBrightness=VP2S_ENV("VP2S_BOZO_BRIGHTNESS_SKIP")!=nullptr;   // diagnostic comparison only
        if(!effect.enabled || skipBrightness)return;
        bozo::render::Material material;material.textured=false;
        material.fromFrame=1;material.nearest=true;material.depthTest=false;material.depthWrite=false;
        material.blend=bozo::render::Material::Blend::Opaque;material.colourMask=7;material.levels.enabled=true;
        std::copy(effect.gain.begin(),effect.gain.end(),material.levels.gain);
        std::copy(effect.high.begin(),effect.high.end(),material.levels.high);
        std::copy(effect.low.begin(),effect.low.end(),material.levels.low);
        const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
        const float xy[6][2]={{0,0},{1,0},{0,1},{1,0},{1,1},{0,1}};
        bozo::render::Vertex vertices[6];
        for(unsigned i=0;i<6;++i){
            vertices[i].x=2048-target->displayWidth()/2+xy[i][0]*target->displayWidth();
            vertices[i].y=2048-target->height/2+xy[i][1]*target->height;
            vertices[i].u=xy[i][0];vertices[i].v=xy[i][1];vertices[i].rgba=0x80808080;
        }
        bozo::render::Renderer::instance().draw(material,identity,vertices,6);
    }
    vp2s::NativeTextures textures{std::filesystem::path(VP2S_IMAGES).parent_path().parent_path()/"vp2_textures",std::filesystem::path(VP2S_IMAGES).parent_path()/"textures.manifest"};
    vp2s::NativeTextures &nativeTextures()override{return textures;}
    vp2s::ProceduralRandom procedural;
    vp2s::ProceduralRandom &proceduralRandom()override{return procedural;}
    vp2s::bootstrap::Tables startupTables{};
    const vp2s::bootstrap::Tables &bootstrapTables() const override{return startupTables;}
    vp2s::ModuleBuffers moduleStorage;
    std::unique_ptr<vp2s::NativeServiceModules> serviceModules;
    vp2s::ModuleBuffers &moduleBuffers() override {return moduleStorage;}
    void validateNativeTransfer(uint32_t destination,size_t bytes) override {
        if(destination>=0x40000000)moduleStorage.validate(destination,bytes);
        else {
            if(bytes>UINT32_MAX)throw std::runtime_error("native sound buffer transfer is too large");
            dbc->allocatedBuffer(destination,static_cast<uint32_t>(bytes));
        }
    }
    void copyNativeTransfer(uint32_t destination,std::span<const uint8_t> data) override {
        validateNativeTransfer(destination,data.size());
        if(destination>=0x40000000)moduleStorage.copy(destination,data);
        else {auto to=dbc->allocatedBuffer(destination,static_cast<uint32_t>(data.size()));
            std::copy(data.begin(),data.end(),to.begin());}
    }
    uint32_t submitNativeCommand(uint32_t command,std::span<const uint8_t> data) override {
        return dbc->submitCommand(command,data);
    }
    vp2s::ModuleResult loadNativeModule(const std::string &path,std::span<const uint8_t>) override {
        throw std::runtime_error("unported native service module: "+path);
    }
    vp2s::ModuleResult loadNativeModuleBuffer(uint32_t handle,std::span<const uint8_t> args) override {
        return serviceModules->loadBuffer(moduleStorage.view(handle),args);
    }
    uint32_t seed=0;
    uint32_t bootSeed() const override { return seed; }
    bozo::host::FreeHost native;
    vp2s::ControllerBridge controller;
    std::unique_ptr<bozo::native::irx::CompiledLibraries> dbc;
    uint64_t texturePrefetch=0;   // frames seen by the texture pack prefetch (onFrame)
    // The packs' prefetches run on their own thread (native_asset_pack.h). Declared after the packs: it stops
    // before they go.
    vp2s::AssetPrefetcher prefetcher;
    vp2s::NativeCommandReplies replies;
    vp2s::TimerClock sdkClock;
    vp2s::TimerClock &timerClock() override { return sdkClock; }
    vp2s::Settings preferences;
    vp2s::Settings &settings() override { return preferences; }
    explicit StrictHost(const bozo::host::FreeOptions &options) : native(options),controller(native.libraries()) {
        // Fonts no offline pack holds (a language disc's) are converted in RAM with the offline glyph palette.
        glyphs.setPaletteSource([this]()->std::optional<std::array<uint32_t,256>>{try{return textures.load({0x00494853,0x41})->palette;}catch(const std::exception &){return std::nullopt;}});
        std::ifstream startup(std::filesystem::path(VP2S_IMAGES)/"bootstrap.bin",std::ios::binary);
        char magic[4];uint32_t tableBytes=0;
        if(!startup.read(magic,4) || std::memcmp(magic,"VPBK",4) ||
           !startup.read(reinterpret_cast<char *>(&tableBytes),4) || tableBytes!=sizeof(startupTables) ||
           !startup.read(reinterpret_cast<char *>(&startupTables),sizeof(startupTables)))
            throw std::runtime_error("private native startup tables are missing or invalid");
        dbc=std::make_unique<bozo::native::irx::CompiledLibraries>(native.libraries(),0x80000);
        dbc->useReadyAudioCompletions();
        dbc->useNativeFrameCallbacks();
        dbc->useNativeDiscFiles();
        native.onFrame=[this](uint64_t,const R5900Context *){dbc->notifyFrameCompleted();
            // The textures (455 MB) stay in memory: asked for at the first frame and every 30 s of game time again
            // (Windows drops a file's pages when other programs need memory; asking for pages it holds costs no read).
            if(texturePrefetch++%1800==0 && !VP2S_ENV("VP2S_ASSET_NO_PREFETCH")){
                const bool first=texturePrefetch==1;
                prefetcher.post([this,first]{const auto bytes=textures.assetPack().prefetchAll()+glyphs.assetPack().prefetchAll();
                    if(first && bytes)std::fprintf(stderr,"[vp2s:assets] textures kept in memory: %llu MB\n",(unsigned long long)(bytes>>20));});
            }};
        addVp2DbcImage(*dbc);
        addVp2ControllerImage(*dbc);controller.bind(*dbc);
        addVp2SoundImage(*dbc);
        addVp2CsmImage(*dbc);
        addVp2CsdImage(*dbc);
        addVp2CsiImage(*dbc);
        const auto root=std::filesystem::path(VP2S_IMAGES).parent_path().parent_path()/"extract/iop";
        serviceModules=std::make_unique<vp2s::NativeServiceModules>(root,[this]{
            return native.libraries().find("scePadInit") && native.libraries().find("sceMcInit");},
            [this](std::string_view name,std::span<const uint8_t> args){
                if(!args.empty())throw std::runtime_error("unported native controller/DBC startup arguments");
                if(dbc->startImage(std::string(name)+";1")<=0)throw std::runtime_error("native DBC initialization failed");
                // DBC's guarded initialization and the replacement native
                // controller entry both return zero after successful setup.
                return 0;
            });
        auto &sif=native.libraries().sif;
        sif.allocateBuffer=[this](uint32_t bytes){return moduleStorage.allocate(bytes);};
        sif.freeBuffer=[this](uint32_t h){return moduleStorage.release(h);};
        sif.transfer=[this](uint32_t to,const uint8_t *data,uint32_t bytes){copyNativeTransfer(to,{data,bytes});};
        sif.resetProvider=[this]{moduleStorage.reset();serviceModules->reset();dbc->reset();controller.reset();replies.reset();};
        sif.receiveCommand=[this](uint32_t command,std::span<const uint8_t> data,uint32_t to,std::span<const uint8_t> extra){
            return replies.submit(native.libraries(),command,data,to,extra);
        };
        native.libraries().audioProvider=[this](uint64_t cycle){return dbc->advanceTo(cycle);};
        // The engine's texture dump (PS2X_TEXTURE_DUMP): the game's art as <identity>.png, the start of a texture pack.
        vp2s::texturePictureMade=[](const bozo::render::Texture &t,const std::string &source){
            if(bozo::render::TextureDump::instance().active())bozo::render::TextureDump::instance().note(t,source);};
        // A disc read runs while the game's other threads go on, as on a PS2: the field's loader thread streams the
        // map ahead (1.6 MB on the Dipan slope), and charging its drive time to the caller stopped the main thread
        // for up to 19 fields, which the game then took as one movement step (the leader sped up on slopes).
        // VP2S_CD_CALLER_TIME=1: the old timing, for comparison.
        native.libraries().cd.timedCompletion=!VP2S_ENV("VP2S_CD_CALLER_TIME");
        sif.moduleLoader=[this](const std::string &path){return loadNativeModule(path,{}).id;};
        if(const char *specified=VP2S_ENV("VP2S_BOZO_SEED")) {
            const char *end=specified+std::char_traits<char>::length(specified);
            auto parsed=std::from_chars(specified,end,seed);
            if(parsed.ec!=std::errc{} || parsed.ptr!=end || specified==end)
                throw std::runtime_error("VP2S_BOZO_SEED must be an unsigned decimal 32-bit seed");
        } else seed=std::random_device{}();
    }
    void boundaryHash(bozo::ee::Dispatcher &d) {
        if(!VP2S_ENV("VP2S_BOZO_BOUNDARY_HASH")) return;
        uint64_t hash=14695981039346656037ull;
        const auto *ram=d.runtime().memory.flat();
        for(uint32_t i=0;i<bozo::kFlatBytes;++i) { hash^=ram[i];hash*=1099511628211ull; }
        std::fprintf(stderr,"[vp2s:bozo] boundary RAM hash=%016llx\n",(unsigned long long)hash);
    }
    unsigned traceLibrary=0;
    // Diagnostic: VP2S_BOZO_WATCH also reports library calls that changed the
    // watched 16 bytes, and changes made by compiled code between two calls.
    uint32_t watchSeen[4]={};bool watchPrimed=false;
    void watchLibrary(bozo::ee::Dispatcher &d,R5900Context *c,uint32_t target,const char *when) {
        static const uint32_t watch=[]{const char *v=VP2S_ENV("VP2S_BOZO_WATCH");return v?uint32_t(std::strtoul(v,nullptr,16))&~15u:0u;}();
        if(!watch)return;
        uint32_t now[4]={};if(const auto *p=vp2s::guestBytes(&d.runtime(),watch,16))std::memcpy(now,p,16);
        if(watchPrimed && std::memcmp(now,watchSeen,16))
            std::fprintf(stderr,"[vp2s:watch] %s library %x ra=%x a0=%x a1=%x a2=%x frames=%llu: %08x %08x %08x %08x -> %08x %08x %08x %08x\n",when,target,c->r[31].uw[0],
                c->r[4].uw[0],c->r[5].uw[0],c->r[6].uw[0],(unsigned long long)native.framesEnded(),watchSeen[0],watchSeen[1],watchSeen[2],watchSeen[3],now[0],now[1],now[2],now[3]);
        std::memcpy(watchSeen,now,16);watchPrimed=true;
    }
    void libraryCall(bozo::ee::Dispatcher &d,R5900Context *c,uint32_t target) override {
        watchLibrary(d,c,target,"before");
        struct WatchAfter{StrictHost *self;bozo::ee::Dispatcher &d;R5900Context *c;uint32_t target;
            ~WatchAfter(){self->watchLibrary(d,c,target,"during");}} watchAfter{this,d,c,target};
        if(vp2s::nativeMediaLibrary(c,&d.runtime(),target))return;
        if(vp2s::nativeBoxPairLibrary(c,&d.runtime(),target))return;
        if(vp2s::nativeSprWriterLibrary(c,&d.runtime(),target))return;
        // The shared libmpeg wrapper retains a TMB-specific reference ABI and
        // an IPU-demand flag. VP2S needs its native media provider first.
        if(target==0x1ef6f8 || target==0x1f02a0 || target==0x1f0398 || target==0x1f0438 || target==0x1f0510 || target==0x1f4590 || target==0x1f4990)
            throw std::runtime_error(std::format("native VP2S MPEG provider required at {:x} ra={:x}",target,c->r[31].uw[0]));
        if(overlayExternals.contains(target))throw std::runtime_error(std::format("native VP2S overlay library owner required at {:x}",target));
        // A generic SDK retirement cannot establish VP2S source ownership.
        // Known producers publish offline assets before retiring their transport.
        if(target==0x122bf8u)
            throw std::runtime_error(std::format("native VP2S image owner required at {:x} ra={:x} a0={:x} a1={:x} (last image enqueue ra={:x} source={:x} count={} owner={:x})",target,c->r[31].uw[0],c->r[4].uw[0],c->r[5].uw[0],
                lastImageEnqueue[0],lastImageEnqueue[1],lastImageEnqueue[2],lastImageEnqueue[3]));
        if(target==0x123220u || target==0x123550u || target==0x1235b8u || target==0x123630u || target==0x1237f0u){
            std::string detail;
            if(c->r[31].uw[0]==0x112fc0){
                // Type-2 queue entry: the 1152c0 multi-copy frame effect's packet (ctx = *(35de60)).
                const auto word=[&](uint32_t at){uint32_t v=0;if(const auto *p=vp2s::guestBytes(&d.runtime(),at,4))std::memcpy(&v,p,4);return v;};
                const auto ctx=word(0x35de60),flags=word(ctx+0x3e7c);float r0,r1;const auto f0=word(ctx+0x3e80),f1=word(ctx+0x3e84);std::memcpy(&r0,&f0,4);std::memcpy(&r1,&f1,4);
                detail=std::format(" [effect ctx={:x} on/planes/final/n={:08x} r={}..{} final={:x} frame={:x} 3c70={:x} 3c74={:x} 3c77={:x} size={}x{} near:",ctx,flags,r0,r1,word(ctx+0x3e88),
                    word(ctx+0x1e0)&0xffff,word(ctx+0x3c70)&0xffff,word(ctx+0x3c74)&0xffff,(word(ctx+0x3c74)>>24)&0xff,int16_t(word(ctx+0x3c6c)),int16_t(word(ctx+0x3c6e)));
                for(unsigned i=0;i<8;++i)detail+=std::format(" {:x}",word(ctx+0x3e8c+4*i));
                detail+=" far:";for(unsigned i=0;i<8;++i)detail+=std::format(" {:x}",word(ctx+0x3ecc+4*i));
                detail+=std::format(" owner={:x}]",c->r[17].uw[0]);
            }
            if(c->r[31].uw[0]==0x112fe0){
                // Type-3 queue entry: a source-chain DMA (s1); each REF with its asset origin.
                const auto qword=[&](uint32_t at){uint64_t v=0;if(const auto *p=vp2s::guestBytes(&d.runtime(),at,8))std::memcpy(&v,p,8);return v;};
                detail=" [chain";uint32_t at=c->r[17].uw[0]&0x1ffffff;
                for(unsigned k=0;k<8;++k){const auto tag=qword(at);const unsigned id=unsigned(tag>>28)&7,qwc=unsigned(tag&0xffff);const auto address=uint32_t(tag>>32)&0x1ffffff;
                    const auto origin=nativeAssets().origin(address);
                    detail+=std::format(" {}:{:x}/{:x}",id,address,qwc);
                    if(origin)detail+=std::format("(asset {}/{:x}+{:x})",origin->part,origin->disc,origin->offset);
                    // CNT's payload follows its tag (data, not tags); NEXT goes to its address.
                    if(id==7 || id==0)break;at=id==1?at+16+16*qwc:id==2?address:at+16;}
                // The queue (s2) entry being run: +0 type, +4 chain, +8 t0, +c owner (1131c0's t1).
                const auto word=[&](uint32_t a){uint32_t v=0;if(const auto *p=vp2s::guestBytes(&d.runtime(),a,4))std::memcpy(&v,p,4);return v;};
                const auto queue=c->r[18].uw[0],entry=word(queue+4)+16*uint32_t(int16_t(word(queue+8)>>16));
                const auto owner=word(entry+0xc);
                detail+=std::format("] [entry {:x} owner={:x} class={:x} {:x}]",entry,owner,owner?word(owner):0u,owner?word(owner+4):0u);
            }
            throw std::runtime_error(std::format("native VP2S draw/data owner required at {:x} ra={:x}{}",target,c->r[31].uw[0],detail));
        }
        if(target==0x122160u || target==0x1224d0u)
            throw std::runtime_error(std::format("native VP2S display owner required at {:x} ra={:x}",target,c->r[31].uw[0]));
        if(target==0x122ab8u){
            // sceGsSetDefStoreImage builds no packet natively: the readback node's
            // request is recorded here and served from native depth at its enqueue.
            depthProbes.request(c);
            bozo::render::Renderer::instance().wantDepth();
            if(VP2S_ENV("VP2S_BOZO_TRACE_READBACK"))
                std::fprintf(stderr,"[vp2s:readback] request packet=%x sbp=%x sbw=%x psm=%x x=%d y=%d w=%d h=%d frames=%llu\n",c->r[4].uw[0],c->r[5].uw[0],c->r[6].uw[0],c->r[7].uw[0],
                    c->r[8].sw[0],c->r[9].sw[0],c->r[10].sw[0],c->r[11].sw[0],(unsigned long long)native.framesEnded());
        }
        if(VP2S_ENV("VP2S_BOZO_TRACE_CALLS") && traceLibrary++<160)
            std::fprintf(stderr,"[vp2s:call] pc=%x ra=%x a0=%x a1=%x\n",target,c->r[31].uw[0],c->r[4].uw[0],c->r[5].uw[0]);
        const uint32_t a0=c->r[4].uw[0],a1=c->r[5].uw[0],a2=c->r[6].uw[0];
        // Diagnostic: VP2S_BOZO_TRACE_DISC_ANY=<lo>-<hi> (hex) reports any library call with a0 in that range (sceCdRead,
        // sceCdReadIOPm, sceCdStStart... take the sector first).
        if(static const auto any=[]{std::pair<uint32_t,uint32_t> r{1,0};if(const char *v=VP2S_ENV("VP2S_BOZO_TRACE_DISC_ANY")){char *e=nullptr;
                r.first=uint32_t(std::strtoul(v,&e,16));if(e && *e=='-')r.second=uint32_t(std::strtoul(e+1,nullptr,16));}return r;}();
           a0>=any.first && a0<=any.second)
            std::fprintf(stderr,"[vp2s:discany] lib=%x lbn=%x a1=%x a2=%x ra=%x frame=%llu\n",target,a0,a1,a2,c->r[31].uw[0],(unsigned long long)native.framesEnded());
        // Diagnostic: VP2S_BOZO_WATCH_LIB=<hex address> reports the library call at which the word there was found
        // changed (the change happened in guest code since the previous library call, whose target is printed too).
        if(static const uint32_t watch=[]{const char *v=VP2S_ENV("VP2S_BOZO_WATCH_LIB");return v?uint32_t(std::strtoul(v,nullptr,16)):0u;}();watch){
            static uint32_t last=0,lastTarget=0,lastRa=0;uint32_t now=0;
            if(const auto *p=vp2s::guestBytes(&d.runtime(),watch,4))std::memcpy(&now,p,4);
            if(now!=last)std::fprintf(stderr,"[vp2s:watch] %x: %08x -> %08x before library %x (ra=%x a0=%x a1=%x a2=%x); previous library %x ra=%x frame=%llu\n",
                watch,last,now,target,c->r[31].uw[0],a0,a1,a2,lastTarget,lastRa,(unsigned long long)native.framesEnded());
            last=now;lastTarget=target;lastRa=c->r[31].uw[0];}
        const uint32_t assetWorker=c->r[31].uw[0]==0x1059a8?c->r[17].uw[0]:0;
        if((target==0x132c88u || target==0x132e40u) && a2>0x2000000u)   // diagnostic: a copy/fill larger than RAM names its caller
            std::fprintf(stderr,"[vp2s:bozo] library %x size %x: ra=%x a0=%x a1=%x sp=%x s0..s3=%x %x %x %x\n",target,a2,c->r[31].uw[0],a0,a1,
                c->r[29].uw[0],c->r[16].uw[0],c->r[17].uw[0],c->r[18].uw[0],c->r[19].uw[0]);
        // A text language: its files in the game's table as soon as the boot code decrypted it (file 8, the system font, is
        // read right after), not only between frames.
        if(vp2s::textTablePending())vp2s::applyLanguages(&d.runtime(),native.libraries().cd.disc,native.libraries().cd.imagePath);
        vp2s::patchTextSizes(&d.runtime());
        // memcpy / memset on a moved record (decomp/moved.h): the library runs with no bytes (its return, pc and clock as
        // ever), the bytes move on the record's native copy.
        const bool movedBytes=vp2s::decomp::moved::nativeLibrary(target,c);
        // A disc read or a copy / fill over an overlay's moved record (the battle core loaded over mod003's field
        // manager): the record is let go, the bytes there are the new overlay's.
        vp2s::decomp::moved::libraryArguments(c,target);   // a moved heap object a library is given: back in RAM
        if(target==0x12a360u)vp2s::decomp::moved::overwritten(&d.runtime(),a2,a1*2048u);
        else if(!movedBytes && (target==0x132c88u || target==0x132e40u))vp2s::decomp::moved::overwritten(&d.runtime(),a0,a2);
        vp2s::decomp::moved::libraryGiven();
        const auto sizeRegister=c->r[6];
        if(movedBytes)c->r[6].ud[0]=0;
        try{native.libraryCall(d,c,target);}catch(const std::exception &e){
            // Diagnostic: the failing library call's arguments and caller.
            std::fprintf(stderr,"[vp2s:bozo] library %x failed: ra=%x a0=%x a1=%x a2=%x sp=%x s0..s3=%x %x %x %x\n",target,c->r[31].uw[0],a0,a1,a2,
                c->r[29].uw[0],c->r[16].uw[0],c->r[17].uw[0],c->r[18].uw[0],c->r[19].uw[0]);
            throw;}
        if(movedBytes){c->r[6]=sizeRegister;vp2s::decomp::moved::libraryBytes(&d.runtime(),target,a0,a1,a2);}
        if(target==0x12a360u){
            // The native CD library copies bytes synchronously before charging
            // the actual read duration; failed reads publish no provenance.
            if(c->r[2].uw[0]==1 && native.libraries().cd.error==0 &&
               uint64_t(native.libraries().cd.readBytes)==uint64_t(a1)*2048){
                assets.discRead(a2,a1,a0);
                // A language disc's file (native_language.h): its bytes in place of the zeros past the image, and its
                // chains identical on the USA disc named as those. After a save state the disc opens at its first read:
                // the languages are laid then (the frame hook found it closed), before the read is answered.
                if(vp2s::textTablePending())vp2s::applyLanguages(&d.runtime(),native.libraries().cd.disc,native.libraries().cd.imagePath);
                if(auto served=vp2s::languageRead(a0,a1)){
                    auto *to=static_cast<uint8_t *>(d.runtime().memory.hostPointer(vp2s::NativeAssets::address(a2),uint32_t(served->bytes.size())));   // raw RAM
                    if(!to)throw std::runtime_error("language disc read outside EE RAM");
                    std::memcpy(to,served->bytes.data(),served->bytes.size());
                    for(const auto &p:served->pieces)assets.relabel(a2+p.at,p.length,vp2s::AssetOrigin{vp2s::AssetOrigin::Kind::Disc,p.usaByte,0,0});
                }
            }
            // The meshes and particle materials converted from these sectors are decoded frames later (19 on the warp
            // to map 13): Windows reads them from their packs meanwhile; the request itself runs on the prefetcher.
            if(c->r[2].uw[0]==1 && !VP2S_ENV("VP2S_ASSET_NO_PREFETCH")){
                const uint64_t from=uint64_t(a0)*2048,to=from+uint64_t(a1)*2048;
                prefetcher.post([this,from,to]{models.assetPack().prefetchDisc(from,to);particleDraws.assetPack().prefetchDisc(from,to);});
            }
            // Diagnostic: VP2S_BOZO_TRACE_DISC=<lo>-<hi> (hex sectors) reports each read starting in that range.
            static const auto traceDisc=[]{std::pair<uint32_t,uint32_t> r{1,0};if(const char *v=VP2S_ENV("VP2S_BOZO_TRACE_DISC")){char *e=nullptr;
                r.first=uint32_t(std::strtoul(v,&e,16));if(e && *e=='-')r.second=uint32_t(std::strtoul(e+1,nullptr,16));}return r;}();
            if(a0>=traceDisc.first && a0<=traceDisc.second)
            {std::string stack;   // the code addresses on the first 0x400 stack bytes: the path to the read
                for(uint32_t k=0;k<0x400;k+=4)if(const auto *p=vp2s::guestBytes(&d.runtime(),c->r[29].uw[0]+k,4)){uint32_t v;std::memcpy(&v,p,4);
                    if(v>=0x100000 && v<0x600000 && !(v&3))stack+=std::format(" {:x}",v);}
                std::fprintf(stderr,"[vp2s:disc] read lbn=%x sectors=%x to=%x ra=%x frame=%llu stack:%s\n",a0,a1,a2,c->r[31].uw[0],(unsigned long long)native.framesEnded(),stack.c_str());}
        }else if(target==0x132c88u || target==0x132e40u){
            try{if(target==0x132c88u)assets.copy(a0,a1,a2,assetWorker);else assets.overwrite(a0,a2);}
            catch(const std::runtime_error &e){throw std::runtime_error(std::format("{} [asset library={:x} caller={:x} destination={:x} source/fill={:x} bytes={:x}]",e.what(),target,c->r[31].uw[0],a0,a1,a2));}
        }
    }
    void vu0Microprogram(bozo::ee::Dispatcher &,R5900Context *c,uint32_t address) override {
        if(vp2s::decomp::vu0Program(c,address))return;      // (of the drafts: the port's handlers answer it first)
        throw std::runtime_error(std::format("unported VP2S VU0 algorithm {:x} at pc={:x}",address,c->pc));
    }
    void ioRead(bozo::ee::Dispatcher &d,R5900Context *c,uint32_t address,uint32_t,uint64_t[2]) override {
        boundaryHash(d);
        // Diagnostic: the code addresses on the first 0x200 stack bytes (saved return addresses) name the path.
        std::string stack;
        for(uint32_t k=0;k<0x200;k+=4)if(const auto *p=vp2s::guestBytes(&d.runtime(),c->r[29].uw[0]+k,4)){uint32_t v;std::memcpy(&v,p,4);
            if(v>=0x100000 && v<0x600000 && !(v&3))stack+=std::format(" sp+{:x}={:x}",k,v);}
        throw std::runtime_error(std::format("unported device read {:x} at pc={:x} (ra {:x}, a0 {:x}, t9 {:x}, sp {:x}) stack:{}",address,c->pc,c->r[31].uw[0],c->r[4].uw[0],c->r[25].uw[0],c->r[29].uw[0],stack));
    }
    void ioWrite(bozo::ee::Dispatcher &d,R5900Context *c,uint32_t address,uint32_t,const uint64_t[2]) override {
        if(address==0x1000b420 && VP2S_ENV("VP2S_BOZO_TRACE_CALLS")){
            const auto &mpeg=native.libraries().mpeg;
            std::fprintf(stderr,"[vp2s:movie-probe] reset-object=%x native-active=%u mp=%x decoder=%u delivered=%u\n",c->r[4].uw[0],mpeg.active,mpeg.mp,bool(mpeg.decoder),mpeg.delivered);
        }
        boundaryHash(d);
        if(VP2S_ENV("VP2S_BOZO_TRACE_CALLS"))
            std::fprintf(stderr,"[vp2s:device] pc=%x a0=%x a1=%x ra=%x frames=%llu\n",
                         c->pc,c->r[4].uw[0],c->r[5].uw[0],c->r[31].uw[0],
                         (unsigned long long)native.framesEnded());
        // Diagnostic: s0..s7 and the code addresses found on the first 0x200 stack
        // bytes (saved return addresses), so a virtual-call boundary names its owner.
        std::string stack;
        const uint32_t sp=c->r[29].uw[0];
        for(uint32_t k=0;k<0x200;k+=4)
            if(const auto *p=vp2s::guestBytes(&d.runtime(),sp+k,4)){uint32_t v;std::memcpy(&v,p,4);
                if(v>=0x100000 && v<0x400000 && !(v&3))stack+=std::format(" sp+{:x}={:x}",k,v);}
        throw std::runtime_error(std::format("unported device write {:x} at pc={:x} a0={:x} a1={:x} a2={:x} ra={:x} sp={:x} s0..s7={:x} {:x} {:x} {:x} {:x} {:x} {:x} {:x} stack:{}",
            address,c->pc,c->r[4].uw[0],c->r[5].uw[0],c->r[6].uw[0],c->r[31].uw[0],sp,
            c->r[16].uw[0],c->r[17].uw[0],c->r[18].uw[0],c->r[19].uw[0],c->r[20].uw[0],c->r[21].uw[0],c->r[22].uw[0],c->r[23].uw[0],stack));
    }
    bool cop0Condition(bozo::ee::Dispatcher &,R5900Context *c) override {
        throw std::runtime_error(std::format("unported device completion condition at pc={:x}",c->pc));
    }
    void fault(bozo::ee::Dispatcher &d,R5900Context *c,const std::string &what) override {
        std::fprintf(stderr,"[vp2s:bozo] fault args a0=%x a1=%x a2=%x a3=%x ra=%x\n",
                     c->r[4].uw[0],c->r[5].uw[0],c->r[6].uw[0],c->r[7].uw[0],c->r[31].uw[0]);
        // The saved registers and the code addresses on the stack (the callers, and what they were working on).
        {const uint32_t sp=c->r[29].uw[0];std::string stack;
         for(uint32_t at=sp&~3u,seen=0;at<sp+0xc00 && seen<16;at+=4){uint32_t w=0;const auto *p=vp2s::guestBytes(&d.runtime(),at,4);if(!p)break;
             std::memcpy(&w,p,4);if(w>=0x100000 && w<0x540000 && !(w&3) && !(at&7)){stack+=std::format(" {:x}:{:x}",at-sp,w);++seen;}}
         std::fprintf(stderr,"[vp2s:bozo] fault s0..s7=%x %x %x %x %x %x %x %x sp=%x stack%s\n",c->r[16].uw[0],c->r[17].uw[0],c->r[18].uw[0],
                      c->r[19].uw[0],c->r[20].uw[0],c->r[21].uw[0],c->r[22].uw[0],c->r[23].uw[0],sp,stack.c_str());}
        // The objects those registers hold: class, owner, list links (+8, +c) and flags (+60..+6f). A freed one still in a
        // list (report 234408) shows as zeros or another thing's data here, and its neighbour names the list.
        {std::set<uint32_t> shown;const auto show=[&](const char *name,uint32_t at){
            if(at<0x500000 || at>0x2000000-0x70 || (at&3) || !shown.insert(at).second)return false;
            const auto *p=vp2s::guestBytes(&d.runtime(),at,0x70);if(!p)return false;
            uint32_t w[28];std::memcpy(w,p,sizeof(w));
            std::fprintf(stderr,"[vp2s:bozo] fault object %s %x: %x %x %x %x, +60 %x %x %x %x\n",name,at,w[0],w[1],w[2],w[3],w[24],w[25],w[26],w[27]);
            return true;};
         for(unsigned r=16;r<24;++r){const uint32_t at=c->r[r].uw[0];if(!show(("s"+std::to_string(r-16)).c_str(),at))continue;
             for(const uint32_t link:{8u,12u}){uint32_t next=0;if(const auto *q=vp2s::guestBytes(&d.runtime(),at+link,4))std::memcpy(&next,q,4);show(link==8?" next":" previous",next);}}}
        if(const char *ram=VP2S_ENV("VP2S_BOZO_BOUNDARY_RAM"))   // diagnostic: EE RAM at the fault
            if(FILE *out=std::fopen(ram,"wb")){std::fwrite(d.runtime().memory.flat(),1,0x2000000,out);std::fclose(out);}
        // A jump to code no module holds (report 210372: mod028's startup list, its header not recognised): each module
        // whose span covers the target, and how its header in memory differs from the one its code was made from.
        if(const auto at=what.find("jump to 0x");at!=std::string::npos && what.find("no generated code")!=std::string::npos)try{
            const uint32_t target=uint32_t(std::stoul(what.substr(at+8),nullptr,16));
            for(const auto &entry:std::filesystem::directory_iterator(VP2S_IMAGES)){
                if(entry.path().extension()!=".identity")continue;
                std::ifstream in(entry.path(),std::ios::binary);std::vector<uint8_t> id{std::istreambuf_iterator<char>(in),{}};
                if(id.size()!=64)continue;
                uint32_t h[8];std::memcpy(h,id.data(),32);   // 0, id, load, text, data, bss, ctor range
                const uint32_t load=h[2],end=load+0x40+h[3]+h[4]+h[5];
                if(target<load || target>=end)continue;
                const auto *ram=vp2s::guestBytes(&d.runtime(),load,64);if(!ram)continue;
                int first=-1;for(int k=0;k<64;++k)if(ram[k]!=id[size_t(k)]){first=k;break;}
                std::string mem,want;for(int k=0;k<64;k+=4){uint32_t a,b;std::memcpy(&a,ram+k,4);std::memcpy(&b,id.data()+k,4);
                    mem+=std::format(" {:08x}",a);want+=std::format(" {:08x}",b);}
                std::fprintf(stderr,"[vp2s:bozo] module %s at %x..%x: header %s\n  in memory:%s\n  expected: %s\n",
                             entry.path().stem().string().c_str(),load,end,first<0?"matches":std::format("differs from byte {:#x}",first).c_str(),mem.c_str(),want.c_str());
            }
        }catch(const std::exception &e){std::fprintf(stderr,"[vp2s:bozo] module check failed: %s\n",e.what());}
        native.fault(d,c,what);
    }
    void idle(bozo::ee::Dispatcher &d,uint64_t from,uint64_t to) override { native.idle(d,from,to); }
    void resuming(bozo::ee::Dispatcher &d,bozo::ee::Thread &t,bozo::ee::Frame &f,uint32_t depth) override { native.resuming(d,t,f,depth); }
    unsigned traceKernel=0;
    void kernelCallEnd(bozo::ee::Dispatcher &d,R5900Context *c,uint32_t target,bool stop) override {
        if(VP2S_ENV("VP2S_BOZO_TRACE_CALLS") && traceKernel++<160)
            std::fprintf(stderr,"[vp2s:kernel] pc=%x a0=%x result=%lld stop=%d\n",target,c->r[4].uw[0],(long long)c->r[2].sd[0],stop);
        native.kernelCallEnd(d,c,target,stop);
    }
    void kernelCallBegin(bozo::ee::Dispatcher &d,R5900Context *c,uint32_t target,uint32_t kind) override {
        vp2s::validateNativeKernelCall(c,kind);vp2s::decomp::moved::kernelArguments(c,target);
        if(target==0x137460u && c->r[4].uw[0]==2)vp2s::decomp::moved::codeLoaded();   // the instruction cache flushed: a module was unpacked
        native.kernelCallBegin(d,c,target,kind);
    }
    void waitCompleted(bozo::ee::Dispatcher &d,bozo::ee::Thread &t) override { native.waitCompleted(d,t); }
    void handlerCompleted(bozo::ee::Dispatcher &d,bozo::ee::Thread &t,const bozo::ee::Frame &f) override { native.handlerCompleted(d,t,f); }
};
// The native sites' handlers, in the order they are offered a site. Each declines a site that is not
// its own (nullopt) or claims it (true: the site is done; false: the original instruction runs on).
using NativeStep=std::optional<bool>(*)(uint8_t *,R5900Context *,Runtime *,uint32_t);
std::optional<bool> nativeObservedSites(uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc){
    (void)ram;
    if(pc==0x239f70 || pc==0x25aa30){
        if(pc==0x25aa30){
            const auto object=ctx->r[5].uw[0]-0x90;
            const auto read=[&](uint32_t at){uint32_t v;const auto *p=vp2s::guestBytes(rt,at,4);if(at<0x100000 || at>0x2000000-4 || !p)throw std::runtime_error("native mipmap metadata outside EE RAM");std::memcpy(&v,p,4);return v;};
            const auto current=read(0x35ddf8);
            throw std::runtime_error(std::format("native mipmap producer required: object={:x} type={:x} source={:x} flags={:08x} parameters={:08x}/{:08x}/{:08x} sceneMipmap={:x}",
                object,read(object),read(object+0x94),read(object+0xac),read(object+0xa0),read(object+0xa4),read(object+0xa8),read(current+0x444c)));
        }
        const auto object=ctx->r[4].uw[0];
        const auto word=[&](uint32_t at){uint32_t value;const auto *p=vp2s::guestBytes(rt,at,4);
            if(at<0x100000 || uint64_t(at)+4>0x2000000 || !p)throw std::runtime_error("native mesh metadata outside EE RAM");
            std::memcpy(&value,p,4);return value;};
        const auto model=word(object+0x7bc);
        auto *d=vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services);auto *owner=d?vp2s::nativeCast<vp2s::AssetOwner>(&d->host()):nullptr;
        const auto origin=owner?owner->nativeAssets().origin(model+0x60):std::nullopt;
        throw std::runtime_error(std::format("native mesh producer required: object={:x} type={:x} job={:x} model={:x} count={} list={:x} asset={:x}/{}+{:x}",
            object,word(object),word(object+0x650),model,word(model+0x34),word(object+0x77c),origin?origin->disc:0,origin?origin->part:0,origin?origin->offset:0));
    }
    if(pc==0x1131c0){
        // The last type-1 (image) enqueue, named by the image-owner boundary (122bf8).
        if(ctx->r[5].uw[0]==1){lastImageEnqueue[0]=ctx->r[31].uw[0];lastImageEnqueue[1]=ctx->r[7].uw[0];lastImageEnqueue[2]=ctx->r[8].uw[0];lastImageEnqueue[3]=ctx->r[9].uw[0];}
        if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES")){
            std::fprintf(stderr,"[vp2s:enqueue] ra=%x queue=%x type=%u source=%x count=%u owner=%x\n",
                         ctx->r[31].uw[0],ctx->r[4].uw[0],ctx->r[5].uw[0],ctx->r[7].uw[0],ctx->r[8].uw[0],ctx->r[9].uw[0]);
            if(ctx->r[31].uw[0]==0x447d64 && ctx->r[9].uw[0]>=0x100090){
                const auto word=[&](uint32_t at){uint32_t value;const auto *p=vp2s::guestBytes(rt,at,4);
                    if(at<0x100000 || at>0x2000000-4 || !p)throw std::runtime_error("resource metadata diagnostic outside EE RAM");
                    std::memcpy(&value,p,4);return value;};
                const auto object=ctx->r[9].uw[0]-0x90,buffer=word(object+0x228);
                auto *d=vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services);auto *owner=d?vp2s::nativeCast<vp2s::AssetOwner>(&d->host()):nullptr;
                const auto origin=owner?owner->nativeAssets().origin(buffer):std::nullopt;
                std::fprintf(stderr,"[vp2s:resource] object=%x type=%x buffer=%x origin=%u/%llx/%u+%x\n",object,word(object),buffer,origin?unsigned(origin->kind):999,origin?(unsigned long long)origin->disc:0,origin?origin->part:0,origin?origin->offset:0);
            }
            if(ctx->r[31].uw[0]==0x2ef3b8){
                const auto *saved=vp2s::guestBytes(rt,ctx->r[29].uw[0],8);uint64_t caller=0;
                if(!saved)throw std::runtime_error("UI producer return outside owned RAM");
                std::memcpy(&caller,saved,8);
                std::fprintf(stderr,"[vp2s:producer] UI caller=%x\n",static_cast<uint32_t>(caller));
                if(caller==0x2ec9e8 && ctx->r[9].uw[0]>=0x1000b0){
                    const auto layer=ctx->r[9].uw[0]-0xb0;
                    const auto word=[&](uint32_t at){uint32_t v;const auto *p=vp2s::guestBytes(rt,at,4);
                        if(at<0x100000 || at>0x2000000-4 || !p)throw std::runtime_error("UI metadata diagnostic outside EE RAM");
                        std::memcpy(&v,p,4);return v;};
                    std::fprintf(stderr,"[vp2s:UI] layer=%x type=%x kind=%x first=%x\n",layer,word(layer),word(layer+0x10),word(layer+8));
                    const auto current=word(0x35ddf8);
                    std::fprintf(stderr,"[vp2s:UI] object type=%x job=%x pass=%u pending=%x,%x flags=%x control=%x\n",
                        word(layer+0x20),word(layer+0xb0),unsigned(*vp2s::guestBytes(rt,layer+0x85,1)),
                        word(current+0x40a8),word(current+0x40ac),word(current+0x40dc),word(layer+0xc8));
                    std::array<uint32_t,16> seen{};auto element=word(layer+8);
                    for(unsigned i=0;i<seen.size() && element && element!=layer;++i){
                        if(std::find(seen.begin(),seen.begin()+i,element)!=seen.begin()+i)break;seen[i]=element;
                        const auto type=word(element);const auto *flags=vp2s::guestBytes(rt,element+0x39,5);
                        if(!flags)throw std::runtime_error("UI flags diagnostic outside EE RAM");
                        std::fprintf(stderr,"[vp2s:UI] element=%x type=%x build=%x draw=%x visible=%u built=%u enabled=%u\n",element,type,word(type+0x20),word(type+0x1c),flags[0],flags[2],flags[4]);
                        if(type==0x15a450){
                            const auto font=word(element+0x6c);
                            std::fprintf(stderr,"[vp2s:UI] text font=%x items=%x capacity=%u glyphs=%u text=%x control=%x\n",font,word(element+0x70),word(element+0xb4),word(element+0xb8),word(element+0xfc),word(element+0x100));
                            if(font>=0x100000 && font<0x2000000-0x30){
                                const auto pixels=word(font+0x10);
                                std::fprintf(stderr,"[vp2s:UI] font pixels=%x bytes=%u size=%ux%u border=%u\n",pixels,word(font+0x20),word(font+0x24),word(font+0x28),word(font+0x2c));
                                auto *d=vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services);auto *owner=d?vp2s::nativeCast<vp2s::AssetOwner>(&d->host()):nullptr;
                                if(owner)if(auto origin=owner->nativeAssets().origin(pixels))std::fprintf(stderr,"[vp2s:UI] font origin kind=%u disc=%llu part=%u offset=%u\n",unsigned(origin->kind),(unsigned long long)origin->disc,origin->part,origin->offset);
                            }
                        }
                        element=word(element+8);
                    }
                }
            }
            if(ctx->r[31].uw[0]==0x120f50){
                const auto *saved=vp2s::guestBytes(rt,ctx->r[29].uw[0]+0x20,8);uint64_t caller=0;
                if(!saved)throw std::runtime_error("packet-builder return record outside RAM");
                std::memcpy(&caller,saved,8);
                std::fprintf(stderr,"[vp2s:producer] builder=%x caller=%x\n",ctx->r[17].uw[0],static_cast<uint32_t>(caller));
            }
        }
        return false; // Observe the original CPU entry; execute its scalar prologue unchanged.
    }
    return std::nullopt;
}
constexpr NativeStep nativeSteps[]={
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeLoadProgressInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeUiWindowInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeUiTextInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeModelInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeParticleDrawInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeProceduralDrawInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeProceduralInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeFrameFilterInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeFrameCopyInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeDofInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeHazeInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeSceneClipInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeMapPanelInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeFeedbackInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeParticleInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeUiSpriteInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeMediaBufferInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeScreenRectInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeCaptureFadeInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeEntryCaptureInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeSprWriterInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeScreenZoomInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeDepthBlurInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeColumnCaptureInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeDepthProbeInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeFixedImageInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeTextureUploaderInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeMenuImageInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeBattleImageInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeBattleTextureSetInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeBattleSpriteInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeNamePlateInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeTextureManagerInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeVisibilityInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeStateSetupInstruction(ram,ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeDebugFontInstruction(ram,ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeCompositionInstruction(ram,ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeAssetInstruction(ram,ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeWarpInstruction(ctx,rt,pc);},
    nativeObservedSites,
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{return vp2s::nativeSceneInstruction(ram,ctx,rt,pc)?std::optional(true):std::nullopt;},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{return vp2s::nativeTextureInstruction(ram,ctx,rt,pc)?std::optional(true):std::nullopt;},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{return vp2s::nativeBootSeed(ram,ctx,rt,pc)?std::optional(true):std::nullopt;},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{return vp2s::nativeBootstrapKey(ram,ctx,rt,pc)?std::optional(true):std::nullopt;},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{return vp2s::nativeRandomSeed(ram,ctx,rt,pc)?std::optional(true):std::nullopt;},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{return vp2s::nativeRandomNext(ram,ctx,rt,pc)?std::optional(true):std::nullopt;},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{if(pc==0x214c40 || pc==0x214ce8 || pc==0x40b040)return vp2s::nativeMathInstruction(ram,ctx,rt,pc);return std::nullopt;},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{return vp2s::nativeMathInstruction(ram,ctx,rt,pc)?std::optional(true):std::nullopt;},
    [](uint8_t *,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{if(vp2s::nativeWorkStackSite(pc)){vp2s::nativeWorkStack(ctx,rt,pc);return false;}return std::nullopt;},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{return vp2s::nativeFrameInput(ram,ctx,rt,pc)?std::optional(true):std::nullopt;},
    [](uint8_t *,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{if(pc!=0x36ca00)return std::nullopt;vp2s::nativeBattleVsyncs(ctx,rt);return false;},
    [](uint8_t *,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{return vp2s::nativeGameRateInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeFlareInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeOcclusionInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeChainPushInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeFrameSwitchInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeTrailInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeCampCheatsInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeExpTotalInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeDropInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;if(auto kept=vp2s::coop::nativeKeepInstruction(ctx,rt,pc))return kept;return vp2s::coop::nativeMoveInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeCheatSiteInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeLanguageInstruction(ctx,rt,pc);},
    [](uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)->std::optional<bool>{(void)ram;return vp2s::nativeCodeCheckInstruction(ctx,rt,pc);},
};
// The handlers whose decision on a site they list depends on more than the site and its instruction word:
// state (ScreenRect, ScreenZoom, ColumnCapture, BattleSprite, StateSetup: an active build; ProceduralDraw:
// 247ec0 observed, then passed on), or words elsewhere (UiWindow, UiSprite, SprWriter, BattleImage,
// BattleTextureSet: which overlay is loaded). They are offered every site the steps after them own.
// Every other handler declines by the site's address and word alone (filters, overlay word checks), so
// once a (site, word) has been claimed by handler i, the others before i decline it for the whole run.
constexpr uint64_t kConditionalSteps=0x470b28022ull;
constexpr size_t kMathStep=47;
// Which conditional handlers may act on a site: their own site predicates (native_conditional_sites.h).
uint64_t conditionalStepsFor(uint32_t pc){
    using Site=bool(*)(uint32_t);
    static constexpr std::pair<unsigned,Site> sites[]={{1,vp2s::nativeUiWindowSite},{5,vp2s::nativeProceduralDrawSite},{15,vp2s::nativeUiSpriteSite},
        {17,vp2s::nativeScreenRectSite},{20,vp2s::nativeSprWriterSite},{21,vp2s::nativeScreenZoomSite},{23,vp2s::nativeColumnCaptureSite},
        {28,vp2s::nativeBattleImageSite},{29,vp2s::nativeBattleTextureSetSite},{30,vp2s::nativeBattleSpriteSite},{34,vp2s::nativeStateSetupSite}};
    uint64_t mask=0;for(const auto &[step,site]:sites)if(site(pc))mask|=uint64_t(1)<<step;
    if(mask&~kConditionalSteps)throw std::runtime_error("conditional site predicates disagree with the conditional steps");
    return mask;
}
constexpr size_t kNativeSteps=std::size(nativeSteps);
static_assert(kNativeSteps<=64);
bool dispatchNativeInstructionTimed(uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc);
// The fast path's sites: a page of 1024 entries per 4 KB of code, made on first use; each entry holds the word it
// was claimed with (another overlay's word at the address finds the entry empty for it).
struct FastSite{uint32_t word=0;uint8_t step=0xff;vp2s::NativeMathSite math=nullptr;uint64_t before=0;};   // before: conditional steps to offer first
using FastPage=std::array<FastSite,1024>;
constexpr uint32_t kFastPagesEnd=0x2000000;
std::array<std::unique_ptr<FastPage>,kFastPagesEnd/0x1000> fastPages;
bool dispatchNativeInstruction(uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc);
std::optional<uint32_t> residentCopyOriginal(Runtime *rt,uint32_t pc);   // below: copies of resident ported code
// The word of the game's code at pc, where it lives now (decomp/objects.cpp holds the code images too).
const uint8_t *codeAt(const uint8_t *ram,uint32_t pc){const uint8_t *p=vp2s::decomp::moved::at(pc,4);return p?p:ram+pc;}
// The generated code's call when no site diagnostic is set: a claimed site with no conditional handler before its
// owner goes straight to that owner; everything else takes the whole path.
bool dispatchNativeFast(uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc){
    if(pc<kFastPagesEnd && ram)if(const auto *page=fastPages[pc>>12].get()){
        const auto &site=(*page)[(pc>>2)&1023];uint32_t word;std::memcpy(&word,codeAt(ram,pc),4);
        if(site.word==word && site.step!=0xff && !site.before){
            if(site.math){if(site.math(ctx,rt,pc))return true;}
            else if(const auto handled=nativeSteps[site.step](ram,ctx,rt,pc))return *handled;
        }
    }
    return dispatchNativeInstruction(ram,ctx,rt,pc);   // a decline here ends the run there
}
// Diagnostic only (VP2S_VU_PLAIN=<file>): the native sites listed there (hex, one a line, the instruction's
// word after it when another overlay has a site there) are declined, so the
// caller runs the original VU0 instruction itself; end memory against a run without it tells where a handler's
// result is not the instruction's. With VP2S_VU_SHADOW=1 the handler runs too, and what it stores (or moves to a CPU
// register) is compared with the instruction's: each site that differs is named (or the handler stores later). A handler
// that changes a CPU register at any other site differs there as well. VP2S_VU_SHADOW=<file>: every site compared, one a
// line: address, word, how often it differed, how often it was compared.
bool plainVectorInstruction(uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc){
    struct Differs {uint64_t times=0,of=0;uint32_t handler[4]={},plain[4]={},ra=0;};
    struct Listed {std::vector<bool> on=std::vector<bool>(kFastPagesEnd>>2);std::set<std::pair<uint32_t,uint32_t>> words;std::set<uint32_t> met;std::map<std::pair<uint32_t,uint32_t>,Differs> stores;
        Listed(){if(FILE *f=std::fopen(VP2S_ENV("VP2S_VU_PLAIN"),"r")){char line[64];
            while(std::fgets(line,sizeof line,f)){unsigned x=0,w=0;const int n=std::sscanf(line,"%x %x",&x,&w);if(n<1 || x>=kFastPagesEnd)continue;on[x>>2]=true;if(n==2)words.insert({x,w});}
            std::fclose(f);}}
        ~Listed(){size_t bad=0;const char *const path=VP2S_ENV("VP2S_VU_SHADOW");FILE *const out=path && std::strlen(path)>1?std::fopen(path,"w"):nullptr;
            for(const auto &[at,d]:stores){if(out)std::fprintf(out,"%x %08x %llu %llu\n",at.first,at.second,(unsigned long long)d.times,(unsigned long long)d.of);
                if(!d.times)continue;
                ++bad;if(!out)std::fprintf(stderr,"[vp2s:vu-shadow] %x differs %llu of %llu: handler %08x %08x %08x %08x plain %08x %08x %08x %08x, ra %08x\n",at.first,
                    (unsigned long long)d.times,(unsigned long long)d.of,d.handler[0],d.handler[1],d.handler[2],d.handler[3],d.plain[0],d.plain[1],d.plain[2],d.plain[3],d.ra);}
            if(out)std::fclose(out);
            std::fprintf(stderr,"[vp2s:vu-plain] %zu sites met, %zu results compared, %zu sites differ\n",met.size(),stores.size(),bad);}};
    static Listed listed;
    uint32_t w=0;if(pc<kFastPagesEnd)std::memcpy(&w,codeAt(ram,pc),4);
    if(pc<kFastPagesEnd && listed.on[pc>>2] && (listed.words.empty() || listed.words.contains({pc,w}))){
        listed.met.insert(pc);
        constexpr uint32_t one[4]={0,0,0,0x3f800000};std::memcpy(ctx->vu0_vf[0].u,one,16);   // vf0, the hardware's constant: no handler sets it
        static const bool shadow=VP2S_ENV("VP2S_VU_SHADOW")!=nullptr;
        if(!shadow)return false;
        const bool store=w>>26==0x3e,move=w>>21==0x241;
        const auto differs=[&](const uint32_t *handler,const uint32_t *plain,bool same){
            auto &d=listed.stores[{pc,w}];++d.of;
            if(!same && !d.times++){std::memcpy(d.handler,handler,16);std::memcpy(d.plain,plain,16);d.ra=ctx->r[31].uw[0];}};
        uint32_t handler[4]={};
        // The instructions go on from their own registers: some handlers leave results in VU0's before the end of a block.
        static_assert(std::is_trivially_copyable_v<R5900Context>);
        const R5900Context own=*ctx;
        const unsigned n=store?(w>>16)&31:(w>>11)&31,to=(w>>16)&31;
        // What a handler stored or moved stays the game's, so that a value the instructions get wrong spoils nothing after it.
        const bool took=dispatchNativeFast(ram,ctx,rt,pc);
        const unsigned op=w>>26,bytes=op==0x28?1:op==0x29?2:op==0x2b || op==0x39?4:op==0x3f?8:op==0x1f?16:0;
        if(bytes){                  // an ordinary store among them: what the handler left there against its register
            const uint32_t to4=own.r[(w>>21)&31].uw[0]+uint32_t(int32_t(int16_t(w&0xffff)));
            if(const auto *from=vp2s::guestBytes(rt,to4,bytes))std::memcpy(handler,from,bytes);
            *ctx=own;uint32_t plain[4]={};std::memcpy(plain,op==0x39?static_cast<const void*>(&own.fu[to]):&own.r[to],bytes);
            if(took)differs(handler,plain,!std::memcmp(handler,plain,16));
            return took;}
        if(!store && !move){        // no CPU register of the game's is this instruction's to change (cfc2: its own)
            if(w>>21==0x242)ctx->r[to]=own.r[to];
            const bool same=!std::memcmp(&own.r,&ctx->r,sizeof own.r) && !std::memcmp(own.fu,ctx->fu,sizeof own.fu);
            *ctx=own;if(!same)differs(handler,handler,false);
            return false;}
        const uint32_t at=(own.r[(w>>21)&31].uw[0]+uint32_t(int32_t(int16_t(w&0xffff))))&~15u;
        if(store){if(const auto *from=vp2s::guestBytes(rt,at,16))std::memcpy(handler,from,16);}
        else std::memcpy(handler,&ctx->r[to],16);
        *ctx=own;
        if(took){differs(handler,ctx->vu0_vf[n].u,(!store && !n) || !std::memcmp(handler,ctx->vu0_vf[n].u,16));
            if(move)std::memcpy(&ctx->r[to],handler,16);}
        return took;}
    return dispatchNativeFast(ram,ctx,rt,pc);
}
// Verify mode: each site whose claimant changed, once (stderr), for the shared-site list.
void verifyMismatch(uint32_t pc,unsigned before,unsigned now){
    static std::set<uint32_t> seen;if(seen.insert(pc).second)std::fprintf(stderr,"[vp2s:site-verify] site %x claimed by step %u, then step %u\n",pc,before,now);}
// Diagnostic only (VP2S_BOZO_SITE_COUNTS=<file>): calls and host cycles per native site, written at exit,
// to see which sites and handlers the frame time goes to.
struct SiteCounts{
    const char *path=VP2S_ENV("VP2S_BOZO_SITE_COUNTS");std::unordered_map<uint32_t,std::pair<uint64_t,uint64_t>> sites;std::unordered_map<uint32_t,uint64_t> slow;   // math sites with no direct sub-handler
    std::unordered_map<uint32_t,uintptr_t> claimer;   // the handler the fast path calls (math sub-handler, else 0x100 + step)
    ~SiteCounts(){if(!path)return;FILE *f=std::fopen(path,"w");if(!f)return;
        std::vector<std::pair<uint32_t,std::pair<uint64_t,uint64_t>>> v(sites.begin(),sites.end());
        std::sort(v.begin(),v.end(),[](auto &a,auto &b){return a.second.second>b.second.second;});
        std::fprintf(f,"anchor %llx\n",(unsigned long long)reinterpret_cast<uintptr_t>(&dispatchNativeInstructionTimed));
        for(auto &[pc,s]:v)std::fprintf(f,"%x %llu %llu %llx\n",pc,(unsigned long long)s.first,(unsigned long long)s.second,(unsigned long long)claimer[pc]);
        for(auto &[pc,n]:slow)std::fprintf(f,"slow %x %llu\n",pc,(unsigned long long)n);std::fclose(f);}
};
SiteCounts siteCounts;
// Diagnostic only (VP2S_BOZO_SITE_AUDIT=<images dir>,<out file>): without running the game, load each module
// image's segments over guest memory (main first, then each overlay in turn) and offer every native site of its
// .externals to the handler chain with a blank CPU record. A handler that takes the site or throws (it recognised
// the word, then missed its real registers or state) counts as ported; a site every handler declines is written
// as "module pc word" to the out file: the sites that would stop the game with "unported native VP2S algorithm".
void siteAudit(Runtime *rt,const std::string &spec){
    const auto comma=spec.find(',');if(comma==std::string::npos)throw std::runtime_error("VP2S_BOZO_SITE_AUDIT=<images dir>,<out file>");
    const std::filesystem::path dir=spec.substr(0,comma);FILE *out=std::fopen(spec.substr(comma+1).c_str(),"w");
    if(!out)throw std::runtime_error("site audit: cannot write the out file");
    FILE *takenOut=std::fopen((spec.substr(comma+1)+".taken").c_str(),"w");   // each taken site: step and what it threw
    const auto load=[&](const std::filesystem::path &elf){
        std::ifstream in(elf,std::ios::binary);std::vector<uint8_t> d((std::istreambuf_iterator<char>(in)),{});
        if(d.size()<0x34)return;
        const auto u32=[&](size_t at){uint32_t v=0;std::memcpy(&v,d.data()+at,4);return v;};
        const auto u16=[&](size_t at){uint16_t v=0;std::memcpy(&v,d.data()+at,2);return v;};
        for(unsigned i=0;i<u16(0x2c);++i){const size_t ph=u32(0x1c)+i*size_t(u16(0x2a));
            if(u32(ph)!=1)continue;const uint32_t off=u32(ph+4),va=u32(ph+8),fs=u32(ph+16);
            if(off+uint64_t(fs)>d.size())continue;
            if(auto *p=rt->memory.hostPointer(va,fs))std::memcpy(p,d.data()+off,fs);}};   // raw RAM
    std::vector<std::filesystem::path> images;
    for(const auto &e:std::filesystem::directory_iterator(dir))if(e.path().extension()==".externals")images.push_back(e.path());
    std::sort(images.begin(),images.end(),[](auto &a,auto &b){return std::pair(a.stem()!="main",a)<std::pair(b.stem()!="main",b);});
    load(dir/"main.elf");
    size_t total=0,open=0;
    for(const auto &ext:images){
        const auto name=ext.stem().string();load(dir/(name+".elf"));
        std::ifstream in(ext);std::string line,kind,at;size_t moduleOpen=0,moduleTotal=0;
        while(std::getline(in,line)){std::istringstream fields(line);if(!(fields>>kind>>at) || kind!="native")continue;const uint32_t pc=uint32_t(std::stoul(at,nullptr,16));++moduleTotal;
            uint32_t word=0;if(const auto *p=vp2s::guestBytes(rt,pc,4))std::memcpy(&word,p,4);
            R5900Context blank{};blank.r[29].uw[0]=0x1fff000;blank.pc=pc;bool taken=false;std::string why;size_t step=0;
            for(size_t i=0;i<kNativeSteps && !taken;++i){step=i;
                try{if(nativeSteps[i](rt->memory.ram(),&blank,rt,pc))taken=true;}
                catch(const std::exception &e){taken=true;why=e.what();}catch(...){taken=true;why="(other)";}}
            if(const auto original=taken?std::nullopt:residentCopyOriginal(rt,pc))   // a copy of resident ported code
                for(size_t i=0;i<kNativeSteps && !taken;++i){step=i;blank.pc=*original;
                    try{if(nativeSteps[i](rt->memory.ram(),&blank,rt,*original))taken=true;}
                    catch(const std::exception &e){taken=true;why=e.what();}catch(...){taken=true;why="(other)";}}
            if(!taken){++moduleOpen;std::fprintf(out,"%s %x %08x\n",name.c_str(),pc,word);}
            else if(takenOut)std::fprintf(takenOut,"%s %x %08x %zu %s | %s\n",name.c_str(),pc,word,step,step==kMathStep?vp2s::nativeMathName():"-",why.substr(0,120).c_str());}
        total+=moduleTotal;open+=moduleOpen;
        if(moduleOpen)std::fprintf(stderr,"[vp2s:site-audit] %s: %zu of %zu sites not ported\n",name.c_str(),moduleOpen,moduleTotal);}
    std::fclose(out);if(takenOut)std::fclose(takenOut);std::fprintf(stderr,"[vp2s:site-audit] %zu of %zu sites not ported\n",open,total);
}
bool dispatchNativeInstruction(uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc) {
    if(!siteCounts.path)return dispatchNativeInstructionTimed(ram,ctx,rt,pc);
    const auto start=__rdtsc();const bool handled=dispatchNativeInstructionTimed(ram,ctx,rt,pc);
    auto &s=siteCounts.sites[pc];++s.first;s.second+=__rdtsc()-start;return handled;
}
// Pack overlay mod038 (module 0x26, loaded at 514080 by battle effects) is compiled copies of mod001 functions, which
// stay resident beside it (a battle state holds mod001 word for word): the emitter steps 2779e0 / 2847e0, the particle
// integrate 27a650, the slim and plain emitters 291140 / 2929e0, their helpers 245540 / 2456d0 (twice) and 284050.
// Matched offline by function body (jumps, branch offsets and gp / lui words masked). A site in a copy runs the port of
// its original: the copy's word and its function's first word must equal the resident original's, so another overlay
// at these addresses (or mod001 gone) stays unported. The entry and return address are shown translated too.
struct ResidentCopy{uint32_t begin,end,original;};
constexpr ResidentCopy kResidentCopies[]={{0x516f20,0x519a68,0x2779e0},{0x51aef0,0x51b638,0x27a650},{0x51b640,0x51be0c,0x291140},
    {0x51be80,0x51c004,0x245540},{0x51c010,0x51c1e4,0x2456d0},{0x51f120,0x51f8a8,0x284050},{0x51f8b0,0x522488,0x2847e0},
    {0x522490,0x522d94,0x2929e0},{0x522de0,0x522f64,0x245540},{0x522f70,0x523144,0x2456d0}};
const ResidentCopy *residentCopyAt(uint32_t pc){
    if(pc<kResidentCopies[0].begin || pc>=std::end(kResidentCopies)[-1].end)return nullptr;
    for(const auto &r:kResidentCopies)if(pc>=r.begin && pc<r.end)return &r;
    return nullptr;
}
// The whole copy is compared with the resident original (jumps and calls, lui, and at / gp relative immediates masked, as
// the offline match), once per load: eight probe words spread over the copy tell a reload or another overlay.
uint32_t copyMasked(uint32_t w){
    const uint32_t op=w>>26,base=(w>>21)&31;
    if(op==2 || op==3)return op<<26;
    if(op==0x0f)return w&0xffff0000u;
    if((op==0x09 || op==0x0d || (op>=0x1e && op<=0x3f)) && (base==1 || base==28))return w&0xffff0000u;
    return w;
}
std::optional<uint32_t> residentCopyOriginal(Runtime *rt,uint32_t pc){
    const auto *r=residentCopyAt(pc);if(!r || !rt)return std::nullopt;
    const auto word=[&](uint32_t at){uint32_t v=0;if(const auto *p=vp2s::guestBytes(rt,at,4))std::memcpy(&v,p,4);return v;};
    struct Checked{std::array<uint32_t,8> probe{};bool known=false,same=false;};
    static std::map<std::pair<const Runtime *,const ResidentCopy *>,Checked> checked;
    auto &k=checked[{rt,r}];const uint32_t words=(r->end-r->begin)/4;
    std::array<uint32_t,8> probe{};for(uint32_t i=0;i<8;++i)probe[i]=word(r->begin+4*(i*words/8))^word(r->original+4*(i*words/8));
    if(!k.known || probe!=k.probe){
        k.known=true;k.probe=probe;k.same=true;
        for(uint32_t i=0;i<words && k.same;++i)k.same=copyMasked(word(r->begin+4*i))==copyMasked(word(r->original+4*i));}
    const uint32_t original=pc-r->begin+r->original;
    if(!k.same || word(pc)!=word(original))return std::nullopt;
    return original;
}
bool dispatchNativeInstructionTimed(uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc) {
    if(const auto original=residentCopyOriginal(rt,pc)){
        // The original's port sees the original's addresses; what it leaves in pc / ra goes back into the copy.
        const auto there=[](uint32_t at){const auto *r=residentCopyAt(at);return r?at-r->begin+r->original:at;};
        const auto back=[&](uint32_t at,uint32_t before,uint32_t shown){
            if(at==shown)return before;
            for(const auto &r:kResidentCopies)if(at>=r.original && at<r.original+(r.end-r.begin) && (before>=r.begin && before<r.end))return at-r.original+r.begin;
            return at;};
        const uint32_t entry=ctx?ctx->pc:0,ra=ctx?ctx->r[31].uw[0]:0;
        if(ctx){ctx->pc=there(entry);ctx->r[31].uw[0]=there(ra);}
        struct Restore{R5900Context *c;uint32_t entry,ra,shownEntry,shownRa;decltype(back) &b;
            ~Restore(){if(c){c->pc=b(c->pc,entry,shownEntry);c->r[31].uw[0]=b(c->r[31].uw[0],ra,shownRa);}}}
            restore{ctx,entry,ra,ctx?ctx->pc:0,ctx?ctx->r[31].uw[0]:0,back};
        return dispatchNativeInstructionTimed(ram,ctx,rt,*original);
    }
    try {
    // The fast path: a site (keyed with its instruction word, so another overlay's code at the address
    // is another site) goes straight to the handler that claimed it, and a math site to the math
    // sub-handler that did (vp2s::nativeMathClaimer). A handler that declines a site it claimed
    // before ends the run. VP2S_BOZO_SITE_VERIFY=1 runs every site through the whole chains and
    // checks the claimant against the fast path's; VP2S_BOZO_NO_SITE_CACHE=1: whole chains, no check.
    static const bool cached=!VP2S_ENV("VP2S_BOZO_NO_SITE_CACHE"),verify=VP2S_ENV("VP2S_BOZO_SITE_VERIFY")!=nullptr;
    // Per site: a page of 1024 entries per 4 KB of code, made on first use; each entry holds the word it
    // was claimed with (another overlay's word at the address finds the entry empty for it).
    // Code below 32 MB (all of it in practice) keeps its pages in fastPages, which dispatchNativeFast reads.
    static std::unordered_map<uint32_t,std::unique_ptr<FastPage>> pages;
    uint32_t word=0;if(const auto *p=rt?vp2s::guestBytes(rt,pc,4):nullptr)std::memcpy(&word,p,4);
    const auto entries=[&]()->FastPage &{
        auto &page=pc<kFastPagesEnd?fastPages[pc>>12]:pages[pc>>12];if(!page)page=std::make_unique<FastPage>();return *page;};
    auto &entry=entries()[(pc>>2)&1023];
    if(cached && !verify && entry.step!=0xff && entry.word==word){
        const auto site=entry;
        if(siteCounts.path){if(site.step==kMathStep && !site.math)++siteCounts.slow[pc];
            siteCounts.claimer[pc]=site.math?reinterpret_cast<uintptr_t>(site.math):0x100+site.step+(site.before?0x1000:0);}
        // The conditional handlers before the owner still see the site (one may observe it and pass it on).
        for(uint64_t m=site.before;m;m&=m-1)
            if(auto handled=nativeSteps[std::countr_zero(m)](ram,ctx,rt,pc))return *handled;
        if(site.math){if(site.math(ctx,rt,pc))return true;}
        else if(auto handled=nativeSteps[site.step](ram,ctx,rt,pc))return *handled;
        throw std::runtime_error(std::format("native site {:x} declined by the handler that claimed it before",pc));
    }
    // Sites of the conditional handlers: the handlers before them in the conditional set first.
    static std::unordered_map<uint32_t,uint8_t> claimant;
    size_t from=0;
    if(cached && !verify)if(const auto it=claimant.find(pc);it!=claimant.end()){
        const size_t owner=it->second;
        for(uint64_t m=kConditionalSteps&((uint64_t(1)<<owner)-1);m;m&=m-1)
            if(auto handled=nativeSteps[std::countr_zero(m)](ram,ctx,rt,pc))return *handled;
        if(auto handled=nativeSteps[owner](ram,ctx,rt,pc))return *handled;
        from=owner+1;
        for(size_t i=from;i<kNativeSteps;++i)if(auto handled=nativeSteps[i](ram,ctx,rt,pc))return *handled;
        throw std::runtime_error(std::format("unported native VP2S algorithm at pc={:x}",pc));
    }
    for(size_t i=0;i<kNativeSteps;++i)if(auto handled=nativeSteps[i](ram,ctx,rt,pc)){
        if(cached){
            const FastSite site{word,uint8_t(i),i==kMathStep?vp2s::nativeMathClaimer():nullptr,conditionalStepsFor(pc)&((uint64_t(1)<<i)-1)};
            const bool known=entry.step!=0xff && entry.word==word;
            if((kConditionalSteps>>i)&1){
                if(verify && known && !((entry.before>>i)&1))verifyMismatch(pc,entry.step,i);   // offered first on the fast path: not a change
                claimant.emplace(pc,uint8_t(i));}
            else if(known && (entry.step!=site.step || entry.math!=site.math))verifyMismatch(pc,entry.step,i);
            else if(!known && (entry.step==0xff || verify))entry=site;   // a second overlay's word at a known site keeps the first
        }
        return *handled;
    }
    throw std::runtime_error(std::format("unported native VP2S algorithm at pc={:x}",pc));
    } catch(const std::runtime_error &e) {
        throw std::runtime_error(std::format("{} [native site={:x} entry={:x} ra={:x} a0={:x} a1={:x} a2={:x} a3={:x} sp={:x}]",
            e.what(),pc,ctx->pc,ctx->r[31].uw[0],ctx->r[4].uw[0],ctx->r[5].uw[0],ctx->r[6].uw[0],ctx->r[7].uw[0],ctx->r[29].uw[0]));
    }
}
// Diagnostic: VP2S_BOZO_WATCH=<hex address> reports every native site whose
// handler changed the 16 bytes at that address (native handlers are where
// host arithmetic results enter guest memory).
bool watchedNativeInstruction(uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc) {
    static const uint32_t watch=[]{const char *v=VP2S_ENV("VP2S_BOZO_WATCH");return v?uint32_t(std::strtoul(v,nullptr,16))&~15u:0u;}();
    if(!watch || !rt)return dispatchNativeInstruction(ram,ctx,rt,pc);
    uint32_t before[4]={};if(const auto *p=vp2s::guestBytes(rt,watch,16))std::memcpy(before,p,16);
    static uint32_t last[4]={},lastPc=0;static bool primed=false;
    if(primed && std::memcmp(before,last,16))std::fprintf(stderr,"[vp2s:watch] between pc=%x and pc=%x ra=%x %08x %08x %08x %08x -> %08x %08x %08x %08x\n",lastPc,pc,ctx?ctx->r[31].uw[0]:0u,
        last[0],last[1],last[2],last[3],before[0],before[1],before[2],before[3]);
    const bool handled=dispatchNativeInstruction(ram,ctx,rt,pc);
    uint32_t after[4]={};if(const auto *p=vp2s::guestBytes(rt,watch,16))std::memcpy(after,p,16);
    if(std::memcmp(before,after,16))std::fprintf(stderr,"[vp2s:watch] pc=%x ra=%x %08x %08x %08x %08x -> %08x %08x %08x %08x\n",pc,ctx?ctx->r[31].uw[0]:0u,
        before[0],before[1],before[2],before[3],after[0],after[1],after[2],after[3]);
    std::memcpy(last,after,16);lastPc=pc;primed=true;
    return handled;
}
}

#ifdef _WIN32
// Opt-in diagnostic sampling profiler (VP2S_BOZO_PROFILE=out.txt, optional
// VP2S_BOZO_PROFILE_FROM=frame): a side thread suspends the main thread every
// millisecond and records its host RIP (as an offset from the image base) and
// the guest PC/RA last published through onFrame's context. Off by default;
// it changes no game state.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <tlhelp32.h>
#include <array>
#include <thread>
#include <atomic>
#include <map>
#include <vector>
#include <algorithm>
namespace {
std::atomic<const R5900Context *> profileContext{nullptr};std::atomic<uint64_t> profileFrame{0};
// The window's pacing (a wait, not work): its samples are dropped and its time is not the frame's work.
std::atomic<bool> profilePacing{false};std::atomic<int64_t> profilePacedNs{0};
// VP2S_HANG_DUMP=<s>: <s> seconds after start, every thread's stack (executable offsets from the image base, 24 frames
// at most; above 0x10000000: a system library) printed to the log, to find where a hung start waits. Diagnostic only.
void startHangDump(){
    const char *v=VP2S_ENV("VP2S_HANG_DUMP");if(!v)return;const double after=std::atof(v);
    std::thread([after]{
        std::this_thread::sleep_for(std::chrono::duration<double>(after));
        const auto base=uint64_t(GetModuleHandleW(nullptr));const DWORD self=GetCurrentThreadId(),pid=GetCurrentProcessId();
        HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0);THREADENTRY32 te{};te.dwSize=sizeof(te);
        for(BOOL ok=Thread32First(snap,&te);ok;ok=Thread32Next(snap,&te)){
            if(te.th32OwnerProcessID!=pid || te.th32ThreadID==self)continue;
            HANDLE t=OpenThread(THREAD_SUSPEND_RESUME|THREAD_GET_CONTEXT|THREAD_QUERY_INFORMATION,FALSE,te.th32ThreadID);if(!t)continue;
            if(SuspendThread(t)==DWORD(-1)){CloseHandle(t);continue;}
            CONTEXT u{};u.ContextFlags=CONTEXT_FULL;uint64_t frames[24];int n=0;
            if(GetThreadContext(t,&u))for(;n<24 && u.Rip;){frames[n++]=u.Rip-base;DWORD64 image=0;
                const auto *entry=RtlLookupFunctionEntry(u.Rip,&image,nullptr);
                if(!entry){u.Rip=*reinterpret_cast<DWORD64 *>(u.Rsp);u.Rsp+=8;}
                else{void *data=nullptr;DWORD64 frame=0;RtlVirtualUnwind(UNW_FLAG_NHANDLER,image,u.Rip,const_cast<PRUNTIME_FUNCTION>(entry),&u,&data,&frame,nullptr);}}
            ResumeThread(t);CloseHandle(t);
            std::string line="[vp2s:hang] thread "+std::to_string(te.th32ThreadID)+":";
            for(int i=0;i<n;++i){char b[24];std::snprintf(b,sizeof b," %llx",(unsigned long long)frames[i]);line+=b;}
            std::fprintf(stderr,"%s\n",line.c_str());}
        CloseHandle(snap);std::fflush(stderr);}).detach();
}
struct SamplingProfiler{
    HANDLE target=nullptr;ULONG_PTR stackLow=0,stackHigh=0;std::atomic<bool> stop{false};std::thread worker;std::string path;uint64_t from=0,to=~0ull;bool render=false;
    std::map<uint64_t,uint64_t> host;std::map<std::array<uint64_t,3>,uint64_t> chains;std::map<std::array<uint64_t,4>,uint64_t> callers;std::map<uint32_t,uint64_t> guest,caller,outside;uint64_t samples=0;
    void start(const char *out,uint64_t first){path=out;from=first;
        DuplicateHandle(GetCurrentProcess(),GetCurrentThread(),GetCurrentProcess(),&target,0,FALSE,DUPLICATE_SAME_ACCESS);
        GetCurrentThreadStackLimits(&stackLow,&stackHigh);
        timeBeginPeriod(1);
        worker=std::thread([this]{const auto base=uint64_t(GetModuleHandleW(nullptr));
            while(!stop){Sleep(1);if(profileFrame<from || profileFrame>to || (!render && profilePacing))continue;
                // Nothing is allocated while the thread is suspended (it may hold the heap's lock): the sample is
                // copied, the thread resumed, then counted.
                if(SuspendThread(target)==DWORD(-1))continue;CONTEXT ctx{};ctx.ContextFlags=CONTEXT_FULL;
                const bool got=GetThreadContext(target,&ctx);uint32_t pc=0,ra=0;bool guestKnown=false;uint64_t chain[3]{};int found=0;
                if(got){if(const auto *c=profileContext.load()){pc=c->pc;ra=c->r[31].uw[0];guestKnown=true;}
                    // Unwound to its first three callers in the executable, within the thread's stack: for a sample in a
                    // system library who called it ("system chains"), for one in the executable the leaf's callers ("callers").
                    {CONTEXT u=ctx;for(int depth=0;depth<16;++depth){
                        if(u.Rsp<stackLow || u.Rsp+8>stackHigh)break;DWORD64 image=0;
                        const auto *entry=RtlLookupFunctionEntry(u.Rip,&image,nullptr);
                        if(!entry){if(depth)break;u.Rip=*reinterpret_cast<DWORD64 *>(u.Rsp);u.Rsp+=8;}   // a leaf only where sampled
                        else{void *data=nullptr;DWORD64 frame=0;RtlVirtualUnwind(UNW_FLAG_NHANDLER,image,u.Rip,const_cast<PRUNTIME_FUNCTION>(entry),&u,&data,&frame,nullptr);}
                        if(!u.Rip)break;if(u.Rip-base<0x10000000){chain[found++]=u.Rip-base;if(found==3)break;}}}}
                ResumeThread(target);
                if(!got)continue;
                const Sample sample{ctx.Rip-base,{chain[0],chain[1],chain[2]},pc,ra,found,guestKnown};
                std::lock_guard lock(counting);if(slowMs>0)pending.push_back(sample);else count(sample);}});}
    struct Sample{uint64_t rip;std::array<uint64_t,3> chain;uint32_t pc,ra;int found;bool guestKnown;};
    // VP2S_BOZO_PROFILE_SLOW=<ms>: only the samples of frames whose work (onFrame to onFrame, less what the
    // handlers inside it took: the window's pacing) went over <ms> are counted.
    double slowMs=0;std::mutex counting;std::vector<Sample> pending;uint64_t slowFrames=0;
    void count(const Sample &s){++host[s.rip];if(s.guestKnown){++guest[s.pc];++caller[s.ra];if(s.rip>=0x10000000)++outside[s.pc];}++samples;
        if(s.found){if(s.rip>=0x10000000)++chains[s.chain];else ++callers[{s.rip,s.chain[0],s.chain[1],s.chain[2]}];}}
    void frameDone(double workMs,uint64_t frame){std::lock_guard lock(counting);
        if(workMs>slowMs){++slowFrames;std::fprintf(stderr,"[vp2s:profile] frame %llu: %.1f ms of work, %zu samples\n",(unsigned long long)frame,workMs,pending.size());
            for(const auto &s:pending)count(s);}
        pending.clear();}
    ~SamplingProfiler(){if(!worker.joinable())return;stop=true;worker.join();timeEndPeriod(1);
        FILE *f=std::fopen(path.c_str(),"w");if(!f)return;
        const auto dump=[&](const char *name,auto &map){std::vector<std::pair<uint64_t,uint64_t>> v(map.begin(),map.end());
            std::sort(v.begin(),v.end(),[](auto a,auto b){return a.second>b.second;});
            std::fprintf(f,"## %s (%llu samples, %llu slow frames)\n",name,(unsigned long long)samples,(unsigned long long)slowFrames);
            for(size_t i=0;i<v.size() && i<100000;++i)std::fprintf(f,"%llx %llu\n",(unsigned long long)v[i].first,(unsigned long long)v[i].second);};
        dump("host rva",host);{std::fprintf(f,"## system chains\n");for(const auto &[k,n]:chains)std::fprintf(f,"%llx %llx %llx %llu\n",(unsigned long long)k[0],(unsigned long long)k[1],(unsigned long long)k[2],(unsigned long long)n);}
        {std::fprintf(f,"## callers\n");for(const auto &[k,n]:callers)std::fprintf(f,"%llx %llx %llx %llx %llu\n",(unsigned long long)k[0],(unsigned long long)k[1],(unsigned long long)k[2],(unsigned long long)k[3],(unsigned long long)n);}
        dump("guest pc",guest);dump("guest ra",caller);dump("outside guest pc",outside);
        // Samples outside the executable, by module (the module bases move every run).
        std::map<std::string,uint64_t> modules;const auto base=uint64_t(GetModuleHandleW(nullptr));
        for(const auto &[rva,n]:host){if(rva<0x10000000)continue;HMODULE m=nullptr;char name[MAX_PATH]="?";
            if(GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCSTR>(base+rva),&m))GetModuleFileNameA(m,name,MAX_PATH);
            modules[name]+=n;}
        std::fprintf(f,"## modules\n");for(const auto &[name,n]:modules)std::fprintf(f,"%s %llu\n",name.c_str(),(unsigned long long)n);
        std::fclose(f);}
};
// A crash prints where it happened (offsets from the executable's base, for nm) and the guest PC/RA last
// published, then lets Windows end the process as before.
LONG WINAPI reportCrash(EXCEPTION_POINTERS *info){
    const auto base=uint64_t(GetModuleHandleW(nullptr));const auto *record=info->ExceptionRecord;
    const auto rva=[&](uint64_t address){return address-base;};
    std::fprintf(stderr,"[vp2s:crash] exception %08lx at exe+%llx",record->ExceptionCode,(unsigned long long)rva(uint64_t(record->ExceptionAddress)));
    if(record->ExceptionCode==EXCEPTION_ACCESS_VIOLATION && record->NumberParameters>=2)
        std::fprintf(stderr," (%s %llx)",record->ExceptionInformation[0]==1?"write":"read",(unsigned long long)record->ExceptionInformation[1]);
    if(const auto *c=profileContext.load())std::fprintf(stderr," guest pc %x ra %x",c->pc,c->r[31].uw[0]);
    std::fprintf(stderr,"\n[vp2s:crash] callers:");
    CONTEXT u=*info->ContextRecord;
    for(int depth=0;depth<12;++depth){DWORD64 image=0;const auto *entry=RtlLookupFunctionEntry(u.Rip,&image,nullptr);
        if(!entry){u.Rip=*reinterpret_cast<DWORD64 *>(u.Rsp);u.Rsp+=8;}
        else{void *data=nullptr;DWORD64 frame=0;RtlVirtualUnwind(UNW_FLAG_NHANDLER,image,u.Rip,const_cast<PRUNTIME_FUNCTION>(entry),&u,&data,&frame,nullptr);}
        if(!u.Rip)break;std::fprintf(stderr," exe+%llx",(unsigned long long)rva(u.Rip));}
    std::fprintf(stderr,"\n");std::fflush(stderr);
    return EXCEPTION_CONTINUE_SEARCH;
}
}
#endif
// The game's thread one step above normal, on 4 cores and more: a frame has a fixed time, and a program working in the
// background took this thread's core for whole time slices in the middle of one. It sleeps between frames; the mesh
// workers it waits for are above it (native_models.cpp).
void gameThreadPriority(){
#ifdef _WIN32
    if(std::thread::hardware_concurrency()>=4)SetThreadPriority(GetCurrentThread(),1);   // THREAD_PRIORITY_ABOVE_NORMAL
#endif
}

int main(int argc,char **argv) {
    vp2s::ps2Denormals();   // the game runs on this thread
#ifdef _WIN32
    SetUnhandledExceptionFilter(reportCrash);
#endif
    // The launcher's texture pack work (--convert-textures, --remove-textures): done without the game.
    if(const auto done=vp2s::texturePackCommand(argc,argv,VP2S_IMAGES))return *done;
    // Voices resampled with the SPU2's own 4-point Gaussian table, as the console and PCSX2 do (issue #11: "pitch
    // distortions to certain instruments ... comparing it to PCSX2"). The engine's default, Catmull-Rom, keeps the highs
    // of voices played above their rate: in the opening's music +3..+10 dB over 6 kHz, heard as detuned, harsh notes.
    bozo::audio::Mixer::setGaussianInterpolation(true);
    bozo::host::FreeOptions options;
    options.elf=std::string(VP2S_IMAGES)+"/main.elf";
    options.frames=1; options.stallFields=120; options.printGameOutput=true;
    std::string capturePath;
    bool windowed=false,hiddenWindow=false,framesGiven=false;
#ifdef VP2S_NETPLAY
    bozo::net::CommandLine net;   // online co-op: --net-host / --net-join ... (docs/COOP_DESIGN.md)
#endif
    for(int i=1;i<argc;++i) {
        const std::string arg=argv[i];
        if(arg=="--frames")framesGiven=true;
#ifdef VP2S_BOZO_WINDOW
        if(arg=="--window"){windowed=true;continue;}
        // Test runs only: the window never shows and never takes the PC's devices (with --pad-script).
        if(arg=="--hidden-window"){windowed=hiddenWindow=true;continue;}
#endif
        if(arg=="--iso" && i+1<argc)options.iso=argv[++i];
        else if(arg=="--card-dir" && i+1<argc)options.cardDir=argv[++i];
        else if(arg=="--frames" && i+1<argc)options.frames=std::stoul(argv[++i]);
        else if(arg=="--pad-script" && i+1<argc)options.padScript=argv[++i];
        else if(arg=="--pad-script2" && i+1<argc)options.playerScripts[0]=argv[++i];   // player 2 (a second pad plugged in)
        else if(arg=="--load-state" && i+1<argc)options.loadState=argv[++i];
        else if(arg=="--load-state-at" && i+1<argc)options.loadStateFrame=std::stoul(argv[++i]);
        else if(arg=="--save-state" && i+1<argc)options.saveState=argv[++i];
        else if(arg=="--save-state-at" && i+1<argc)options.saveStateFrame=std::stoul(argv[++i]);
        else if(arg=="--zone" && i+1<argc){vp2s::armNativeZone(int32_t(std::strtol(argv[++i],nullptr,0)));}
        else if(arg=="--move" && i+1<argc){float x=0,y=0,z=0;
            if(std::sscanf(argv[++i],"%f,%f,%f",&x,&y,&z)!=3){std::fprintf(stderr,"--move takes X,Y,Z\n");return 2;}vp2s::armNativeMove(x,y,z);}
        else if(arg=="--warp" && i+1<argc){try{vp2s::armNativeWarp(vp2s::parseWarp(argv[++i],std::string(VP2S_IMAGES)+"/../warps.tsv"));}catch(const std::exception &e){std::fprintf(stderr,"%s\n",e.what());return 2;}}
        else if(arg=="--join" && i+1<argc){
            // Einherjar joins (ids 30..69, comma separated), one per map-interpreter fetch (native_warp.h).
            try{std::string list=argv[++i];size_t at=0;
                while(at<=list.size()){const size_t end=std::min(list.find(',',at),list.size());vp2s::armNativeJoin(uint32_t(std::stoul(list.substr(at,end-at),nullptr,0)));at=end+1;}
            }catch(const std::exception &e){std::fprintf(stderr,"--join: %s\n",e.what());return 2;}}
#ifdef VP2S_NETPLAY
        else if(net.consume(arg,[&]{return i+1<argc?std::string(argv[++i]):std::string();})){}
#endif
        else if(arg=="--battle" && i+1<argc){try{vp2s::armCommandLineBattle(vp2s::parseBattle(argv[++i]));}catch(const std::exception &e){std::fprintf(stderr,"%s\n",e.what());return 2;}}
#ifdef VP2S_BOZO_CAPTURE
        else if(arg=="--capture" && i+1<argc)capturePath=argv[++i];
#endif
        else { std::fprintf(stderr,"usage: vp2s-bozo-headless --iso FILE [--card-dir PRIVATE_DIR] [--frames N] [--pad-script FILE]\n"
                                   "       [--load-state FILE [--load-state-at FRAME]] [--save-state FILE --save-state-at FRAME]\n"
                                   "       [--warp MAP or MAP,X,Y,Z[,FACING[,ENTRY]]] (debug: the next event-script step changes map)\n"
                                   "       [--zone ID] (debug: the leader steps into the map's trigger zone ID; tools/vp2_exits.py lists them)\n"
                                   "       [--move X,Y,Z] (debug: the leader moves to that field position at the map script's next step)\n"
                                   "       [--battle ID[,STAGE[,FLAGS]]] (debug: the next event-script step starts battle ID, op 0x38)\n");
#ifdef VP2S_BOZO_CAPTURE
            std::fprintf(stderr,"GPU build also accepts --capture OUTPUT.png (hidden window, no host input)\n");
#endif
#ifdef VP2S_BOZO_WINDOW
            std::fprintf(stderr,"       [--window] (play: a window, the PC's gamepads and keyboard, sound, cards in the user folder)\n");
#endif
            return 2; }
    }
    if(options.iso.empty())if(const char *iso=VP2S_ENV("VP2S_ISO"))options.iso=iso;
    if(options.iso.empty()){
        // A player's game folder keeps the disc image next to the exe (tools/vp2s_build.py: a link to theirs, or a copy).
        const auto kept=std::filesystem::path(VP2S_IMAGES).parent_path().parent_path().parent_path()/"disc.iso";
        std::error_code error;
        if(std::filesystem::is_regular_file(kept,error))options.iso=kept.string();
    }
    if(options.iso.empty()) {std::fprintf(stderr,"user-owned USA ISO required\n");return 2;}
    // The game keeps its lists (sleeping threads' timers, files to read) between `di` and `ei`. Taking a timer or
    // another thread in there broke the timer list: the disc thread was put behind a timer that had just gone and
    // never woke, so a cutscene stood still and skipping it stayed black. VP2S_INTERRUPTS_TAKEN=1: as before.
    options.holdInterruptsOff=!VP2S_ENV("VP2S_INTERRUPTS_TAKEN");
#ifdef VP2S_BOZO_WINDOW
    if(windowed) {
        // Play: the game on the PC's clock, until the window closes (unless --frames).
        if(!capturePath.empty()){std::fprintf(stderr,"--capture is for headless runs (the window has F8)\n");return 2;}
        options.realTime=true;options.printGameOutput=false;options.stallFields=600;
        // The EE clock keeps the host's time when a frame runs long (BozoEngine FreeOptions::hostTimeClock): the sound,
        // made on the EE clock, then keeps real time below 60 frames a second instead of draining and crackling.
        options.hostTimeClock=true;
        // A frame in which the game waits several vblanks (a map change's) lasts as long as on the console and keeps all its
        // sound (FreeOptions::holdLeaps): cut to one vblank, the music carried over a map change jumped ahead (issue #26).
        options.holdLeaps=true;
        if(!framesGiven)options.frames=0;
        bozo::app::setIdentity({.title="Valkyrie Profile 2: Silmeria",.folder="VP2S_BozoEngine",.xdgFolder="vp2s-bozoengine",.bootElf="SLUS_214.52"});
        // The memory cards in the user folder (%APPDATA%\VP2S_BozoEngine\cards), never the
        // older runner's: test runs (--hidden-window) keep fresh cards in memory.
        if(options.cardDir.empty() && !hiddenWindow && !bozo::app::userDirectory().empty()){
            const auto cards=bozo::app::userDirectory()/"cards";std::filesystem::create_directories(cards);options.cardDir=cards.string();}
        // A test of the crash report (the launcher's self-test sets PS2X_TEST_CRASH) logs and catches it hidden too.
        if(!hiddenWindow || VP2S_ENV("PS2X_TEST_CRASH")){bozo::app::startLogging();bozo::app::installCrashHandler();}
        // The other regions' discs next to the USA one (or in the user folder's discs\) offer their languages; the
        // player's choice is kept in language.ini. Test runs use none (VP2S_VOICE_DISC names one).
        if(!hiddenWindow && !bozo::app::userDirectory().empty()){
            vp2s::loadFanTranslations(bozo::app::userDirectory()/"languages");
            vp2s::findLanguageDiscs({std::filesystem::absolute(options.iso).parent_path(),bozo::app::userDirectory()/"discs"},
                vp2s::languageDiscFiles(bozo::app::userDirectory()/"language.ini"));
            vp2s::loadLanguageSettings(bozo::app::userDirectory()/"language.ini");
            vp2s::loadDisplaySettings(bozo::app::userDirectory()/"display.ini");}   // the 16:9 style (native_widescreen.h)
        else if(const char *ini=VP2S_ENV("VP2S_LANGUAGE_INI")){   // tests: a language.ini of their own (its disc= lines)
            if(const char *lists=VP2S_ENV("VP2S_LANGUAGE_LISTS"))vp2s::loadFanTranslations(lists);   // and translation lists
            vp2s::findLanguageDiscs({},vp2s::languageDiscFiles(ini));vp2s::loadLanguageSettings(ini);}
        else if(const char *folder=VP2S_ENV("VP2S_LANGUAGE_FOLDER"))vp2s::findLanguageDiscs({folder});   // tests: no language.ini
    }
#endif
    options.gameTag="SLUS-21452";
    try {
        StrictHost host(options);
        bozo::ee::Dispatcher dispatcher(host);
        dispatcher.setFunctions(vp2_main_function_table,vp2_main_function_count,vp2_main_resume_table,vp2_main_resume_count);
        bozo::port::Registry registry;
        vp2s::installNativeKernelBindings(registry);
        vp2s::registerNativeMusic(registry);
        // guard retired graphics; no compatibility fallback. The site diagnostics take the whole path every call.
        for(const uint32_t pc:vp2s::kRetiredSites)if(conditionalStepsFor(pc))   // a NOP now: no handler may act on it
            throw std::runtime_error(std::format("retired site {:x} is listed by a conditional handler",pc));
        registry.nativeGraphics(VP2S_ENV("VP2S_VU_PLAIN")?&plainVectorInstruction:VP2S_ENV("VP2S_BOZO_WATCH") || VP2S_ENV("VP2S_BOZO_SITE_COUNTS") || VP2S_ENV("VP2S_BOZO_SITE_VERIFY") ||
                                VP2S_ENV("VP2S_BOZO_NO_SITE_CACHE")?&watchedNativeInstruction:&dispatchNativeFast);
        std::string error;
        if(!bozo::port::undeclared(registry,vp2_main_external_table,vp2_main_external_count).empty())
            throw std::runtime_error("native kernel bindings missing from generated externals");
        if(!host.native.setUp(dispatcher,vp2_main_external_table,vp2_main_external_count,&registry,error))
            throw std::runtime_error(error);
        vp2sBozoRegisterImages(dispatcher.runtime(),VP2S_IMAGES,[&](uint32_t pc){host.overlayExternals.insert(pc);dispatcher.bindLibrary(pc);});
        vp2s::installNativeMusic(dispatcher.runtime());
        vp2s::installNativeEntryCapture(dispatcher.runtime());
        vp2s::installGameRate(dispatcher.runtime());
        vp2s::installStickDeadZone(dispatcher.runtime());
        vp2s::decomp::g_portSites=&dispatchNativeInstruction;
        vp2s::decomp::install(dispatcher.runtime());   // decompiled routines (bozo/decomp/routine.h; VP2S_DECOMP=off|check)
        // Diagnostic: VP2S_DECOMP_WATCH_BLOCK=<id> records every access to that game-data block (decomp/access_watch.cpp).
        // Records moved out of guest RAM (decomp/moved.h) are taken when the game makes them.
        {auto previous=host.native.onFrame;Runtime *rt=&dispatcher.runtime();
            host.native.onFrame=[previous,rt](uint64_t frame,const R5900Context *ctx){if(previous)previous(frame,ctx);vp2s::decomp::moved::frame(rt);vp2s::decomp::sampleKept();};}
        if(VP2S_ENV("VP2S_DECOMP_WATCH_BLOCK") || VP2S_ENV("VP2S_DECOMP_WATCH_RANGE") || VP2S_ENV("VP2S_DECOMP_WATCH_ANCHOR")){auto previous=host.native.onFrame;Runtime *rt=&dispatcher.runtime();
            host.native.onFrame=[previous,rt](uint64_t frame,const R5900Context *ctx){if(previous)previous(frame,ctx);vp2s::decomp::watchFrame(rt,ctx);};}
        // Diagnostic, off by default: VP2S_BOZO_TRACE_FN=<file of hex function addresses> logs each call of those game
        // functions (caller, a0..a3, v0 on return) from frame VP2S_BOZO_TRACE_FN_FROM to _TO (decimal). Only calls made
        // through bozo_call_indirect (across modules) are seen: calls inside one module are direct C++ calls.
        if(const char *list=VP2S_ENV("VP2S_BOZO_TRACE_FN")){
            static uint64_t from=0,to=~0ull;static std::atomic<uint64_t> *frameNow=nullptr;
            if(const char *v=VP2S_ENV("VP2S_BOZO_TRACE_FN_FROM"))from=std::strtoull(v,nullptr,10);
            if(const char *v=VP2S_ENV("VP2S_BOZO_TRACE_FN_TO"))to=std::strtoull(v,nullptr,10);
            static std::atomic<uint64_t> frames{0};frameNow=&frames;
            std::ifstream in(list);std::string word;unsigned count=0;
            while(in>>word){const auto at=uint32_t(std::strtoul(word.c_str(),nullptr,16));
                if(at==0x29a460 || at==0x201f20)continue;   // already overridden natively
                dispatcher.runtime().functions.setOverride(at,[](uint8_t *ram,R5900Context *c,Runtime *rt){
                    const auto target=c->pc,ra=c->r[31].uw[0];const auto frame=frameNow->load();const bool on=frame>=from && frame<=to;
                    if(on)std::fprintf(stderr,"[vp2s:fn] %llu %x ra=%x a0=%x a1=%x a2=%x a3=%x\n",(unsigned long long)frame,target,ra,
                        c->r[4].uw[0],c->r[5].uw[0],c->r[6].uw[0],c->r[7].uw[0]);
                    const auto f=rt->functions.generated(target);if(!f)throw std::runtime_error(std::format("traced function {:x} not compiled",target));
                    f(ram,c,rt);
                    if(on)std::fprintf(stderr,"[vp2s:fn] %llu <- %x v0=%x\n",(unsigned long long)frame,target,c->r[2].uw[0]);});
                ++count;}
            std::fprintf(stderr,"[vp2s:fn] tracing %u functions\n",count);
            auto previous=host.native.onFrame;host.native.onFrame=[previous](uint64_t frame,const R5900Context *ctx){if(previous)previous(frame,ctx);frameNow->store(frame);};
        }
        if(const char *audit=VP2S_ENV("VP2S_BOZO_SITE_AUDIT")){siteAudit(&dispatcher.runtime(),audit);return 0;}
        // Languages from the player's other discs (VP2S_VOICE_DISC=<image> for tests): laid between frames.
        if(const char *voices=VP2S_ENV("VP2S_VOICE_DISC"))vp2s::setVoiceDisc(voices);
        if(const char *text=VP2S_ENV("VP2S_TEXT_DISC"))vp2s::setTextDisc(text);
        vp2s::prepareLanguages(options.iso);
        {auto previous=host.native.onFrame;Runtime *rt=&dispatcher.runtime();auto *libraries=&host.native.libraries();const std::string usa=options.iso;
            host.native.onFrame=[previous,rt,libraries,usa](uint64_t frame,const R5900Context *ctx){if(previous)previous(frame,ctx);
                vp2s::applyLanguages(rt,libraries->cd.disc,usa);};}
        // Cheats (F2 > Cheats; VP2S_CHEAT_* for tests): applied between frames on the game's thread.
        vp2s::coop::bind(&dispatcher.runtime());   // co-op: the battle's characters by player (bozo/native_coop.h)
        {auto *libs=&host.native.libraries();
            vp2s::coop::setPadReader([libs](int slot,bozo::libs::PadInputState &out){if(libs->pad.input)libs->pad.input->read(libs->framesEnded,slot,out);});}   // co-op: the battle's characters by player (bozo/native_coop.h)
        // Co-op field ghosts: one step at each frame's end, from the guests' pads of the frame that just ran (every machine
        // has them: the lockstep did not let the frame run without them).
        // The map's collision, one vertical column: the game's own query 3e6d30 as its ground query 422330 calls it, on the
        // map object [[48e048] + 8] + c4, run as one engine out-call between frames. It returns the heights of every
        // surface the column crosses (0 outside the map's collision grid). Every machine calls it the same way.
        const auto coopColumn=[d=&dispatcher](Runtime *rt,const R5900Context *ctx,const float (&at)[3],float *heights,int max)->int{
            const auto word=[&](uint32_t a){uint32_t v=0;if(const auto *p=vp2s::guestBytes(rt,a,4))std::memcpy(&v,p,4);return v;};
            if(!ctx || !rt->functions.generated(0x3e6d30) || word(0x3e6d30)!=0x27bdfdf0u)return -1;   // mod003 (field) not resident
            const uint32_t field=word(vp2s::coop::kGhostLeader),map=field?word(field+8):0,collision=map?word(map+0xc4):0;
            if(!collision)return -1;
            // Scratch below the running thread's stack pointer (the game's math sites take records from 100000 up
            // only): the point, the heights after it, then the callee's stack under them.
            const uint32_t sp=uint32_t(ctx->r[29].uw[0]);
            if(sp<0x110000 || sp>=0x2000000)return -1;
            const uint32_t kPoint=(sp-0x400)&~15u,kHeights=kPoint+0x10,kStack=kPoint-0x10;constexpr int kMax=128;
            auto *point=vp2s::guestBytes(rt,kPoint,16);const float q[4]={at[0],at[1],at[2],1.f};std::memcpy(point,q,16);
            R5900Context call=*ctx;
            call.r[4].ud[0]=collision;call.r[5].ud[0]=kPoint;call.r[6].ud[0]=kHeights;call.r[7].ud[0]=0;
            call.r[8].ud[0]=1;call.r[9].ud[0]=0;call.r[10].ud[0]=1;call.r[11].ud[0]=0;call.r[29].ud[0]=kStack;
            call.pc=0x3e6d30;call.r[31].ud[0]=0;
            vp2s::decomp::moved::GuestCallScope moved(rt);   // records moved out of RAM back for the guest code
            d->beginOutcall(&call);
            try{bozo_call_indirect(rt->memory.flat(),&call,rt,0x3e6d30);}catch(...){d->endOutcall(&call);throw;}
            d->endOutcall(&call);
            if(call.pc!=0)throw std::runtime_error("co-op column query 3e6d30 did not return");
            const int n=std::clamp(int(call.r[2].sw[0]),0,kMax);
            if(heights)std::memcpy(heights,vp2s::guestBytes(rt,kHeights,4*std::min(n,max)),4*std::min(n,max));
            return n;};
        if(const char *dump=VP2S_ENV("VP2S_COOP_COLUMN_DUMP")){auto previous=host.native.onFrame;Runtime *rt=&dispatcher.runtime();const uint64_t when=std::strtoull(dump,nullptr,10);
            host.native.onFrame=[previous,rt,when,coopColumn](uint64_t frame,const R5900Context *ctx){if(previous)previous(frame,ctx);
                if(frame!=when)return;
                const auto word=[&](uint32_t a){uint32_t v=0;if(const auto *p=vp2s::guestBytes(rt,a,4))std::memcpy(&v,p,4);return v;};
                const uint32_t who=word(word(vp2s::coop::kGhostLeader)+0x18);float l[3];std::memcpy(l,vp2s::guestBytes(rt,who+0xa0,12),12);
                std::fprintf(stderr,"[coop:column] leader %x at %.1f %.1f %.1f\n",who,l[0],l[1],l[2]);
                if(const uint32_t cam=word(vp2s::coop::kFieldCamera)){float m[16];std::memcpy(m,vp2s::guestBytes(rt,cam+0x2f0,64),64);
                    float c[3];for(int j=0;j<3;++j)c[j]=-(m[j]*m[3]+m[4+j]*m[7]+m[8+j]*m[11]);
                    float h[128];const int n=coopColumn(rt,ctx,c,h,128);
                    std::fprintf(stderr,"[coop:column] camera %.1f %.1f %.1f column %d first %.1f\n",c[0],c[1],c[2],n,n>0?h[0]:0.f);}
                static const float step=[]{const char *v=VP2S_ENV("VP2S_COOP_COLUMN_STEP");return v?float(std::atof(v)):50.f;}();
                for(int j=-20;j<=20;++j){std::string line;for(int i=-30;i<=30;++i){float h[128];const float at[3]={l[0]+i*step,l[1],l[2]+j*step};
                    const int n=coopColumn(rt,ctx,at,h,128);float best=1e30f;for(int k=0;k<n;++k)if(std::fabs(h[k]-l[1])<std::fabs(best-l[1]))best=h[k];
                    line+=std::format(" {}:{:.0f}",n,n>0?best:0.f);}
                    std::fprintf(stderr,"[coop:column] z%+d%s\n",int(j*step),line.c_str());}};}
        {auto previous=host.native.onFrame;Runtime *rt=&dispatcher.runtime();auto *pads=&host.native.libraries().pad;auto *nativeHost=&host.native;
            host.native.onFrame=[previous,rt,pads,nativeHost,coopColumn](uint64_t frame,const R5900Context *ctx){if(previous)previous(frame,ctx);
                if(vp2s::coop::players()<2 || !pads->input)return;
                const auto ran=uint32_t(nativeHost->framesEnded()-1);
                vp2s::coop::stepGhosts(rt,[&](int player,bozo::libs::PadInputState &out){pads->input->read(ran,player,out);},
                    [&](const float (&at)[3],float *heights,int max){return coopColumn(rt,ctx,at,heights,max);});};}
        {auto previous=host.native.onFrame;Runtime *rt=&dispatcher.runtime();
            host.native.onFrame=[previous,rt](uint64_t frame,const R5900Context *ctx){if(previous)previous(frame,ctx);
                // Tests (co-op): this machine's Foes 1 HP switch turns on at that frame, as the player's F2 click would.
                if(static const char *at=VP2S_ENV("VP2S_TEST_WEAK_AT");at && frame==std::strtoull(at,nullptr,10))vp2s::nativeCheats().weakEnemies=true;
                vp2s::applyNativeCheats(rt);
                // Debug only, off by default: VP2S_BOZO_DEBUG_POKE=addr:word[,addr:word...] (hex) writes those words
                // between frames, every frame (an experiment's fixed guest data, e.g. an enemy's encounter table).
                // An item may end in @from-to (decimal frames, inclusive): written only in that window.
                struct Poke{uint32_t at,word;uint64_t from=0,to=~0ull;};
                static const std::vector<Poke> pokes=[]{std::vector<Poke> v;
                    if(const char *list=VP2S_ENV("VP2S_BOZO_DEBUG_POKE")){std::stringstream in(list);std::string item;
                        while(std::getline(in,item,','))if(const auto colon=item.find(':');colon!=std::string::npos){
                            Poke p{uint32_t(std::stoul(item.substr(0,colon),nullptr,16)),uint32_t(std::stoul(item.substr(colon+1),nullptr,16))};
                            if(const auto at=item.find('@');at!=std::string::npos){const auto dash=item.find('-',at);
                                p.from=std::stoull(item.substr(at+1,dash-at-1));p.to=dash==std::string::npos?p.from:std::stoull(item.substr(dash+1));}
                            v.push_back(p);}}
                    return v;}();
                // A record moved out of RAM (decomp/moved.h) is written where it lives now.
                for(const auto &p:pokes)if(frame>=p.from && frame<=p.to){
                    uint8_t *q=vp2s::decomp::moved::at(p.at,4);if(!q)q=rt->memory.hostPointer(p.at,4);if(q)std::memcpy(q,&p.word,4);}};}   // raw RAM
        // Save states (--save-state FILE --save-state-at N, --load-state FILE [--load-state-at N]):
        // VP2S's own part. The engine saves EE memory, the dispatcher, the kernel, its libraries
        // and its host; VP2S adds the IOP modules' host, the SDK clock and the native owners that
        // keep what the game told them once (docs/BOZO_MIGRATION.md, save states). Owners with a
        // capture in flight make a save wait. VP2S_STATE_TRACE=1 names each owner as it is saved
        // or loaded (a failed load then names its owner).
        host.native.stateSections()->add(vp2s::world::memorySection(&dispatcher.runtime()));
        host.native.stateSections()->add({"vp2s",[&](bozo::state::Archive &a){host.dbc->serialize(a);
                auto &c=host.sdkClock;bozo::state::fields(a,c.initialized,c.running,c.epoch,c.base,c.deadlineSerial);
                static const bool trace=VP2S_ENV("VP2S_STATE_TRACE")!=nullptr;
                const auto step=[&](const char *name){if(trace)std::fprintf(stderr,"[state] vp2s %s\n",name);};
                step("assets");host.assets.serialize(a);step("models");host.models.serialize(a);
                step("textures");host.textures.serialize(a);step("sprites");host.sprites.serialize(a,host.textures);
                const vp2s::PictureContext pictures{host.textures,host.glyphs,&dispatcher.runtime(),&host.assets};
                step("windows");host.windows.serialize(a,pictures);step("texts");host.uiTexts.serialize(a,pictures);step("math");vp2s::serializeMathState(a,&dispatcher.runtime());
                // Added after the first states: an older state's section ends here.
                step("battle images");if(!a.loading() || !a.atEnd())host.textures.serializeBlocks(a);
                step("battle sprites");if(!a.loading() || !a.atEnd())host.battleSprites.serialize(a);
                step("random");if(!a.loading() || !a.atEnd())host.procedural.serialize(a);
                else if(const char *seed=VP2S_ENV("VP2S_STATE_RANDOM_SEED")){
                    // Explicit upgrade of a state older than the random field: the stream's bits as
                    // measured from the same seeded boot (no draw had advanced it before 4a45d8).
                    host.procedural.seed(uint32_t(std::stoul(seed,nullptr,16)));std::fprintf(stderr,"[state] vp2s random stream set to %06x\n",host.procedural.bits());}
                step("battle blends");if(!a.loading() || !a.atEnd())host.battleSprites.serializeBlends(a);
                step("battle uvs");if(!a.loading() || !a.atEnd())host.battleSprites.serializeUvs(a);
                step("battle tests");if(!a.loading() || !a.atEnd())host.battleSprites.serializeTests(a);
                step("depth probes");if(!a.loading() || !a.atEnd())host.depthProbes.serialize(a);
                step("scene");host.scene.serialize(a,&dispatcher.runtime());
                step("debug fonts");host.fonts.serialize(a,host.textures);
                step("model sections");if(!a.loading() || !a.atEnd())host.models.serializeSections(a);
                // The text language the state was made in: its text, font and file sizes are in its RAM, so a European
                // one stays for this session (another European disc's files would not fit them); an English state (or
                // an older one) takes the language chosen now.
                step("text language");if(!a.loading() || !a.atEnd()){std::string code=vp2s::runningTextLanguage();bozo::state::io(a,code);
                    // Online, the host's state: the session's text is the host's, English too (the files differ in size, and
                    // the memory with them); a machine without that disc puts its own game back and says why.
                    if(a.loading() && host.native.lockstep() && code!=vp2s::runningTextLanguage()){
                        const auto *disc=code=="en"?nullptr:vp2s::languageDisc(code);
                        if(code!="en" && !disc)throw std::runtime_error(std::format("the host plays with another text language ({}): add that disc (the launcher's Languages tab), or ask the host for English",code));
                        vp2s::setTextDisc(disc?disc->path:std::string());}
                    if(a.loading() && code!="en" && code!=vp2s::runningTextLanguage()){
                        if(const auto *disc=vp2s::languageDisc(code)){vp2s::setTextDisc(disc->path);
                            std::fprintf(stderr,"[state] made with the %s text: kept for this session\n",disc->name.c_str());}
                        else std::fprintf(stderr,"[state] made with the %s text, whose disc is not found\n",code.c_str());}}
                step("language pictures");if(!a.loading() || !a.atEnd())host.textures.serializeLanguagePictures(a);
                step("language models");if(!a.loading() || !a.atEnd())host.models.serializeLanguagePacks(a);
                step("armed battle");if(!a.loading() || !a.atEnd())vp2s::serializeNativeBattle(a);
                step("session settings");if(!a.loading() || !a.atEnd())vp2s::serializeSessionSettings(a);
                // The native jitter's seed and draw count (native_seed.h): a reloaded state, or a co-op guest given the
                // host's state, draws the same next values as the run that saved it (desync seen at 68100 when a
                // guest joined just after a battle started loading).
                step("initialization draws");if(!a.loading() || !a.atEnd())bozo::state::fields(a,host.seed,host.initializationDraws());
                {bool open=a.loading()?false:host.controller.sendOpen();
                    step("controller send");if(!a.loading() || !a.atEnd())bozo::state::fields(a,open);
                    if(a.loading())host.controller.stateLoaded(open);}
                // After the controller send: a state of the released game ends there.
                step("session voices");if(!a.loading() || !a.atEnd())vp2s::serializeSessionVoices(a,host.native.lockstep());
                if(a.loading()){host.textures.finishStateLoad();host.mediaBuffers.stateLoaded();}
                step("done");},
            [&]{for(auto why:{host.dbc->unsaveable(),host.sprites.unsaveable(),host.windows.unsaveable(),host.uiTexts.unsaveable(),host.scene.unsaveable()})
                    if(!why.empty())return why;
                // Owners whose open records later publish into guest memory: a save waits for them.
                const std::pair<const char *,size_t> open[]={{"particle build",host.particles.outstanding()},{"particle update",host.particleUpdates.outstanding()},
                    {"squad",host.squads.outstanding()},{"motion update",host.motion.outstanding()},{"media buffer",host.mediaBuffers.outstanding()},
                    {"screen rectangle",host.screenRects.outstanding()},{"battle sprite flush",host.battleSprites.outstanding()},{"screen zoom",host.screenZooms.outstanding()},
                    {"state setup",host.stateSetups.outstanding()},{"debug font",host.fonts.outstanding()}};
                for(const auto &[name,count]:open)if(count)return std::format("a native {} is in flight",name);
                if(host.mediaBuffers.playing())return std::string("a movie is playing");
                if(vp2s::nativeOcclusionOpen(&dispatcher.runtime()))return std::string("a native occlusion pass is in flight");
                if(host.columnCaptures.live(&dispatcher.runtime()))return std::string("a native battle column capture is in flight");
                return std::string();}});
        // The world: game state moved out of guest RAM (native_world.h, docs/DECOMP_PLAN.md). Its own section, after
        // "vp2s": saved and loaded with RAM, compared by the co-op lockstep with RAM; optional, so older states load.
        vp2s::coop::addWorldPart();
        host.native.stateSections()->add(vp2s::world::section(&dispatcher.runtime()));
        // A state that fails to load ends the run: going on from boot would replay the
        // route silently (a model-section change once made every named state fail).
        host.native.onStateMessage=[](bool ok,const std::string &message){std::fprintf(stderr,"[state] %s\n",message.c_str());
            if(!ok && message.ends_with("the state was put back as it was"))throw std::runtime_error("save state failed to load: "+message);};
#ifdef _WIN32
        SamplingProfiler profiler;startHangDump();
        if(const char *out=VP2S_ENV("VP2S_BOZO_PROFILE")){
            const char *from=VP2S_ENV("VP2S_BOZO_PROFILE_FROM");
            // Started from the first frame, on the thread that runs the game: the window runs it beside its own (render) thread.
            auto previous=host.native.onFrame;const std::string path=out;const uint64_t first=from?std::stoull(from):0;
            host.native.onFrame=[previous,&profiler,path,first,workFrom=std::chrono::steady_clock::now()](uint64_t frame,const R5900Context *ctx)mutable{
                if(!profiler.target && !profiler.render)profiler.start(path.c_str(),first);
                if(profiler.slowMs>0)profiler.frameDone(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-workFrom).count()-profilePacedNs.exchange(0)/1e6,frame);
                profileFrame=frame;profileContext=ctx;if(previous)previous(frame,ctx);
                if(profiler.slowMs>0){std::lock_guard lock(profiler.counting);profiler.pending.clear();}   // the pacing's samples
                workFrom=std::chrono::steady_clock::now();};
            if(const char *until=VP2S_ENV("VP2S_BOZO_PROFILE_TO"))profiler.to=std::stoull(until);
            if(const char *slow=VP2S_ENV("VP2S_BOZO_PROFILE_SLOW"))profiler.slowMs=std::stod(slow);
            // VP2S_BOZO_PROFILE_RENDER=1: the window's own thread (its presents) instead of the game's.
            profiler.render=VP2S_ENV("VP2S_BOZO_PROFILE_RENDER")!=nullptr;
        }
#endif
        if(const char *at=VP2S_ENV("VP2S_LOAD_STATE_AT")){
            // Diagnostic: an in-game state load (the window's F7: requestLoad, at a frame's end) at game frame <frame>, of
            // <path> ("<frame>:<path>"), for tests of what a load leaves behind (user 2026-12-03: terrain flickers after one).
            const std::string spec=at;const auto colon=spec.find(':');
            if(colon!=std::string::npos){const uint64_t when=std::stoull(spec.substr(0,colon));const std::string path=spec.substr(colon+1);
                auto previous=host.native.onFrame;
                host.native.onFrame=[previous,when,path,&host,done=false](uint64_t frame,const R5900Context *ctx)mutable{
                    if(!done && frame>=when){done=true;host.native.requestLoad(path);}
                    if(previous)previous(frame,ctx);};}
        }
        // Test windows (--hidden-window) skip the player's video settings: a texture pack from PS2X_TEXTURE_PACK.
        if(hiddenWindow)if(const char *pack=std::getenv("PS2X_TEXTURE_PACK");pack && *pack && std::string(pack)!="off")
            bozo::render::TextureReplacements::instance().setFolder(pack);
#ifdef VP2S_BOZO_CAPTURE
        if(!windowed && !capturePath.empty()){host.depthByPresent=true;bozo::render::Renderer::instance().setDepthBlocking(true);
            // Captures with a texture pack (the window's texture_pack): PS2X_TEXTURE_PACK=<folder>.
            if(const char *pack=std::getenv("PS2X_TEXTURE_PACK");pack && *pack && std::string(pack)!="off")
                bozo::render::TextureReplacements::instance().setFolder(pack);}
#endif
        if(const char *slow=VP2S_ENV("VP2S_BOZO_SLOW_FRAMES")){
            // Diagnostic: every game frame that took longer than <ms> of host time (load stalls), and on Windows the time
            // this thread itself ran in it, which other programs on a busy PC hardly change.
            const double limit=std::stod(slow);auto previous=host.native.onFrame;
            host.native.onFrame=[previous,limit,last=std::chrono::steady_clock::now(),ran=uint64_t(0),stamp=uint64_t(0)](uint64_t frame,const R5900Context *ctx)mutable{
                const auto now=std::chrono::steady_clock::now();const double ms=std::chrono::duration<double,std::milli>(now-last).count();last=now;
                double own=ms;
#ifdef _WIN32
                ULONG64 cycles=0;QueryThreadCycleTime(GetCurrentThread(),&cycles);const uint64_t tsc=__rdtsc();
                if(tsc>stamp)own=ms*double(cycles-ran)/double(tsc-stamp);
                ran=cycles;stamp=tsc;
#endif
                if(ms>limit)std::fprintf(stderr,"[vp2s:slow] frame %llu took %.1f ms (own %.1f)\n",(unsigned long long)frame,ms,own);
                if(previous)previous(frame,ctx);};
        }
        if(const char *at=VP2S_ENV("VP2S_BOZO_TRACE_MODELS_AT")){
            // Diagnostic only: every model batch (texture, palette, colours, box) of one frame.
            const uint64_t traced=std::stoull(at);auto previous=host.native.onFrame;
            host.native.onFrame=[previous,traced](uint64_t frame,const R5900Context *ctx){if(previous)previous(frame,ctx);vp2s::setNativeModelTrace(frame+1==traced);};
        }
#ifdef VP2S_BOZO_CAPTURE
        if(const char *every=VP2S_ENV("VP2S_BOZO_CAPTURE_EVERY"); every && !capturePath.empty()){
            // Diagnostic only: a numbered capture every N frames from VP2S_BOZO_CAPTURE_FROM,
            // so one long route run shows what each scripted input did.
            const uint64_t step=std::max<uint64_t>(1,std::stoull(every));
            const char *fromText=VP2S_ENV("VP2S_BOZO_CAPTURE_FROM");const uint64_t from=fromText?std::stoull(fromText):0;
            const auto stem=capturePath.size()>4 && capturePath.ends_with(".png")?capturePath.substr(0,capturePath.size()-4):capturePath;
            auto previous=host.native.onFrame;
            host.native.onFrame=[previous,step,from,stem](uint64_t frame,const R5900Context *ctx){
                if(previous)previous(frame,ctx);
                if(frame<from || (frame-from)%step)return;
                try{vp2s::captureNativeFrame(stem+"_"+std::to_string(frame)+".png");}
                catch(const std::exception &e){std::fprintf(stderr,"[vp2s:diagnostic] capture at frame %llu unavailable: %s\n",static_cast<unsigned long long>(frame),e.what());}
            };
        }
#endif
#ifdef VP2S_NETPLAY
        // Online co-op (BozoEngine netplay, docs/COOP_DESIGN.md): every player runs this game; only the pads travel. Off
        // until a player hosts or joins (F2 > Online co-op, or --net-host / --net-join in a headless run).
        bozo::net::NetplayOptions netOptions;
        netOptions.gameTag=options.gameTag;netOptions.portVersion="vp2s-coop-3";
        // The build's identity (cmake/vp2s_build_id.cmake): two players' builds of one release match wherever each was
        // installed; the engine's default, the executable's hash, differs (the executable holds the install's paths).
        {const std::string_view id=vp2s::buildId();uint64_t h=14695981039346656037ull;for(const char ch:id){h^=uint8_t(ch);h*=1099511628211ull;}
         netOptions.buildHash=h?h:1;}
#ifdef BOZO_NET_PLAYER_MASK
        netOptions.maxPlayers=4;netOptions.holdPlayers=net.holdPlayers;
#endif
        netOptions.cardFolder=options.cardDir;
        netOptions.hashSections={vp2s::world::kSection,vp2s::world::kMemorySection};   // the world is game state, compared like RAM
#if defined(VP2S_BOZO_WINDOW) && defined(BOZO_NET_PLAYER_NAMES)
        // The player's name (F2 > Online co-op, user 2026-12-16), shown to the others over their characters.
        if(!hiddenWindow && !bozo::app::userDirectory().empty()){const auto u8=(bozo::app::userDirectory()/"netplay_name.txt").u8string();netOptions.nameFile.assign(u8.begin(),u8.end());}
#endif
        if(options.loadState.empty())vp2s::armedBattleFollowsStates();
        netOptions.hold=net.hold;vp2s::holdBattleForSession(net.hold);
        // The port's own state the game depends on that lives outside EE RAM (the native jitter's seed and draws, the
        // procedural random stream, an armed debug battle, the session's settings): compared at every hash with EE RAM
        // (engine portDigest), so a difference shows at once, not when it first reaches the game (the seed's took 60
        // frames). Nothing is written into the game's memory for it.
        netOptions.portDigest=[&host]{
            uint64_t h=14695981039346656037ull;
            const auto mix=[&](uint64_t v){for(int i=0;i<8;++i){h^=uint8_t(v>>(8*i));h*=1099511628211ull;}};
            mix(host.seed);mix(host.initializationDraws());mix(host.procedural.bits());mix(vp2s::nativeBattlePending());
            mix(vp2s::sessionSettingsDigest());
            // Test: VP2S_COOP_TEST_DIGEST_SKEW=1 on one machine makes its digest differ (the desync must be reported).
            if(static const bool skew=VP2S_ENV("VP2S_COOP_TEST_DIGEST_SKEW")!=nullptr;skew)mix(1);
            // Diagnostic: VP2S_COOP_WORLD_DUMP=<file stem> writes the moved state compared at every hash (<stem>_<frame>.world).
            if(static const char *stem=VP2S_ENV("VP2S_COOP_WORLD_DUMP");stem){const auto world=vp2s::world::bytes();
                if(FILE *out=std::fopen((std::string(stem)+"_"+std::to_string(host.native.framesEnded())+".world").c_str(),"wb")){std::fwrite(world.data(),1,world.size(),out);std::fclose(out);}
                std::fprintf(stderr,"[coop] frame %llu seed %x draws %llu random %x battle %d settings %016llx\n",static_cast<unsigned long long>(host.native.framesEnded()),unsigned(host.seed),static_cast<unsigned long long>(host.initializationDraws()),unsigned(host.procedural.bits()),int(vp2s::nativeBattlePending()),static_cast<unsigned long long>(vp2s::sessionSettingsDigest()));}
            return h;};
        netOptions.notify=[](const std::string &line){std::fprintf(stderr,"[net] %s\n",line.c_str());
#ifdef VP2S_BOZO_WINDOW
            bozo::app::notify(line);
#endif
        };
#if defined(VP2S_BOZO_WINDOW) && defined(BOZO_NET_WAITING)
        // While a sync or a late player holds the game: the picture dimmed with a line (user 2026-12-16).
        netOptions.waiting=[](const char *text){bozo::app::showWaiting(text);};
#endif
        bozo::net::Lockstep lockstep(host.native,netOptions);
        {std::string netError;if(!net.start(lockstep,netError)){std::fprintf(stderr,"netplay: %s\n",netError.c_str());return 2;}}
        // The host's settings are the session's (native_cheats.h): a change on the host sends its state again, so every
        // machine takes it at the same frame; asked again only if no capture took it within 3 s. Only at a calm moment
        // (user 2026-12-16: a change as the opening movie began held the host while the guest played the movie alone).
        {auto previous=host.native.onFrame;
         host.native.onFrame=[previous,&lockstep,&dispatcher,asked=std::chrono::steady_clock::time_point{}](uint64_t frame,const R5900Context *ctx)mutable{
             if(previous)previous(frame,ctx);
             if(!bozo::net::live() || bozo::net::guest())return;
             const auto change=vp2s::sessionChange();if(change.empty() || !vp2s::coop::calmMoment(&dispatcher.runtime()))return;
             const auto now=std::chrono::steady_clock::now();if(now-asked<std::chrono::seconds(3))return;
             asked=now;std::fprintf(stderr,"[vp2s:coop] the host's settings changed (%s): sending the state again\n",change.c_str());lockstep.resync();};}

#endif
        uint64_t frames=0;
#ifdef VP2S_BOZO_WINDOW
        if(windowed) {
#ifdef VP2S_NETPLAY
            bozo::net::registerNetplayTab(lockstep);
#endif
            // The engine's real-time layer: the game on a thread of its own, the window showing what the
            // renderer publishes, the PC's gamepads and keyboard as the pads, the mixer's samples played.
            bozo::app::DevicePad pad;
            vp2s::RangedPads devices(pad);   // with the player's stick range (native_sticks.h)
            if(options.padScript.empty() && !hiddenWindow)host.native.libraries().pad.input=&devices;
            // The speakers' queue: 64 ms (the engine's default 32). A map change still has frames of about 26 ms
            // (2026-11-29, warp 79 -> 13), and the sound is made on the game's frames, so a 32 ms queue ran dry for 17 ms
            // (the crackle the user heard); the hidden window's queue model shows 0 ms missing at 64.
            bozo::app::AudioOptions audioOptions;audioOptions.latencyMs=64;audioOptions.maxQueueMs=250;audioOptions.stats=true;   // underruns in the log every 2 s
            bozo::app::AudioDevice audio(audioOptions);
            // A test run plays nothing on the PC's speakers: it counts the samples and their loudest.
            uint64_t testSamples=0;int testPeak=0;
            // A test run also models the speakers' queue for a few targets (the AudioDevice's start and drop rules,
            // drained at 48 kHz in real time): the milliseconds a player would hear missing (underrun) or dropped.
            struct QueueModel{double target,max,level=0;bool started=false,dropping=false;double underrunMs=0,droppedMs=0;};
            std::vector<QueueModel> models{{32,64},{48,96},{64,250}};auto lastPush=std::chrono::steady_clock::now();
            // VP2S_WINDOW_SOUND_FILE=<file.wav>: a test run also writes its sound there (48 kHz stereo 16-bit).
            std::FILE *soundFile=nullptr;
            if(hiddenWindow)if(const char *f=VP2S_ENV("VP2S_WINDOW_SOUND_FILE"))if((soundFile=std::fopen(f,"wb"))){
                const uint8_t header[44]={'R','I','F','F',0,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,1,0,2,0,0x80,0xbb,0,0,0,0xee,2,0,4,0,16,0,'d','a','t','a',0,0,0,0};
                std::fwrite(header,1,44,soundFile);}
            if(hiddenWindow)host.native.onAudio=[&](uint64_t,const int16_t *samples,size_t count){testSamples+=count;
                if(soundFile)std::fwrite(samples,4,count,soundFile);
                for(size_t k=0;k<2*count;++k)testPeak=std::max(testPeak,std::abs(int(samples[k])));
                const auto now=std::chrono::steady_clock::now();const double elapsed=std::chrono::duration<double,std::milli>(now-lastPush).count();lastPush=now;
                for(auto &m:models){
                    if(m.started){m.level-=elapsed;if(m.level<0){m.underrunMs-=m.level;m.level=0;}}
                    const double added=count/48.0;
                    if(m.level>m.max || (m.dropping && m.level>m.target)){m.dropping=true;m.droppedMs+=added;continue;}
                    m.dropping=false;m.level+=added;if(!m.started && m.level>=m.target)m.started=true;}};
            else if(audio.open())host.native.onAudio=[&audio](uint64_t,const int16_t *samples,size_t count){audio.push(samples,count);};
            else std::fprintf(stderr,"[vp2s:window] no audio device: the game plays without sound\n");
            // Frames held to the game rate (60, or 120: native_frame.h) at most; a slower frame is not held.
            bozo::app::FramePacer pacer;uint64_t heldFrames=0;double heldMs=0;
            {auto previous=host.native.onFrame;host.native.onFrame=[previous,&pacer,&host,&heldFrames,&heldMs](uint64_t frame,const R5900Context *ctx){if(previous)previous(frame,ctx);
#ifdef _WIN32
                const auto paceFrom=std::chrono::steady_clock::now();profilePacing=true;
#endif
                pacer.setCap(uint32_t(vp2s::runningGameRate()));   // 60, or 120 in control (Graphics > Game Rate)
                if(const double hold=host.native.leapHoldSeconds();hold>0){pacer.hold(hold);heldFrames++;heldMs+=hold*1000;}
                pacer.frameEnd();
#ifdef _WIN32
                profilePacing=false;profilePacedNs+=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-paceFrom).count();
#endif
                };}
            // Widescreen (bozo/native_widescreen.h): the Video tab's switch and the game's own "Select screen size" answer
            // stay one setting. The game's answer (at boot, or a loaded save's) sets the Video tab's; a change made in the
            // Video tab is written into the game's answer. The window shows 16:9 while it is on.
            bozo::app::video::offerWidescreen(true);
            {auto previous=host.native.onFrame;Runtime *rt=&dispatcher.runtime();
                host.native.onFrame=[previous,rt,keep=!hiddenWindow,game=std::optional<bool>(),engine=std::optional<bool>(),posted=std::optional<bool>(),aspect=-1.f,inSession=false,ownAnswer=false](uint64_t frame,const R5900Context *ctx)mutable{
                    if(previous)previous(frame,ctx);
                    struct Shapes{Runtime *rt;uint64_t frame;~Shapes(){vp2s::updateCameraShapes(rt,frame);}} shapes{rt,frame};   // after the mode is settled below
                    const auto shared=bozo::app::video::shared();
                    const auto flag=vp2s::gameWidescreenFlag(rt);
                    // Online co-op (docs/COOP_DESIGN.md, Presentation): the screen size changes the game's own numbers (its zoom,
                    // the frustum it stores, what a battle loads first), so every machine computes the wide world, and each
                    // draws it in its own shape: 4:3 shows the middle, 16:9 all of it. The host sets the game's answer to
                    // 16:9 and sends its state; the answer goes back to this machine's own when the session ends.
                    if(vp2s::onlineSession()){
                        if(!vp2s::onlineGuest() && flag && !*flag){vp2s::setGameWidescreenFlag(rt,true);vp2s::noteSessionRequest();}
                        static const char *test=VP2S_ENV("VP2S_OWN_PICTURE");   // tests: 4:3 or 16:9 in the hidden window
                        const bool own=shared.open?shared.applied.widescreen:!test || std::string(test)!="4:3",stretch=own && vp2s::widescreenStretched();
                        vp2s::requestWidescreen(flag.value_or(false));vp2s::setOwnPicture(own && !stretch?vp2s::OwnPicture::World:vp2s::OwnPicture::Standard);
                        inSession=true;ownAnswer=own;
                        const float want=vp2s::widescreenShown()?4.f/3.f*std::ceil(640.f*vp2s::kWideFactor/2)*2/640.f:stretch?16.f/9.f:0.f;
                        if(want!=aspect){bozo::app::setPictureAspect(want);aspect=want;}
                        return;}
                    if(inSession){inSession=false;vp2s::setOwnPicture(vp2s::OwnPicture::World);posted.reset();
                        if(flag){vp2s::setGameWidescreenFlag(rt,ownAnswer);game=ownAnswer;engine=ownAnswer;}
                        return;}
                    if(!shared.open){   // the hidden test window has no Video tab: the game's answer alone
                        // Tests: VP2S_GAME_SCREEN=4:3 or 16:9 sets the game's own screen size answer (its own code paths, issue #13).
                        if(static const char *answer=VP2S_ENV("VP2S_GAME_SCREEN");answer && flag && *flag!=(std::string(answer)=="16:9"))
                            vp2s::setGameWidescreenFlag(rt,std::string(answer)=="16:9");
                        if(static const bool trace=VP2S_ENV("VP2S_GAME_SCREEN")!=nullptr;trace && flag)
                            if(static std::optional<bool> shown;shown!=flag){shown=flag;std::fprintf(stderr,"[vp2s:widescreen] game answer %s\n",*flag?"16:9":"4:3");}
                        static const char *forced=VP2S_ENV("PS2X_WIDESCREEN");   // tests: on / off over the game's answer
                        const bool on=forced?(std::string(forced)=="on" || std::string(forced)=="1"):flag.value_or(false);
                        const bool stretch=on && vp2s::widescreenStretched();vp2s::requestWidescreen(on && !stretch);
                        // Tests: VP2S_OWN_PICTURE=4:3 shows a wide world in 4:3, as a machine of a co-op session may.
                        static const bool standard=[]{const char *own=VP2S_ENV("VP2S_OWN_PICTURE");return own && std::string(own)=="4:3";}();
                        if(standard)vp2s::setOwnPicture(vp2s::OwnPicture::Standard);
                        const float want=!on || (standard && !vp2s::widescreenShown())?0.f:stretch?16.f/9.f:4.f/3.f*std::ceil(640.f*vp2s::kWideFactor/2)*2/640.f;
                        if(want!=aspect){bozo::app::setPictureAspect(want);aspect=want;}
                        return;}
                    // Tests: VP2S_SCREEN_SCRIPT=FRAME:standard|wide|stretched,... picks the Screen Size at those frames, as the
                    // Settings page does (the switches between the modes in a running game, issue #25).
                    static std::map<uint64_t,std::string> script=[]{std::map<uint64_t,std::string> steps;
                        const char *text=VP2S_ENV("VP2S_SCREEN_SCRIPT");std::istringstream in(text?text:"");std::string step;
                        while(std::getline(in,step,','))if(const auto at=step.find(':');at!=std::string::npos)steps[std::stoull(step)]=step.substr(at+1);
                        return steps;}();
                    if(!script.empty() && frame>=script.begin()->first){
                        const auto mode=script.begin()->second;script.erase(script.begin());auto s=shared.applied;s.widescreen=mode!="standard";
                        bozo::app::video::post(s,false);vp2s::setWidescreenStretched(mode=="stretched");
                        std::fprintf(stderr,"[vp2s:widescreen] test: %s at frame %llu\n",mode.c_str(),static_cast<unsigned long long>(frame));}
                    bool on=shared.applied.widescreen;
                    if(posted){if(on==*posted)posted.reset();else on=*posted;}   // the post is applied at a later window frame
                    if(flag && flag!=game){
                        if(*flag!=on){auto settings=shared.applied;settings.widescreen=*flag;bozo::app::video::post(settings,keep);on=*flag;posted=on;
                            std::fprintf(stderr,"[vp2s:widescreen] the game's screen size answer: %s\n",on?"16:9":"4:3");}
                        game=flag;engine=on;}
                    else if(engine && *engine!=on && flag){vp2s::setGameWidescreenFlag(rt,on);game=on;}
                    // Stretched 16:9 (issue #12): the game keeps its own 16:9 answer (its zoom-out), its 4:3 picture is drawn as
                    // in 4:3 (no widened views or anchors) and shown stretched to 16:9, as a TV or PCSX2 shows it.
                    const bool stretch=on && vp2s::widescreenStretched();
                    engine=on;vp2s::requestWidescreen(on && !stretch);
                    const float want=!on?0.f:stretch?16.f/9.f:4.f/3.f*std::ceil(640.f*vp2s::kWideFactor/2)*2/640.f;
                    if(want!=aspect){bozo::app::setPictureAspect(want);aspect=want;}
                };}
            // The game's Settings page: Video and Graphics (the window's settings, applied and saved as F2 > Video's Apply)
            // and Quit (bozo/native_settings_tabs.h). The hidden test window keeps its video.ini: no changes there.
            // A test names its own video.ini (PS2X_VIDEO_CONFIG) to exercise the bridge in the hidden window.
            if(!hiddenWindow || VP2S_ENV("PS2X_VIDEO_CONFIG"))vp2s::setSettingsVideoBridge(
                []()->std::optional<vp2s::SettingsVideo>{
                    const auto shared=bozo::app::video::shared();if(!shared.open)return std::nullopt;
                    const auto &a=shared.applied;using bozo::app::video::WindowMode;using Display=vp2s::SettingsVideo::Display;
                    return vp2s::SettingsVideo{.widescreen=a.widescreen,
                        .display=a.mode==WindowMode::Windowed?Display::Window:a.mode==WindowMode::Borderless?Display::Borderless:Display::FullScreen,
                        .width=a.width,.height=a.height,.frameRate=a.frameRate,.antiAliasing=a.antiAliasing>0,.textureFilter=a.textureSmoothing>0,
                        .pauseInBackground=a.pauseInBackground,.sizes=shared.resolutions};},
                [](const vp2s::SettingsVideo &v){
                    const auto shared=bozo::app::video::shared();if(!shared.open)return;
                    auto s=shared.applied;using bozo::app::video::WindowMode;using Display=vp2s::SettingsVideo::Display;
                    s.widescreen=v.widescreen;
                    s.mode=v.display==Display::Window?WindowMode::Windowed:v.display==Display::Borderless?WindowMode::Borderless:WindowMode::Fullscreen;
                    if(v.width>0 && v.height>0){s.width=v.width;s.height=v.height;}
                    static_assert(bozo::render::Renderer::kFrameRateUnlimited==1000000);s.frameRate=v.frameRate;   // native_settings_tabs.cpp: kUnlimitedFrameRate
                    if(v.antiAliasing!=(s.antiAliasing>0))s.antiAliasing=v.antiAliasing?4:0;
                    if(v.textureFilter!=(s.textureSmoothing>0))s.textureSmoothing=v.textureFilter?16:0;
                    s.pauseInBackground=v.pauseInBackground;
                    bozo::app::video::post(s,true);});
            vp2s::setSettingsQuit([&host]{host.native.requestStop();});
            // The button icons (bozo/native_pad_icons.h): the player's choice, Auto as player 1's controller (an Xbox pad
            // shows Xbox buttons), looked at about once a second. Test windows keep VP2S_BUTTON_ICONS.
            if(!hiddenWindow){auto previous=host.native.onFrame;
                host.native.onFrame=[previous](uint64_t frame,const R5900Context *ctx){if(previous)previous(frame,ctx);
                    if(frame%60)return;
                    auto shown=vp2s::ButtonIcons::PlayStation;
                    if(const int choice=vp2s::buttonIconsChoice();choice==2)shown=vp2s::ButtonIcons::Xbox;
                    else if(choice==0){namespace input=bozo::app::input;int gamepad=-1;
                        // config() takes the input lock itself: taking configMutex() around it locked it twice on this
                        // thread and stopped every visible window at its first frame (0.1.4, the window thread waiting too).
                        gamepad=input::config().players[0].gamepad;
                        if(input::padStyle(0,gamepad)==bozo::app::PadStyle::Xbox)shown=vp2s::ButtonIcons::Xbox;}
                    if(shown!=vp2s::buttonIcons()){vp2s::setButtonIcons(shown);
                        std::fprintf(stderr,"[vp2s:icons] %s buttons\n",shown==vp2s::ButtonIcons::Xbox?"Xbox":"PlayStation");}};}
            vp2s::setEngineStickDeadZone([](float fraction){bozo::app::input::setStickDeadZone(fraction);});
            // F2 > Game: the game's own steps a second (native_frame.h; saved in display.ini). Not in the camp menu's
            // Graphics page: its panel holds 13 choices, all used.
            bozo::app::ui::registerTab("Game",[]{
                namespace ui=bozo::app::ui;
                static const char *const kRates[]={"60","120"};
                int rate=vp2s::gameRate()==120;
                if(ui::choiceRow("Game Rate","120: the game steps 120 times a second while you walk. Battles, menus and cutscenes stay at 60. "
                                 "Set Frame Rate to 120 or more to see every step.",&rate,kRates,2)){
                    vp2s::setGameRate(rate?120:60);vp2s::saveDisplaySettings();}
                // The sticks' dead zone (native_sticks.h): both sticks, every player.
                static const char *const kZones[]={"Game (25%)","15%","10%","5%","Off"};static constexpr int kPercent[]={-1,15,10,5,0};
                int zone=0;for(int k=0;k<5;++k)if(kPercent[k]==vp2s::stickDeadZone())zone=k;
                if(ui::choiceRow("Stick Dead Zone","How far a stick moves before it counts. Game ignores the first quarter, as on "
                                 "the PS2; less answers sooner (Off: a drifting stick moves the camera).",&zone,kZones,5)){
                    vp2s::setStickDeadZone(kPercent[zone]);vp2s::saveDisplaySettings();}
                // How far a stick must go to count as pushed all the way (native_sticks.h).
                static const char *const kRanges[]={"Full","90%","80%","70%","60%"};
                int range=std::clamp((100-vp2s::stickRange()+5)/10,0,4);
                if(ui::choiceRow("Stick Range","How far you push a stick for a full push. If the character turns but hardly walks, "
                                 "yours stops short: choose less.",&range,kRanges,5)){
                    vp2s::setStickRange(100-range*10);vp2s::saveDisplaySettings();}
                if(vp2s::onlineGuest())ImGui::TextDisabled("Online co-op: the host's Game Rate and dead zone are used until the session ends.");});
            // F2 > Languages: the voices of the other discs found (shown only when there is one).
            if(!vp2s::languageDiscs().empty())bozo::app::ui::registerTab("Languages",[]{
                namespace ui=bozo::app::ui;
                if(vp2s::onlineGuest())ImGui::TextDisabled("Online co-op: the host's voices and text are used until the session ends.");
                ui::heading("Voices");
                {static const char *const kVoices[]={"English","Japanese"};
                 int voices=vp2s::voiceLanguage()=="ja";
                 if(vp2s::japaneseVoicesOffered()){
                     if(ui::choiceRow("Voices","Japanese includes the lip sync. A line already playing finishes in its language.",&voices,kVoices,2))
                         vp2s::setVoiceLanguage(voices?"ja":"en");}
                 else ui::beginRow("Voices","Japanese voices: add the Japanese disc (the launcher's Languages tab)."),ImGui::TextUnformatted("English"),ui::endRow();}
                ui::heading("Text");
                {std::vector<std::string> codes={"en"},names={"English"};
                 for(const auto *d:vp2s::textLanguagesOffered()){codes.push_back(d->code);names.push_back(d->name);}
                 std::vector<const char *> labels;for(const auto &n:names)labels.push_back(n.c_str());
                 int text=0;for(size_t k=0;k<codes.size();++k)if(codes[k]==vp2s::textLanguage())text=int(k);
                 if(ui::choiceRow("Text",codes.size()>1?"Changes from the next start of the game.":"Other text: add a European disc (the launcher's Languages tab).",
                                  &text,labels.data(),int(labels.size())))vp2s::setTextLanguage(codes[size_t(text)]);}
                ui::heading("Discs found");
                for(const auto &d:vp2s::languageDiscs()){ui::beginRow(d.name.c_str(),nullptr);
                    ImGui::TextUnformatted(std::filesystem::path(d.path).filename().string().c_str());ui::endRow();}});
            // F2 > Cheats: applied on the game's thread by the native sites (bozo/native_cheats.cpp), drawn with the settings
            // window's rows (bozo/app/settings_tabs.h). The camp menu's Cheats entry is on in the window unless
            // VP2S_CHEAT_MENU says otherwise; it lists the same cheats.
            if(!VP2S_ENV("VP2S_CHEAT_MENU"))vp2s::nativeCheats().campEntry=true;
            bozo::app::ui::registerTab("Cheats",[]{
                namespace ui=bozo::app::ui;
                auto &cheats=vp2s::nativeCheats();
                if(vp2s::onlineGuest())ImGui::TextDisabled("Online co-op: the host's cheats are used; yours come back when the session ends.");
                else if(vp2s::onlineSession())ImGui::TextDisabled("Online co-op: your cheats are everyone's (a change sends your game to the others).");
                auto toggle=[](const char *label,const char *what,std::atomic<bool> &flag){bool on=flag;if(ui::toggleRow(label,what,&on))flag=on;};
                ui::heading("Camp menu");
                toggle("Cheats entry","In the camp menu, before Sealstones: the same cheats from the game.",cheats.campEntry);
                ui::heading("Battle");
                toggle("Infinite health","Party HP stays full; the records' anti-cheat checksums are rewritten as the game does.",cheats.infiniteHealth);
                toggle("Weak enemies","Enemies drop to 1 HP.",cheats.weakEnemies);
                toggle("100% drop rate","Every enemy drop and the battle's bonus item.",cheats.alwaysDrop);
                {static constexpr int kSteps[]={1,2,3,5,10,100,1000};static constexpr const char *kNames[]={"x1","x2","x3","x5","x10","x100","x1000"};
                 int step=0;for(int k=0;k<7;++k)if(cheats.expMultiplier>=kSteps[k])step=k;
                 if(ui::choiceRow("EXP multiplier","On the battle's total, shown on the results.",&step,kNames,7))cheats.expMultiplier=kSteps[step];}
                // Issue #6 (Trulio's pnach codes as native sites): battle, field and menus, then graphics.
                auto group=[&](bool graphics){for(const auto &sw:vp2s::nativeCheatSwitches()){
                    const bool hides=std::string_view(sw.name).starts_with("no") && std::string_view(sw.name)!="noEncounters";
                    if(hides==graphics)toggle(sw.label,sw.campHelp,cheats.*(sw.flag));}};
                group(false);
                ui::heading("Graphics");
                group(true);
                // Party copies: the same character more than once in the battle party (native_cheats.h, copyMember).
                ui::heading("Party copies");
                if(!cheats.rosterKnown)ImGui::TextDisabled("The party is not loaded yet.");
                else{
                    static int from=0,slot=0;static constexpr const char *kSlots[]={"Reserve","Square","Cross","Triangle","Circle"};
                    std::vector<std::string> members;std::vector<int> records;
                    for(unsigned k=0;k<vp2s::NativeCheats::kRoster;++k)if(const int id=cheats.rosterIds[k]){
                        const char *name=vp2s::party::characterName(id);
                        members.push_back(std::format("{}{}",*name?name:std::format("Character {}",id).c_str(),k<vp2s::party::kBattlePartySize?" (party)":""));
                        records.push_back(int(k));}
                    std::vector<const char *> labels;for(const auto &m:members)labels.push_back(m.c_str());
                    from=std::clamp(from,0,std::max(0,int(labels.size())-1));
                    if(!labels.empty())ui::choiceRow("Character","The member to copy: the copy has its own HP, EXP, equipment.",&from,labels.data(),int(labels.size()));
                    ui::choiceRow("Place the copy","A party slot (the one there goes to the reserve), or the reserve: Party > Configure.",&slot,kSlots,5);
                    unsigned copies=0;
                    for(unsigned k=1;k<vp2s::NativeCheats::kRoster;++k)if(const int id=cheats.rosterIds[k])
                        for(unsigned j=0;j<k;++j)if(cheats.rosterIds[j]==id){++copies;break;}
                    ui::beginRow("Copies",std::format("{} in the roster. Not in battle.",copies).c_str());
                    ImGui::BeginDisabled(records.empty());
                    if(ImGui::Button("Copy")){cheats.copySlot=slot-1;cheats.copyMember=records[size_t(from)];}
                    ImGui::EndDisabled();
                    ImGui::SameLine();ImGui::BeginDisabled(!copies);if(ImGui::Button("Remove copies"))cheats.removeCopies=true;ImGui::EndDisabled();
                    const int result=cheats.copyResult;if(result<0){ImGui::SameLine();ImGui::TextDisabled("refused (battle, or roster full)");}
                    ui::endRow(false);
                }
                ui::heading("Items and money");
                toggle("90 of every item you own","Key items left alone; items that stack to 1 stay at 1.",cheats.itemsAt90);
                {static int wanted=99999999;const auto money=cheats.money.load();
                 const std::string now=money>=0?std::format("Now {} OTH.",(long long)money):std::string("Not loaded yet.");
                 ui::beginRow("Money",now.c_str());ImGui::SetNextItemWidth(ui::rowWidth()*0.5f);
                 ImGui::InputInt("##money",&wanted,1000,100000);wanted=std::clamp(wanted,0,99999999);
                 const bool focused=ImGui::IsItemFocused();ImGui::SameLine();if(ImGui::Button("Set"))cheats.setMoney=wanted;ui::endRow(focused);}
                ImGui::Separator();
                // Items: names from tools/vp2_item_names.py (build_usa/bozo/item_names.txt, from your disc).
                static const std::vector<std::string> names=[]{std::vector<std::string> v;
                    std::ifstream in(std::filesystem::path(VP2S_IMAGES).parent_path()/"item_names.txt");
                    for(std::string line;std::getline(in,line);)v.push_back(line);return v;}();
                if(names.empty()){ImGui::TextDisabled("Items: no item_names.txt (run tools/vp2_item_names.py)");return;}
                if(!cheats.inventoryKnown){ImGui::TextDisabled("Items: the inventory is not loaded yet");return;}
                static char search[64]="";static int selected=-1,amount=99;
                ImGui::SetNextItemWidth(240);ImGui::InputTextWithHint("##search","Search items",search,sizeof search);
                std::string needle=search;std::transform(needle.begin(),needle.end(),needle.begin(),[](unsigned char c){return char(std::tolower(c));});
                if(ImGui::BeginChild("items",ImVec2(0,220),ImGuiChildFlags_Borders)){
                    for(unsigned id=0;id<names.size() && id<vp2s::NativeCheats::kItems;++id){
                        if(names[id].empty())continue;
                        std::string lower=names[id];std::transform(lower.begin(),lower.end(),lower.begin(),[](unsigned char c){return char(std::tolower(c));});
                        if(!needle.empty() && lower.find(needle)==std::string::npos)continue;
                        const auto held=cheats.counts[id].load();
                        const std::string label=held?std::format("{}  x{}##{}",names[id],held,id):std::format("{}##{}",names[id],id);
                        if(ImGui::Selectable(label.c_str(),selected==int(id)))selected=int(id);}
                }
                ImGui::EndChild();
                ImGui::SetNextItemWidth(120);ImGui::InputInt("Amount",&amount,1,10);amount=std::clamp(amount,0,99);
                ImGui::BeginDisabled(selected<0);
                ImGui::SameLine();if(ImGui::Button("Give")){cheats.giveCount=amount;cheats.giveItem=selected;}
                ImGui::SameLine();if(ImGui::Button("Remove")){cheats.giveCount=0;cheats.giveItem=selected;}
                ImGui::EndDisabled();
                if(selected>=0)ImGui::TextDisabled("Selected: %s (id %d), held %d",names[selected].c_str(),selected,int(cheats.counts[selected].load()));
            });
            // F2 > Teleport: the debug teleport (--warp) and battle launcher (--battle) from the panel. A request fires at
            // the next event-script step of any running interpreter (the field runs one; the title screen does not).
            bozo::app::ui::registerTab("Teleport",[]{
                if(vp2s::onlineSession()){ImGui::TextDisabled("Teleports are off during an online co-op session.");return;}
                static const std::vector<vp2s::WarpRow> rows=vp2s::loadWarpTable(std::string(VP2S_IMAGES)+"/../warps.tsv");
                static std::string last;
                if(rows.empty()){ImGui::TextDisabled("No warps.tsv (run tools/vp2_warps.py)");}
                else{
                    static char search[16]="";static int selectedMap=-1,selectedRow=-1;
                    ImGui::SetNextItemWidth(120);ImGui::InputTextWithHint("##map","Map id",search,sizeof search,ImGuiInputTextFlags_CharsDecimal);
                    ImGui::SameLine();ImGui::TextDisabled("%zu entry points, ids only", rows.size());
                    if(ImGui::BeginChild("maps",ImVec2(140,260),ImGuiChildFlags_Borders)){
                        int previous=-1;
                        for(const auto &r:rows){if(r.map==previous)continue;previous=r.map;
                            const auto label=std::to_string(r.map);if(search[0] && label.find(search)!=0)continue;
                            if(ImGui::Selectable(std::format("Map {}##m{}",r.map,r.map).c_str(),selectedMap==r.map)){selectedMap=r.map;selectedRow=-1;}}
                    }
                    ImGui::EndChild();ImGui::SameLine();
                    if(ImGui::BeginChild("entries",ImVec2(0,260),ImGuiChildFlags_Borders)){
                        if(selectedMap<0)ImGui::TextDisabled("Pick a map");
                        for(size_t i=0;i<rows.size();++i){const auto &r=rows[i];if(r.map!=selectedMap)continue;
                            const auto label=std::format("entry {}  ({}, {}, {})  facing {}  used {}x##r{}",r.entry,r.x,r.y,r.z,r.facing,r.uses,i);
                            if(ImGui::Selectable(label.c_str(),selectedRow==int(i)))selectedRow=int(i);}
                    }
                    ImGui::EndChild();
                    ImGui::BeginDisabled(selectedRow<0);
                    if(ImGui::Button("Warp")){const auto &r=rows[selectedRow];
                        vp2s::armNativeWarp({r.map,r.entry,r.x,r.y,r.z,-1,r.facing});last=std::format("Warp to map {} entry {} armed",r.map,r.entry);}
                    ImGui::EndDisabled();
                    if(vp2s::nativeWarpPending()){ImGui::SameLine();ImGui::TextColored(ImVec4(1,0.8f,0.3f,1),"waiting for the next script step...");}
                }
                ImGui::Separator();
                static char battle[16]="0x18";static int stage=0;
                ImGui::SetNextItemWidth(100);ImGui::InputText("Battle id",battle,sizeof battle);
                ImGui::SameLine();ImGui::SetNextItemWidth(100);ImGui::InputInt("Stage",&stage);stage=std::clamp(stage,0,0x7fff);
                ImGui::SameLine();
                if(ImGui::Button("Start battle")){
                    try{auto request=vp2s::parseBattle(std::string(battle)+","+std::to_string(stage));vp2s::armNativeBattle(request);
                        last=std::format("Battle {:#x} stage {} armed",request.battle,request.stage);}
                    catch(const std::exception &e){last=e.what();}}
                if(vp2s::nativeBattlePending()){ImGui::SameLine();ImGui::TextColored(ImVec4(1,0.8f,0.3f,1),"waiting...");}
                ImGui::TextDisabled("Stage 0 is the field's default. Requests fire at the next event-script step (not on the title screen).");
                if(!last.empty())ImGui::TextUnformatted(last.c_str());
            });
            bozo::app::WindowOptions window;
            if(!VP2S_ENV("PS2X_FRAME_STATS")){
#ifdef _WIN32
                _putenv("PS2X_FRAME_STATS=1");
#else
                setenv("PS2X_FRAME_STATS","1",1);
#endif
            }   // the game's per-frame work in the log too (cheap)
            window.title="Valkyrie Profile 2: Silmeria";window.aspect=4.0f/3.0f;window.stats=true;   // every 2 s in the log: frame and present rates (a player's slowdowns are then on record; VP2S_WINDOW_STATS no longer needed)
            window.hidden=hiddenWindow;window.captureScene=hiddenWindow;
            // The player's video.ini (size, mode, frame rate, filtering...), applied as the window opens and changed live by
            // F2 > Video and the game's Settings > Video. The hidden test window keeps the defaults, unless a test names
            // its own file (PS2X_VIDEO_CONFIG) to exercise them.
            if(!hiddenWindow || VP2S_ENV("PS2X_VIDEO_CONFIG")){
                bozo::app::video::loadAtStartup(window.width,window.height);window.videoSettings=true;}
            if(const char *dir=VP2S_ENV("VP2S_WINDOW_CAPTURE_DIR"))window.captureDir=dir;
            if(const char *list=VP2S_ENV("VP2S_WINDOW_CAPTURE_FRAMES")){std::stringstream in(list);for(std::string item;std::getline(in,item,',');)if(!item.empty())window.captureFrames.push_back(std::stoull(item));}
            std::string failure;
            bozo::app::Game game;
            game.run=[&]{gameThreadPriority();try{frames=host.native.run();return 0;}catch(const std::exception &e){failure=e.what();return 1;}};
            game.stop=[&]{host.native.requestStop();};
            game.framesEnded=[&]{return host.native.framesEnded();};
            game.saveState=[&](int slot){host.native.requestSave(bozo::app::stateSlotPath(slot));};
            game.loadState=[&](int slot){host.native.requestLoad(bozo::app::stateSlotPath(slot));};
            // A failed load is reported, not fatal, while playing.
            host.native.onStateMessage=[](bool,const std::string &message){std::fprintf(stderr,"[state] %s\n",message.c_str());bozo::app::notify(message);};
#ifdef _WIN32
            if(profiler.render)if(const char *out=VP2S_ENV("VP2S_BOZO_PROFILE"))profiler.start(out,profiler.from);
#endif
            const int code=bozo::app::runWindow(window,game,hiddenWindow?nullptr:&pad);
            audio.close();
            if(soundFile){const uint32_t data=uint32_t(testSamples*4),riff=data+36;   // the sizes, now known
                std::fseek(soundFile,4,SEEK_SET);std::fwrite(&riff,4,1,soundFile);std::fseek(soundFile,40,SEEK_SET);std::fwrite(&data,4,1,soundFile);std::fclose(soundFile);}
            if(hiddenWindow)std::fprintf(stderr,"[vp2s:window] sound: %llu stereo frames at 48 kHz (%.1f s), peak %d\n",
                                         (unsigned long long)testSamples,testSamples/48000.0,testPeak);
            if(hiddenWindow)std::fprintf(stderr,"[vp2s:window] frames held for the console's waits: %llu, %.1f ms in all\n",(unsigned long long)heldFrames,heldMs);
            if(hiddenWindow)for(const auto &m:models)std::fprintf(stderr,"[vp2s:window] speakers' queue %.0f ms (max %.0f): %.1f ms missing, %.1f ms dropped\n",
                                                                 m.target,m.max,m.underrunMs,m.droppedMs);
            const auto &stats=host.native.stats();
            std::fprintf(stderr,"[vp2s:bozo] frames=%llu libraries=%llu end=%s\n",(unsigned long long)frames,(unsigned long long)stats.libraryCalls,
                         failure.empty()?host.native.endReason().c_str():"native boundary");
            if(!failure.empty()){
                if(const char *tmpRam=VP2S_ENV("VP2S_BOZO_BOUNDARY_RAM"))   // diagnostic: EE RAM at the rejecting boundary (window runs too)
                    if(FILE *out=std::fopen(tmpRam,"wb")){std::fwrite(dispatcher.runtime().memory.flat(),1,0x2000000,out);std::fclose(out);}
                std::fprintf(stderr,"[vp2s:bozo] native boundary: %s\n",failure.c_str());
                if(!hiddenWindow)bozo::app::showMessage("The game reached code that is not native yet, so it stopped:\n\n"+failure,true);
                return 1;
            }
            // Tests: the end image of the hidden window too (the moved records in place), for what differs between two settings
            // that only the window has (tools/vp2_world_compare.py).
            if(const char *ramPath=VP2S_ENV("VP2S_BOZO_END_RAM");ramPath && hiddenWindow){
                vp2s::decomp::watchStop();
                if(vp2s::decomp::moved::writeInPlace(&dispatcher.runtime(),(std::string(ramPath)+".inplace").c_str()))
                    std::fprintf(stderr,"[vp2s:decomp] EE RAM with the moved records in place written to %s.inplace\n",ramPath);
                const auto world=vp2s::world::bytes();
                if(FILE *out=std::fopen((std::string(ramPath)+".world").c_str(),"wb")){std::fwrite(world.data(),1,world.size(),out);std::fclose(out);}}
            return code==3?3:0;
        }
#endif
        gameThreadPriority();
        try{frames=host.native.run();
#ifdef VP2S_NETPLAY
            lockstep.finish();
#endif
        }catch(...){
            // Diagnostic only: EE RAM at the rejecting boundary, for comparison with a PCSX2 state's eeMemory.bin.
            if(const char *ramPath=VP2S_ENV("VP2S_BOZO_BOUNDARY_RAM")){
                if(FILE *out=std::fopen(ramPath,"wb")){std::fwrite(dispatcher.runtime().memory.flat(),1,0x2000000,out);std::fclose(out);
                    std::fprintf(stderr,"[vp2s:diagnostic] EE RAM at the boundary written to %s\n",ramPath);}
            }
#ifdef VP2S_BOZO_CAPTURE
            if(!capturePath.empty() && VP2S_ENV("VP2S_BOZO_CAPTURE_BOUNDARY")){
                // Explicit diagnostic only: this is an incomplete frame, never
                // successful boot evidence. The original boundary still fails.
                try{
                    host.flushDeferredModels();bozo::render::Renderer::instance().endFrame();vp2s::captureNativeFrame(capturePath);
                    std::fprintf(stderr,"[vp2s:diagnostic] partial frame at rejecting boundary captured; run still failed\n");
                }catch(const std::exception &e){std::fprintf(stderr,"[vp2s:diagnostic] boundary capture unavailable: %s\n",e.what());}
            }
#endif
            throw;
        }
        // Diagnostic only: EE RAM at the frame limit too, for state comparisons at a chosen frame.
        vp2s::decomp::watchStop();   // the watched pages readable again (a kernel write from them would fail)
        if(const char *ramPath=VP2S_ENV("VP2S_BOZO_END_RAM")){
            // Cleaned routines against their drafts (VP2S_DECOMP_SCRUB): a waiting thread's frames hold saved registers and
            // return addresses in a draft, nothing in a cleaned one. Not compared: the threads' stacks (below the frames: what
            // ended calls left there).
            vp2s::decomp::moved::beforeEndImage=[&](uint8_t *ram){
                if(VP2S_ENV("VP2S_DECOMP_SCRUB"))for(const auto &[id,thread]:dispatcher.kernel().threads()){
                    if(thread->frames.empty())continue;
                    const uint32_t top=thread->stackSize?thread->stack+thread->stackSize:0x2000000u,sp=thread->frames[0]->ctx.r[29].uw[0]&0x1ffffffu;
                    const uint32_t low=thread->stackSize && thread->stackSize<=0x20000u?thread->stack:sp-0x10000u;
                    if(sp>=low && sp<top && top<=0x2000000u && top-low<=0x100000u)std::memset(ram+low,0,top-low);
                }
            };
            if(FILE *out=std::fopen(ramPath,"wb")){std::fwrite(dispatcher.runtime().memory.flat(),1,0x2000000,out);std::fclose(out);
                std::fprintf(stderr,"[vp2s:diagnostic] EE RAM at the frame limit written to %s\n",ramPath);}
            // With records moved out of RAM: the same RAM with them at their homes (<file>.inplace), which must hash as the
            // RAM did before the move.
            if(vp2s::decomp::moved::writeInPlace(&dispatcher.runtime(),(std::string(ramPath)+".inplace").c_str()))
                std::fprintf(stderr,"[vp2s:decomp] EE RAM with the moved records in place written to %s.inplace\n",ramPath);
            // The bench's second hash: the world (game state no longer in RAM) at the same frame, its bytes beside the
            // RAM's (<file>.world: the section as a save state holds it; tests read their parts from it).
            const auto world=vp2s::world::bytes();
            if(FILE *out=std::fopen((std::string(ramPath)+".world").c_str(),"wb")){std::fwrite(world.data(),1,world.size(),out);std::fclose(out);}
            std::fprintf(stderr,"[vp2s:world] hash=%016llx\n",static_cast<unsigned long long>(vp2s::world::hash()));
        }
#ifdef VP2S_BOZO_CAPTURE
        if(!capturePath.empty())vp2s::captureNativeFrame(capturePath);
#endif
        if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES")) {
            // Only the audited graphics-work queue header and descriptor metadata.
            // Do not dump payloads, arbitrary CPU pointers, or bootstrap material.
            auto &memory=dispatcher.runtime().memory;
            const auto word=[&](uint32_t address) {
                uint32_t value=0;
                const auto *p=memory.hostPointer(address,sizeof(value));   // raw RAM
                if(!p)throw std::runtime_error("queue diagnostic address outside native RAM");
                std::memcpy(&value,p,sizeof(value));return value;
            };
            const auto scene=word(0x35ddf8);
            if(scene>=0x100000 && scene<=0x2000000-0x40e0){
                std::fprintf(stderr,"[vp2s:scene-wait] scene=%x flags=%08x control=%x pending=%x/%x/%x\n",scene,word(scene+0x40dc),word(scene+0x40d0),word(scene+0x40a8),word(scene+0x40ac),word(scene+0x40b0));
                for(unsigned layer=0;layer<3;++layer){const auto object=word(scene+0x40a8+layer*4);
                    if(object>=0x100000 && object<=0x2000000-0x100){const auto type=word(object);
                        if(type>=0x100000 && type<=0x2000000-0x40)std::fprintf(stderr,"[vp2s:scene-wait] layer=%u object=%x class=%x method18=%x\n",layer,object,type,word(type+0x18));}
                }
            }
            for(uint32_t global:{0x35ddc8u,0x35ddd0u,0x35dde0u}){const auto queue=word(global);
                if(queue>=0x100000 && queue<=0x2000000-0x1014){const auto job=word(queue+0x1000),head=word(queue+0x1008),tail=word(queue+0x1004);
                    std::fprintf(stderr,"[vp2s:job-queue] global=%x queue=%x active=%x head=%u tail=%u controls=%08x\n",global,queue,job,head,tail,word(queue+0x1010));
                    if(job>=0x100000 && job<=0x2000000-0x10){const auto type=word(job);
                        if(type>=0x100000 && type<=0x2000000-0x10)std::fprintf(stderr,"[vp2s:job-queue] active class=%x begin=%x complete=%x\n",type,word(type+8),word(type+0xc));}
                    if(head<1024 && head!=tail){const auto pending=word(queue+head*4);if(pending>=0x100000 && pending<=0x2000000-0x10)std::fprintf(stderr,"[vp2s:job-queue] next=%x class=%x\n",pending,word(pending));}
                }
            }
            const uint32_t owner=word(0x35dd78);
            if(owner>=0x100000 && owner<=0x1ffffe8) {
                const uint32_t slots=word(owner+4), indices=word(owner+8), flags=word(owner+12);
                const unsigned capacity=indices&0xffff, active=indices>>16, next=flags&0xffff;
                std::fprintf(stderr,"[vp2s:queue] owner=%x slots=%x capacity=%u active=%u next=%u flags=%08x tail=%08x\n",
                             owner,slots,capacity,active,next,flags,word(owner+16));
                if(capacity<=1024 && active<capacity && next<capacity && slots>=0x100000 && slots<=0x2000000-capacity*16)
                    for(unsigned i=active,n=0;i!=next && n<16;i=(i+1)%capacity,++n)
                        std::fprintf(stderr,"[vp2s:queue] slot=%u type=%u source=%x count=%u\n",i,
                                     word(slots+i*16)&0xffff,word(slots+i*16+4),word(slots+i*16+8));
            }
        }
        const auto &stats=host.native.stats();
        std::fprintf(stderr,"[vp2s:bozo] frames=%llu libraries=%llu end=%s\n",
                     (unsigned long long)frames,(unsigned long long)stats.libraryCalls,host.native.endReason().c_str());
        return frames>=options.frames?0:1;
    } catch(const std::exception &e) {
        std::fprintf(stderr,"[vp2s:bozo] native boundary: %s\n",e.what());return 1;
    }
}
