cmake_minimum_required(VERSION 3.21)
project(VP2S_Bozo LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(VP2S_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")
set(VP2S_BOZO_DATA "${VP2S_ROOT}/build_usa/bozo" CACHE PATH "Ignored generated game code/images")
# BozoEngine: the release cmake/bozo_engine.json pins, fetched into external/BozoEngine/ (cmake/bozo_engine_fetch.cmake),
# unless VP2S_BOZO_ENGINE_ROOT names another tree (development: a BozoEngine checkout).
set(VP2S_BOZO_ENGINE_ROOT "" CACHE PATH "BozoEngine source tree (default: the pinned release, in external/BozoEngine/)")
get_filename_component(VP2S_ROOT_ABS "${VP2S_ROOT}" ABSOLUTE)
if(NOT VP2S_BOZO_ENGINE_ROOT OR VP2S_BOZO_ENGINE_ROOT STREQUAL "${VP2S_ROOT_ABS}/external/BozoEngine")
  include("${VP2S_ROOT}/cmake/bozo_engine_fetch.cmake")
  set(VP2S_BOZO_ENGINE_ROOT "${bozo_engine_tree}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${VP2S_ROOT}/cmake/bozo_engine.json")
endif()
option(VP2S_BOZO_CODE "Build the generated VP2S bring-up runner" OFF)
option(VP2S_BOZO_GPU_TESTS "Run synthetic renderer readbacks in a hidden window" OFF)
set(VP2S_BOZO_TEST_ISO "" CACHE FILEPATH "Optional private USA ISO for the bounded headless startup test")
# The playable runner (vp2s-bozo: --window) needs the engine's real-time layer (bozo_app: SDL3, Dear ImGui).
# Without a network, FETCHCONTENT_SOURCE_DIR_SDL3 / FETCHCONTENT_SOURCE_DIR_IMGUI name local source trees.
option(VP2S_BOZO_WINDOW "Build the playable windowed runner (vp2s-bozo)" ON)
# Online co-op (docs/COOP_DESIGN.md) is not announced yet (user 2026-12-17): a player's build leaves it out (no Online
# tab, no --net-host/--net-join, no invite bridge). Development trees configure -DVP2S_ONLINE=ON.
option(VP2S_ONLINE "Online co-op in vp2s-bozo (BozoEngine netplay)" OFF)
set(BOZO_APP ${VP2S_BOZO_WINDOW} CACHE BOOL "" FORCE)
set(BOZO_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
set(BOZO_REQUIRE_FFMPEG ON CACHE BOOL "" FORCE)
add_subdirectory("${VP2S_BOZO_ENGINE_ROOT}" engine)
# Online co-op's build identity (cmake/vp2s_build_id.cmake): the release, or the commit and its changes, not the
# executable's bytes, which hold the install folder's paths. Checked on every build, rewritten only when it changes.
set(VP2S_BUILD_ID_CPP "${CMAKE_CURRENT_BINARY_DIR}/vp2s_build_id.cpp")
add_custom_target(vp2s_build_id ALL
  COMMAND ${CMAKE_COMMAND} -DROOT=${VP2S_ROOT_ABS} -DOUT=${VP2S_BUILD_ID_CPP} -P ${VP2S_ROOT_ABS}/cmake/vp2s_build_id.cmake
  BYPRODUCTS ${VP2S_BUILD_ID_CPP} VERBATIM)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
enable_testing()
set(FIXTURE "${CMAKE_CURRENT_BINARY_DIR}/metadata-fixture")
add_custom_command(
  OUTPUT "${FIXTURE}/fixture_000.cpp" "${FIXTURE}/fixture_table.cpp" "${FIXTURE}/fixture_functions.h"
  COMMAND ${CMAKE_COMMAND} -E make_directory "${FIXTURE}"
  COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_bozo_prepare.py" --emit "${FIXTURE}/fixture.elf"
  COMMAND $<TARGET_FILE:bozo-recomp> "${FIXTURE}/fixture.elf" "${FIXTURE}" --prefix fixture --symbol-prefix fixture_ --files 1 --entries "${FIXTURE}/fixture.elf.entries" --no-comments
  DEPENDS bozo-recomp "${VP2S_ROOT}/tests/test_bozo_prepare.py" "${VP2S_ROOT}/tools/vp2_bozo_prepare.py")
add_executable(vp2s-bozo-metadata-check "${VP2S_ROOT}/tests/bozo_metadata_main.cpp"
  "${FIXTURE}/fixture_000.cpp" "${FIXTURE}/fixture_table.cpp")
target_include_directories(vp2s-bozo-metadata-check PRIVATE "${FIXTURE}")
target_link_libraries(vp2s-bozo-metadata-check PRIVATE bozo_runtime_core)
if(MINGW)
  target_link_options(vp2s-bozo-metadata-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-metadata COMMAND vp2s-bozo-metadata-check)
add_test(NAME vp2s-bozo-prepare COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_bozo_prepare.py")
add_test(NAME vp2s-engine-pin COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_engine_pin.py")
add_test(NAME vp2s-bozo-texture-manifest COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_bozo_texture_manifest.py")
add_test(NAME vp2s-bozo-glyph-conversion COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_bozo_glyphs.py")
# (the kernel's library names its object files in place of holding copies of them: packing 170 MB took up to a minute)
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  set(CMAKE_CXX_ARCHIVE_CREATE "<CMAKE_AR> qcT <TARGET> <LINK_FLAGS> <OBJECTS>")
  set(CMAKE_CXX_ARCHIVE_APPEND "<CMAKE_AR> qT <TARGET> <LINK_FLAGS> <OBJECTS>")
endif()
add_library(vp2s_bozo_kernel STATIC native_kernel.cpp native_timer.cpp native_settings.cpp native_seed.cpp native_modules.cpp native_controller.cpp native_frame.cpp native_bootstrap.cpp native_random.cpp native_math.cpp native_object_math.cpp native_trig.cpp native_frustum.cpp native_textures.cpp native_scene.cpp native_assets.cpp native_debug_font.cpp native_state_setup.cpp native_screen_rect.cpp native_battle_sprites.cpp native_capture_fade.cpp native_spr_writer.cpp native_screen_zoom.cpp native_flare.cpp native_occlusion.cpp native_depth_blur.cpp native_depth_probe.cpp native_glyphs.cpp native_ui_text.cpp native_warp.cpp native_entry_capture.cpp native_trail.cpp native_column_capture.cpp native_conditional_sites.cpp native_cheats.cpp native_coop.cpp native_code_check.cpp native_camp_cheats.cpp native_settings_tabs.cpp native_asset_pack.cpp native_fis_convert.cpp native_mesh_convert.cpp native_paths.cpp native_texture_pack.cpp)
target_sources(vp2s_bozo_kernel PRIVATE native_publication.cpp native_widescreen.cpp native_ui_anchor.cpp native_pad_icons.cpp native_sticks.cpp)
target_sources(vp2s_bozo_kernel PRIVATE native_ui_sprites.cpp native_state_ui.cpp native_coop_move.cpp)
target_sources(vp2s_bozo_kernel PRIVATE native_media_buffer.cpp native_movie_video.cpp)
target_sources(vp2s_bozo_kernel PRIVATE native_models.cpp)
target_sources(vp2s_bozo_kernel PRIVATE native_frame_filter.cpp)
target_sources(vp2s_bozo_kernel PRIVATE native_frame_copy.cpp)
target_sources(vp2s_bozo_kernel PRIVATE native_dof.cpp)
target_sources(vp2s_bozo_kernel PRIVATE native_language.cpp)
target_sources(vp2s_bozo_kernel PRIVATE native_haze.cpp)
target_sources(vp2s_bozo_kernel PRIVATE native_scene_clip.cpp)
target_sources(vp2s_bozo_kernel PRIVATE native_map_panel.cpp)
target_sources(vp2s_bozo_kernel PRIVATE native_feedback.cpp)
target_sources(vp2s_bozo_kernel PRIVATE native_world.cpp)
target_sources(vp2s_bozo_kernel PRIVATE decomp/install.cpp decomp/access.cpp decomp/frame.cpp decomp/game_data.cpp decomp/battle_loop.cpp decomp/field_step.cpp decomp/census_probes.cpp decomp/story.cpp decomp/battle_blocks.cpp decomp/leader.cpp decomp/general.cpp decomp/access_watch.cpp decomp/moved.cpp decomp/objects.cpp decomp/home_guard.cpp decomp/clean.cpp)
# (drafts: see below, where the modules' are added)
# The drafts of the work lists: the pieces made with the decompiled code (<VP2S_DECOMP_GENERATED>/pieces, tools/vp2_bozo_decomp.py:
# compiled with the modules' drafts, see below), else the files in decomp/ where a checkout has them.
if(NOT EXISTS "${VP2S_DECOMP_GENERATED}/pieces/lifted_field_00.cpp" AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/decomp/lifted_field.cpp")
  target_sources(vp2s_bozo_kernel PRIVATE decomp/lifted_readers.cpp decomp/lifted_story.cpp decomp/lifted_moved.cpp decomp/lifted_events.cpp decomp/lifted_field.cpp decomp/lifted_battle_core.cpp decomp/lifted_battle_enemies.cpp)
  set_source_files_properties(decomp/lifted_readers.cpp decomp/lifted_story.cpp decomp/lifted_moved.cpp decomp/lifted_events.cpp decomp/lifted_field.cpp decomp/lifted_battle_core.cpp decomp/lifted_battle_enemies.cpp PROPERTIES COMPILE_OPTIONS "-Og")
endif()
if(EXISTS "${VP2S_DECOMP_GENERATED}/pieces/lifted_field_00.cpp" OR EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/decomp/lifted_field.cpp")
  set_property(SOURCE decomp/install.cpp APPEND PROPERTY COMPILE_DEFINITIONS VP2S_DECOMP_LISTS)
endif()
add_executable(vp2s-bozo-feedback-check "${VP2S_ROOT}/tests/bozo_feedback_main.cpp")
target_link_libraries(vp2s-bozo-feedback-check PRIVATE vp2s_bozo_kernel bozo_render)
if(MINGW)
  target_link_options(vp2s-bozo-feedback-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-feedback COMMAND vp2s-bozo-feedback-check)
add_executable(vp2s-bozo-world-state-check "${VP2S_ROOT}/tests/bozo_world_state_main.cpp")
target_include_directories(vp2s-bozo-world-state-check PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(vp2s-bozo-world-state-check PRIVATE vp2s_bozo_kernel bozo_render)
if(MINGW)
  target_link_options(vp2s-bozo-world-state-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-world-state COMMAND vp2s-bozo-world-state-check)
add_executable(vp2s-bozo-decomp-views-check "${VP2S_ROOT}/tests/bozo_decomp_views_main.cpp")
target_link_libraries(vp2s-bozo-decomp-views-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-decomp-views-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-decomp-views COMMAND vp2s-bozo-decomp-views-check)
# Each resumable decompiled routine's sites are exactly its generated body's call returns and loop heads.
add_test(NAME vp2s-bozo-decomp-sites COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_decomp_sites.py"
  "${VP2S_BOZO_DATA}/generated" "${CMAKE_CURRENT_SOURCE_DIR}/decomp" --decomp "${VP2S_DECOMP_GENERATED}")
add_test(NAME vp2s-bozo-decomp-guards COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_decomp_guards.py"
  "${VP2S_BOZO_DATA}/images" "${CMAKE_CURRENT_SOURCE_DIR}/decomp" --generated "${VP2S_BOZO_DATA}/generated")
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/decomp/lifted_field.cpp")
add_test(NAME vp2s-bozo-decomp-lifted COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_decomp_lift.py"
  "${VP2S_BOZO_DATA}/generated" --decomp "${VP2S_DECOMP_GENERATED}"
  --list "${CMAKE_CURRENT_SOURCE_DIR}/decomp/block_readers.txt" --skip-ported
  --check "${CMAKE_CURRENT_SOURCE_DIR}/decomp/lifted_readers.cpp")
add_test(NAME vp2s-bozo-decomp-lifted-story COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_decomp_lift.py"
  "${VP2S_BOZO_DATA}/generated" --decomp "${VP2S_DECOMP_GENERATED}"
  --list "${CMAKE_CURRENT_SOURCE_DIR}/decomp/story_accessors.txt" --skip-ported --link linkLiftedStory
  --check "${CMAKE_CURRENT_SOURCE_DIR}/decomp/lifted_story.cpp")
add_test(NAME vp2s-bozo-decomp-lifted-moved COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_decomp_lift.py"
  "${VP2S_BOZO_DATA}/generated" --decomp "${VP2S_DECOMP_GENERATED}"
  --list "${CMAKE_CURRENT_SOURCE_DIR}/decomp/moved_accessors.txt" --skip-ported --link linkLiftedMoved
  --check "${CMAKE_CURRENT_SOURCE_DIR}/decomp/lifted_moved.cpp")
add_test(NAME vp2s-bozo-decomp-lifted-events COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_decomp_lift.py"
  "${VP2S_BOZO_DATA}/generated" --decomp "${VP2S_DECOMP_GENERATED}"
  --list "${CMAKE_CURRENT_SOURCE_DIR}/decomp/event_ops.txt" --skip-ported --link linkLiftedEvents
  --check "${CMAKE_CURRENT_SOURCE_DIR}/decomp/lifted_events.cpp")
add_test(NAME vp2s-bozo-decomp-lifted-field COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_decomp_lift.py"
  "${VP2S_BOZO_DATA}/generated" --decomp "${VP2S_DECOMP_GENERATED}"
  --list "${CMAKE_CURRENT_SOURCE_DIR}/decomp/field_manager.txt" --skip-ported --link linkLiftedField
  --check "${CMAKE_CURRENT_SOURCE_DIR}/decomp/lifted_field.cpp")
add_test(NAME vp2s-bozo-decomp-lifted-battle-core COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_decomp_lift.py"
  "${VP2S_BOZO_DATA}/generated" --decomp "${VP2S_DECOMP_GENERATED}"
  --list "${CMAKE_CURRENT_SOURCE_DIR}/decomp/battle_core.txt" --skip-ported --link linkLiftedBattleCore
  --check "${CMAKE_CURRENT_SOURCE_DIR}/decomp/lifted_battle_core.cpp")
add_test(NAME vp2s-bozo-decomp-lifted-battle-enemies COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_decomp_lift.py"
  "${VP2S_BOZO_DATA}/generated" --decomp "${VP2S_DECOMP_GENERATED}"
  --list "${CMAKE_CURRENT_SOURCE_DIR}/decomp/battle_enemies.txt" --skip-ported --link linkLiftedBattleEnemies
  --check "${CMAKE_CURRENT_SOURCE_DIR}/decomp/lifted_battle_enemies.cpp")
endif()
add_executable(vp2s-bozo-pad-icons-check "${VP2S_ROOT}/tests/bozo_pad_icons_main.cpp")
target_link_libraries(vp2s-bozo-pad-icons-check PRIVATE vp2s_bozo_kernel bozo_render)
if(MINGW)
  target_link_options(vp2s-bozo-pad-icons-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-pad-icons COMMAND vp2s-bozo-pad-icons-check "${VP2S_BOZO_DATA}/../vp2_textures" "${VP2S_BOZO_DATA}/textures.manifest")
add_executable(vp2s-bozo-warp-check "${VP2S_ROOT}/tests/bozo_warp_main.cpp")
target_link_libraries(vp2s-bozo-warp-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-warp-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-warp COMMAND vp2s-bozo-warp-check)
target_sources(vp2s_bozo_kernel PRIVATE native_particles.cpp)
target_sources(vp2s_bozo_kernel PRIVATE native_particle_draws.cpp)
target_sources(vp2s_bozo_kernel PRIVATE native_procedural.cpp)
target_sources(vp2s_bozo_kernel PRIVATE native_procedural_draws.cpp)
add_executable(vp2s-bozo-procedural-draws-check "${VP2S_ROOT}/tests/bozo_procedural_draws_main.cpp")
target_link_libraries(vp2s-bozo-procedural-draws-check PRIVATE vp2s_bozo_kernel bozo_render)
if(MINGW)
  target_link_options(vp2s-bozo-procedural-draws-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-procedural-draws COMMAND vp2s-bozo-procedural-draws-check)
if(VP2S_BOZO_GPU_TESTS)
  target_compile_definitions(vp2s-bozo-procedural-draws-check PRIVATE VP2S_PROCEDURAL_GPU=1)
  target_link_libraries(vp2s-bozo-procedural-draws-check PRIVATE SDL3::SDL3-static)
  add_test(NAME vp2s-bozo-procedural-draws-gpu COMMAND vp2s-bozo-procedural-draws-check --gpu)
  set_tests_properties(vp2s-bozo-procedural-draws-gpu PROPERTIES LABELS gpu)
endif()
set(PROJECTION_DIR "${CMAKE_CURRENT_BINARY_DIR}/procedural-projection-reference")
add_custom_command(OUTPUT "${PROJECTION_DIR}/projection_000.cpp" "${PROJECTION_DIR}/projection_table.cpp" "${PROJECTION_DIR}/projection_functions.h"
  COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_procedural_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${PROJECTION_DIR}" --build "${VP2S_BOZO_DATA}/.."
  COMMAND $<TARGET_FILE:bozo-recomp> "${PROJECTION_DIR}/fixture.elf" "${PROJECTION_DIR}" --prefix projection --symbol-prefix projection_ --files 1 --externals "${PROJECTION_DIR}/externals.txt" --no-comments
  DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_procedural_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf")
add_executable(vp2s-bozo-procedural-projection-check "${VP2S_ROOT}/tests/bozo_procedural_projection_main.cpp" "${PROJECTION_DIR}/projection_000.cpp" "${PROJECTION_DIR}/projection_table.cpp")
target_include_directories(vp2s-bozo-procedural-projection-check PRIVATE "${PROJECTION_DIR}")
target_link_libraries(vp2s-bozo-procedural-projection-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-procedural-projection-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-procedural-projection COMMAND vp2s-bozo-procedural-projection-check)
add_test(NAME vp2s-bozo-particle-materials COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_bozo_particle_materials.py")
add_executable(vp2s-bozo-haze-check "${VP2S_ROOT}/tests/bozo_haze_main.cpp")
target_link_libraries(vp2s-bozo-haze-check PRIVATE vp2s_bozo_kernel bozo_render)
if(MINGW)
  target_link_options(vp2s-bozo-haze-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-haze COMMAND vp2s-bozo-haze-check)
add_executable(vp2s-bozo-scene-effects-check "${VP2S_ROOT}/tests/bozo_scene_effects_main.cpp")
target_link_libraries(vp2s-bozo-scene-effects-check PRIVATE vp2s_bozo_kernel bozo_render)
if(MINGW)
  target_link_options(vp2s-bozo-scene-effects-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-scene-effects COMMAND vp2s-bozo-scene-effects-check)
add_executable(vp2s-bozo-particle-draws-check "${VP2S_ROOT}/tests/bozo_particle_draws_main.cpp")
target_link_libraries(vp2s-bozo-particle-draws-check PRIVATE vp2s_bozo_kernel bozo_render)
if(MINGW)
  target_link_options(vp2s-bozo-particle-draws-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-particle-draws COMMAND vp2s-bozo-particle-draws-check "${CMAKE_CURRENT_BINARY_DIR}/particle-draw-fixture")
if(VP2S_BOZO_GPU_TESTS)
  target_compile_definitions(vp2s-bozo-particle-draws-check PRIVATE VP2S_PARTICLE_GPU=1)
  target_link_libraries(vp2s-bozo-particle-draws-check PRIVATE SDL3::SDL3-static)
  add_test(NAME vp2s-bozo-particle-draws-gpu COMMAND vp2s-bozo-particle-draws-check "${CMAKE_CURRENT_BINARY_DIR}/particle-draw-gpu-fixture" --gpu)
endif()
# Mode-4 ribbons against an oracle that executes VU1 image 7 (read from mod001.elf at test time).
add_executable(vp2s-bozo-particle-ribbons-check "${VP2S_ROOT}/tests/bozo_particle_ribbons_main.cpp")
target_link_libraries(vp2s-bozo-particle-ribbons-check PRIVATE vp2s_bozo_kernel bozo_render)
if(MINGW)
  target_link_options(vp2s-bozo-particle-ribbons-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-particle-ribbons COMMAND vp2s-bozo-particle-ribbons-check "${CMAKE_CURRENT_BINARY_DIR}/particle-ribbon-fixture" "${VP2S_BOZO_DATA}/images/mod001.elf")
set(PARTICLE_DRAW_REF "${CMAKE_CURRENT_BINARY_DIR}/particle-draw-reference")
foreach(VARIANT original adapted)
  set(PARTICLE_DRAW_DIR "${PARTICLE_DRAW_REF}/${VARIANT}")
  add_custom_command(OUTPUT "${PARTICLE_DRAW_DIR}/pdraw_${VARIANT}_000.cpp" "${PARTICLE_DRAW_DIR}/pdraw_${VARIANT}_table.cpp" "${PARTICLE_DRAW_DIR}/pdraw_${VARIANT}_functions.h"
    COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_particle_draw_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${PARTICLE_DRAW_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
    COMMAND $<TARGET_FILE:bozo-recomp> "${PARTICLE_DRAW_DIR}/fixture.elf" "${PARTICLE_DRAW_DIR}" --prefix pdraw_${VARIANT} --symbol-prefix pdraw_${VARIANT}_ --files 1 --externals "${PARTICLE_DRAW_DIR}/externals.txt" --patches "${PARTICLE_DRAW_DIR}/patches.txt" --no-comments
    DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_particle_draw_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf")
  target_sources(vp2s-bozo-particle-draws-check PRIVATE "${PARTICLE_DRAW_DIR}/pdraw_${VARIANT}_000.cpp" "${PARTICLE_DRAW_DIR}/pdraw_${VARIANT}_table.cpp")
  target_include_directories(vp2s-bozo-particle-draws-check PRIVATE "${PARTICLE_DRAW_DIR}")
endforeach()
target_sources(vp2s_bozo_kernel PRIVATE native_ui_windows.cpp)
target_sources(vp2s_bozo_kernel PRIVATE native_load_progress.cpp)
add_executable(vp2s-bozo-load-progress-check "${VP2S_ROOT}/tests/bozo_load_progress_main.cpp")
target_link_libraries(vp2s-bozo-load-progress-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-load-progress-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-load-progress COMMAND vp2s-bozo-load-progress-check)
add_executable(vp2s-bozo-asset-pack-check "${VP2S_ROOT}/tests/bozo_asset_pack_main.cpp")
target_link_libraries(vp2s-bozo-asset-pack-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-asset-pack-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-asset-pack COMMAND vp2s-bozo-asset-pack-check)
add_test(NAME vp2s-asset-pack-tool COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_asset_pack.py")
add_test(NAME vp2s-battle-modules-tool COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_battle_modules.py")
add_executable(vp2s-bozo-models-check "${VP2S_ROOT}/tests/bozo_models_main.cpp")
target_link_libraries(vp2s-bozo-models-check PRIVATE vp2s_bozo_kernel bozo_render)
if(MINGW)
  target_link_options(vp2s-bozo-models-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-native-models COMMAND vp2s-bozo-models-check "${CMAKE_CURRENT_BINARY_DIR}/model-fixture")
add_executable(vp2s-bozo-frame-filter-check "${VP2S_ROOT}/tests/bozo_frame_filter_main.cpp")
target_link_libraries(vp2s-bozo-frame-filter-check PRIVATE vp2s_bozo_kernel bozo_render)
if(MINGW)
  target_link_options(vp2s-bozo-frame-filter-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-frame-filter COMMAND vp2s-bozo-frame-filter-check)
add_executable(vp2s-bozo-frame-copy-check "${VP2S_ROOT}/tests/bozo_frame_copy_main.cpp")
target_link_libraries(vp2s-bozo-frame-copy-check PRIVATE vp2s_bozo_kernel bozo_render)
if(MINGW)
  target_link_options(vp2s-bozo-frame-copy-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-frame-copy COMMAND vp2s-bozo-frame-copy-check)
add_test(NAME vp2s-bozo-semantic-meshes COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_bozo_meshes.py")
set(GLYPH_FIXTURE "${CMAKE_CURRENT_BINARY_DIR}/glyphs-fixture")
add_custom_command(OUTPUT "${GLYPH_FIXTURE}/manifest.txt"
  COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_bozo_glyphs.py" --emit "${GLYPH_FIXTURE}"
  DEPENDS "${VP2S_ROOT}/tests/test_bozo_glyphs.py" "${VP2S_ROOT}/tools/vp2_glyphs.py")
add_custom_target(vp2s-bozo-glyph-fixture DEPENDS "${GLYPH_FIXTURE}/manifest.txt")
add_executable(vp2s-bozo-glyph-check "${VP2S_ROOT}/tests/bozo_glyphs_main.cpp")
add_dependencies(vp2s-bozo-glyph-check vp2s-bozo-glyph-fixture)
target_link_libraries(vp2s-bozo-glyph-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-glyph-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-glyph-assets COMMAND vp2s-bozo-glyph-check "${GLYPH_FIXTURE}")
if(VP2S_BOZO_GPU_TESTS AND NOT TARGET SDL3::SDL3-static)
  find_package(SDL3 CONFIG REQUIRED)
endif()
if(VP2S_BOZO_GPU_TESTS)
  add_executable(vp2s-bozo-texture-alpha-gpu "${VP2S_ROOT}/tests/bozo_texture_alpha_gpu_main.cpp")
  target_link_libraries(vp2s-bozo-texture-alpha-gpu PRIVATE vp2s_bozo_kernel bozo_render SDL3::SDL3-static)
  if(MINGW)
    target_link_options(vp2s-bozo-texture-alpha-gpu PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-texture-alpha-gpu COMMAND vp2s-bozo-texture-alpha-gpu)
  set_tests_properties(vp2s-bozo-texture-alpha-gpu PROPERTIES LABELS "gpu")
  add_executable(vp2s-bozo-frame-copy-gpu "${VP2S_ROOT}/tests/bozo_frame_copy_gpu_main.cpp")
  target_link_libraries(vp2s-bozo-frame-copy-gpu PRIVATE vp2s_bozo_kernel bozo_render SDL3::SDL3-static)
  if(MINGW)
    target_link_options(vp2s-bozo-frame-copy-gpu PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-frame-copy-gpu COMMAND vp2s-bozo-frame-copy-gpu)
  add_executable(vp2s-bozo-image-processing-gpu "${VP2S_BOZO_ENGINE_ROOT}/tests/render/image_processing_gpu_tests.cpp")
  target_link_libraries(vp2s-bozo-image-processing-gpu PRIVATE bozo_render SDL3::SDL3-static)
  if(MINGW)
    target_link_options(vp2s-bozo-image-processing-gpu PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-image-processing-gpu COMMAND vp2s-bozo-image-processing-gpu)
  set_tests_properties(vp2s-bozo-image-processing-gpu PROPERTIES LABELS "gpu")
  add_executable(vp2s-bozo-render-targets-gpu "${VP2S_BOZO_ENGINE_ROOT}/tests/render/render_targets_tests.cpp")
  target_link_libraries(vp2s-bozo-render-targets-gpu PRIVATE bozo_render SDL3::SDL3-static)
  if(MINGW)
    target_link_options(vp2s-bozo-render-targets-gpu PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-render-targets-gpu COMMAND vp2s-bozo-render-targets-gpu)
  set_tests_properties(vp2s-bozo-render-targets-gpu PROPERTIES LABELS "gpu")
  set_tests_properties(vp2s-bozo-frame-copy-gpu PROPERTIES LABELS "gpu")
endif()
if(MSVC)
  set_source_files_properties(native_trig.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict")
  set_source_files_properties(native_frustum.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict")
else()
  set_source_files_properties(native_trig.cpp PROPERTIES COMPILE_OPTIONS "-ffp-contract=off")
  set_source_files_properties(native_frustum.cpp PROPERTIES COMPILE_OPTIONS "-msse4.1;-ffp-contract=off")
endif()
add_executable(vp2s-bozo-assets-check "${VP2S_ROOT}/tests/bozo_assets_main.cpp")
target_link_libraries(vp2s-bozo-assets-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-assets-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-asset-provenance COMMAND vp2s-bozo-assets-check)
if(MSVC)
  set_source_files_properties(native_bootstrap.cpp native_math.cpp native_object_math.cpp PROPERTIES COMPILE_OPTIONS "")
  set_source_files_properties(native_math.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict")
else()
  set_source_files_properties(native_bootstrap.cpp native_math.cpp native_object_math.cpp PROPERTIES COMPILE_OPTIONS "-msse4.1")
  set_source_files_properties(native_math.cpp PROPERTIES COMPILE_OPTIONS "-msse4.1;-frounding-math;-ffp-contract=off")
endif()
add_executable(vp2s-bozo-replies-check "${VP2S_ROOT}/tests/bozo_replies_main.cpp")
target_link_libraries(vp2s-bozo-replies-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-replies-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-command-replies COMMAND vp2s-bozo-replies-check)
add_executable(vp2s-bozo-screen-zoom-check "${VP2S_ROOT}/tests/bozo_screen_zoom_main.cpp")
target_link_libraries(vp2s-bozo-screen-zoom-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-screen-zoom-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-screen-zoom COMMAND vp2s-bozo-screen-zoom-check)
add_executable(vp2s-bozo-flare-check "${VP2S_ROOT}/tests/bozo_flare_main.cpp")
target_link_libraries(vp2s-bozo-flare-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-flare-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-flare COMMAND vp2s-bozo-flare-check)
add_executable(vp2s-bozo-occlusion-check "${VP2S_ROOT}/tests/bozo_occlusion_main.cpp")
target_link_libraries(vp2s-bozo-occlusion-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-occlusion-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-occlusion COMMAND vp2s-bozo-occlusion-check)
add_executable(vp2s-bozo-ui-anchor-check "${VP2S_ROOT}/tests/bozo_ui_anchor_main.cpp")
target_link_libraries(vp2s-bozo-ui-anchor-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-ui-anchor-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-ui-anchor COMMAND vp2s-bozo-ui-anchor-check)
add_executable(vp2s-bozo-depth-blur-check "${VP2S_ROOT}/tests/bozo_depth_blur_main.cpp")
target_link_libraries(vp2s-bozo-depth-blur-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-depth-blur-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-depth-blur COMMAND vp2s-bozo-depth-blur-check)
add_executable(vp2s-bozo-depth-probe-check "${VP2S_ROOT}/tests/bozo_depth_probe_main.cpp")
target_link_libraries(vp2s-bozo-depth-probe-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-depth-probe-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-depth-probe COMMAND vp2s-bozo-depth-probe-check)
add_executable(vp2s-bozo-capture-fade-check "${VP2S_ROOT}/tests/bozo_capture_fade_main.cpp")
target_link_libraries(vp2s-bozo-capture-fade-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-capture-fade-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-capture-fade COMMAND vp2s-bozo-capture-fade-check)
add_executable(vp2s-bozo-spr-writer-check "${VP2S_ROOT}/tests/bozo_spr_writer_main.cpp")
target_link_libraries(vp2s-bozo-spr-writer-check PRIVATE vp2s_bozo_kernel bozo_render)
if(MINGW)
  target_link_options(vp2s-bozo-spr-writer-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-spr-writer COMMAND vp2s-bozo-spr-writer-check)
add_executable(vp2s-bozo-bootstrap-check "${VP2S_ROOT}/tests/bozo_bootstrap_main.cpp")
target_link_libraries(vp2s-bozo-bootstrap-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-bootstrap-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-bootstrap-key COMMAND vp2s-bozo-bootstrap-check
  "${VP2S_BOZO_DATA}/images/bootstrap.bin" "${VP2S_BOZO_DATA}/../native_bootstrap/live.bin")
add_executable(vp2s-bozo-random-check "${VP2S_ROOT}/tests/bozo_random_main.cpp")
target_link_libraries(vp2s-bozo-random-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-random-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-procedural-random COMMAND vp2s-bozo-random-check)
add_executable(vp2s-bozo-cheats-check "${VP2S_ROOT}/tests/bozo_cheats_main.cpp")
target_link_libraries(vp2s-bozo-cheats-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-cheats-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-cheats COMMAND vp2s-bozo-cheats-check)
add_executable(vp2s-bozo-code-check-check "${VP2S_ROOT}/tests/bozo_code_check_main.cpp")
target_link_libraries(vp2s-bozo-code-check-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-code-check-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-code-check COMMAND vp2s-bozo-code-check-check)
add_executable(vp2s-bozo-camp-cheats-check "${VP2S_ROOT}/tests/bozo_camp_cheats_main.cpp")
target_link_libraries(vp2s-bozo-camp-cheats-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-camp-cheats-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-camp-cheats COMMAND vp2s-bozo-camp-cheats-check)
target_link_libraries(vp2s_bozo_kernel PUBLIC bozo_port)
target_include_directories(vp2s_bozo_kernel PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
add_executable(vp2s-bozo-sticks-check "${VP2S_ROOT}/tests/bozo_sticks_main.cpp")
target_link_libraries(vp2s-bozo-sticks-check PRIVATE vp2s_bozo_kernel)
add_test(NAME vp2s-bozo-sticks COMMAND vp2s-bozo-sticks-check)
add_executable(vp2s-bozo-kernel-check "${VP2S_ROOT}/tests/bozo_kernel_main.cpp")
target_link_libraries(vp2s-bozo-kernel-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-kernel-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-kernel COMMAND vp2s-bozo-kernel-check)
add_executable(vp2s-bozo-timer-clock-check "${VP2S_ROOT}/tests/bozo_timer_clock.cpp")
target_link_libraries(vp2s-bozo-timer-clock-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-timer-clock-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-timer-clock COMMAND vp2s-bozo-timer-clock-check)
add_executable(vp2s-bozo-settings-check "${VP2S_ROOT}/tests/bozo_settings_main.cpp")
target_link_libraries(vp2s-bozo-settings-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-settings-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-settings COMMAND vp2s-bozo-settings-check)
# The texture pack converter (--convert-textures): hashes, zip, DDS and PNG against known values and each other.
add_executable(vp2s-bozo-texture-pack-check "${VP2S_ROOT}/tests/bozo_texture_pack_main.cpp")
target_link_libraries(vp2s-bozo-texture-pack-check PRIVATE vp2s_bozo_kernel bozo_render)
if(MINGW)
  target_link_options(vp2s-bozo-texture-pack-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-texture-pack COMMAND vp2s-bozo-texture-pack-check)
add_executable(vp2s-bozo-language-parts-check "${VP2S_ROOT}/tests/bozo_language_parts_main.cpp")
target_link_libraries(vp2s-bozo-language-parts-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-language-parts-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-language-parts COMMAND vp2s-bozo-language-parts-check)
add_executable(vp2s-bozo-seed-check "${VP2S_ROOT}/tests/bozo_seed_main.cpp")
target_link_libraries(vp2s-bozo-seed-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-seed-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-seed COMMAND vp2s-bozo-seed-check)
add_executable(vp2s-bozo-modules-check "${VP2S_ROOT}/tests/bozo_modules_main.cpp")
target_link_libraries(vp2s-bozo-modules-check PRIVATE vp2s_bozo_kernel)
if(MINGW)
  target_link_options(vp2s-bozo-modules-check PRIVATE -static)
endif()
add_test(NAME vp2s-bozo-modules COMMAND vp2s-bozo-modules-check)
if(VP2S_BOZO_CODE)
  set(FIELD_FILL "${CMAKE_CURRENT_BINARY_DIR}/field-fill-reference")
  add_custom_command(OUTPUT "${FIELD_FILL}/field_fill_000.cpp" "${FIELD_FILL}/field_fill_table.cpp" "${FIELD_FILL}/field_fill_functions.h"
    COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_field_fill_fixture.py" "${VP2S_BOZO_DATA}/images/mod003.elf" "${FIELD_FILL}" --build "${VP2S_BOZO_DATA}/.."
    COMMAND $<TARGET_FILE:bozo-recomp> "${FIELD_FILL}/fixture.elf" "${FIELD_FILL}" --prefix field_fill --symbol-prefix field_fill_
      --files 1 --externals "${FIELD_FILL}/externals.txt" --patches "${FIELD_FILL}/patches.txt" --no-comments
    DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_field_fill_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod003.elf")
  add_executable(vp2s-bozo-field-fill-check "${VP2S_ROOT}/tests/bozo_field_fill_main.cpp" "${FIELD_FILL}/field_fill_000.cpp" "${FIELD_FILL}/field_fill_table.cpp")
  target_include_directories(vp2s-bozo-field-fill-check PRIVATE "${FIELD_FILL}")
  target_link_libraries(vp2s-bozo-field-fill-check PRIVATE bozo_runtime_core)
  if(MINGW)
    target_link_options(vp2s-bozo-field-fill-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-field-fill COMMAND vp2s-bozo-field-fill-check)
  set(RECORD_INIT "${CMAKE_CURRENT_BINARY_DIR}/record-init-reference")
  add_custom_command(OUTPUT "${RECORD_INIT}/record_init_000.cpp" "${RECORD_INIT}/record_init_table.cpp" "${RECORD_INIT}/record_init_functions.h"
    COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_record_init_fixture.py" "${VP2S_BOZO_DATA}/images/mod003.elf" "${RECORD_INIT}" --build "${VP2S_BOZO_DATA}/.."
    COMMAND $<TARGET_FILE:bozo-recomp> "${RECORD_INIT}/fixture.elf" "${RECORD_INIT}" --prefix record_init --symbol-prefix record_init_
      --files 1 --externals "${RECORD_INIT}/externals.txt" --patches "${RECORD_INIT}/patches.txt" --no-comments
    DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_record_init_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod003.elf")
  add_executable(vp2s-bozo-record-init-check "${VP2S_ROOT}/tests/bozo_record_init_main.cpp" "${RECORD_INIT}/record_init_000.cpp" "${RECORD_INIT}/record_init_table.cpp")
  target_include_directories(vp2s-bozo-record-init-check PRIVATE "${RECORD_INIT}")
  target_link_libraries(vp2s-bozo-record-init-check PRIVATE bozo_runtime_core)
  if(MINGW)
    target_link_options(vp2s-bozo-record-init-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-record-init COMMAND vp2s-bozo-record-init-check)
  set(WINDOW_REF "${CMAKE_CURRENT_BINARY_DIR}/window-reference")
  foreach(VARIANT original adapted)
    set(WINDOW_DIR "${WINDOW_REF}/${VARIANT}")
    add_custom_command(OUTPUT "${WINDOW_DIR}/window_${VARIANT}_000.cpp" "${WINDOW_DIR}/window_${VARIANT}_table.cpp" "${WINDOW_DIR}/window_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_window_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${WINDOW_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
      COMMAND $<TARGET_FILE:bozo-recomp> "${WINDOW_DIR}/fixture.elf" "${WINDOW_DIR}" --prefix window_${VARIANT} --symbol-prefix window_${VARIANT}_
        --files 1 --externals "${WINDOW_DIR}/externals.txt" --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_window_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf")
    list(APPEND WINDOW_SOURCES "${WINDOW_DIR}/window_${VARIANT}_000.cpp" "${WINDOW_DIR}/window_${VARIANT}_table.cpp")
  endforeach()
  add_executable(vp2s-bozo-window-check "${VP2S_ROOT}/tests/bozo_window_main.cpp" ${WINDOW_SOURCES})
  target_include_directories(vp2s-bozo-window-check PRIVATE "${WINDOW_REF}/original" "${WINDOW_REF}/adapted")
  target_link_libraries(vp2s-bozo-window-check PRIVATE vp2s_bozo_kernel bozo_render)
  if(MINGW)
    target_link_options(vp2s-bozo-window-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-native-window COMMAND vp2s-bozo-window-check "${WINDOW_REF}/adapted")
  target_sources(vp2s_bozo_kernel PRIVATE native_music.cpp "${VP2S_BOZO_DATA}/../native_music/codec.cpp")
  target_include_directories(vp2s_bozo_kernel PRIVATE "${VP2S_ROOT}/port")
  add_executable(vp2s-bozo-music-check "${VP2S_ROOT}/tests/bozo_music_main.cpp")
  target_link_libraries(vp2s-bozo-music-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-music-check PRIVATE -static)
  endif()
  # Optional private live coefficient/history recording, never a shipped asset.
  if(EXISTS "${VP2S_BOZO_DATA}/../native_music/final_live.bin")
    add_test(NAME vp2s-bozo-native-music COMMAND vp2s-bozo-music-check
      "${VP2S_BOZO_DATA}/../native_music/tables.bin" "${VP2S_BOZO_DATA}/../native_music/final_live.bin")
  endif()
  if(MSVC)
    set_source_files_properties(native_music.cpp "${VP2S_BOZO_DATA}/../native_music/codec.cpp" PROPERTIES COMPILE_OPTIONS "/fp:strict")
  else()
    set_source_files_properties(native_music.cpp "${VP2S_BOZO_DATA}/../native_music/codec.cpp" PROPERTIES COMPILE_OPTIONS "-msse4.1;-ffp-contract=off")
  endif()
  set(DISPLAY_REF "${CMAKE_CURRENT_BINARY_DIR}/display-reference")
  foreach(VARIANT original adapted)
    set(DISPLAY_DIR "${DISPLAY_REF}/${VARIANT}")
    set(DISPLAY_PATCH_ARGS)
    if(VARIANT STREQUAL "adapted")
      set(DISPLAY_PATCH_ARGS --patches "${DISPLAY_DIR}/patches.txt")
    endif()
    add_custom_command(OUTPUT "${DISPLAY_DIR}/display_${VARIANT}_000.cpp" "${DISPLAY_DIR}/display_${VARIANT}_table.cpp" "${DISPLAY_DIR}/display_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_display_fixture.py" "${VP2S_BOZO_DATA}/images/main.elf" "${DISPLAY_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
      COMMAND $<TARGET_FILE:bozo-recomp> "${DISPLAY_DIR}/fixture.elf" "${DISPLAY_DIR}" --prefix display_${VARIANT} --symbol-prefix display_${VARIANT}_
        --files 1 --externals "${DISPLAY_DIR}/externals.txt" ${DISPLAY_PATCH_ARGS} --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_display_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/main.elf")
    list(APPEND DISPLAY_SOURCES "${DISPLAY_DIR}/display_${VARIANT}_000.cpp" "${DISPLAY_DIR}/display_${VARIANT}_table.cpp")
  endforeach()
  add_executable(vp2s-bozo-display-check "${VP2S_ROOT}/tests/bozo_display_main.cpp" ${DISPLAY_SOURCES})
  target_include_directories(vp2s-bozo-display-check PRIVATE "${DISPLAY_REF}/original" "${DISPLAY_REF}/adapted")
  target_link_libraries(vp2s-bozo-display-check PRIVATE bozo_port)
  if(MINGW)
    target_link_options(vp2s-bozo-display-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-display-selection COMMAND vp2s-bozo-display-check)
  set(MENU_CLEAR_REF "${CMAKE_CURRENT_BINARY_DIR}/menu-clear-reference")
  foreach(VARIANT original adapted)
    set(MENU_CLEAR_DIR "${MENU_CLEAR_REF}/${VARIANT}")
    set(MENU_CLEAR_PATCH_ARGS)
    if(VARIANT STREQUAL "adapted")
      set(MENU_CLEAR_PATCH_ARGS --patches "${MENU_CLEAR_DIR}/patches.txt")
    endif()
    add_custom_command(OUTPUT "${MENU_CLEAR_DIR}/menu_clear_${VARIANT}_000.cpp" "${MENU_CLEAR_DIR}/menu_clear_${VARIANT}_table.cpp" "${MENU_CLEAR_DIR}/menu_clear_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_menu_clear_fixture.py" "${VP2S_BOZO_DATA}/images/mod002.elf" "${MENU_CLEAR_DIR}" --build "${VP2S_BOZO_DATA}/.."
      COMMAND $<TARGET_FILE:bozo-recomp> "${MENU_CLEAR_DIR}/fixture.elf" "${MENU_CLEAR_DIR}" --prefix menu_clear_${VARIANT} --symbol-prefix menu_clear_${VARIANT}_
        --files 1 --externals "${MENU_CLEAR_DIR}/externals.txt" ${MENU_CLEAR_PATCH_ARGS} --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_menu_clear_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod002.elf")
    list(APPEND MENU_CLEAR_SOURCES "${MENU_CLEAR_DIR}/menu_clear_${VARIANT}_000.cpp" "${MENU_CLEAR_DIR}/menu_clear_${VARIANT}_table.cpp")
  endforeach()
  add_executable(vp2s-bozo-menu-clear-check "${VP2S_ROOT}/tests/bozo_menu_clear_main.cpp" ${MENU_CLEAR_SOURCES})
  target_include_directories(vp2s-bozo-menu-clear-check PRIVATE "${MENU_CLEAR_REF}/original" "${MENU_CLEAR_REF}/adapted")
  target_link_libraries(vp2s-bozo-menu-clear-check PRIVATE bozo_runtime_core)
  if(MINGW)
    target_link_options(vp2s-bozo-menu-clear-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-menu-clear COMMAND vp2s-bozo-menu-clear-check)
  set(TEXTURE_REF "${CMAKE_CURRENT_BINARY_DIR}/texture-reference")
  set(UI_TEXT_REF "${CMAKE_CURRENT_BINARY_DIR}/ui-text-reference")
  set(BUTTON_REF "${CMAKE_CURRENT_BINARY_DIR}/button-reference")
  set(MEDIA_BUFFER_REF "${CMAKE_CURRENT_BINARY_DIR}/media-buffer-reference")
  foreach(VARIANT original adapted)
    set(MEDIA_BUFFER_DIR "${MEDIA_BUFFER_REF}/${VARIANT}")
    add_custom_command(OUTPUT "${MEDIA_BUFFER_DIR}/media_buffer_${VARIANT}_000.cpp" "${MEDIA_BUFFER_DIR}/media_buffer_${VARIANT}_table.cpp" "${MEDIA_BUFFER_DIR}/media_buffer_${VARIANT}_functions.h" "${MEDIA_BUFFER_DIR}/streams.bin" "${MEDIA_BUFFER_DIR}/pes.bin"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_media_buffer_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${MEDIA_BUFFER_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
      COMMAND $<TARGET_FILE:bozo-recomp> "${MEDIA_BUFFER_DIR}/fixture.elf" "${MEDIA_BUFFER_DIR}" --prefix media_buffer_${VARIANT} --symbol-prefix media_buffer_${VARIANT}_
        --files 1 --externals "${MEDIA_BUFFER_DIR}/externals.txt" --patches "${MEDIA_BUFFER_DIR}/patches.txt" --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_media_buffer_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf")
    list(APPEND MEDIA_BUFFER_SOURCES "${MEDIA_BUFFER_DIR}/media_buffer_${VARIANT}_000.cpp" "${MEDIA_BUFFER_DIR}/media_buffer_${VARIANT}_table.cpp")
  endforeach()
  add_executable(vp2s-bozo-media-buffer-check "${VP2S_ROOT}/tests/bozo_media_buffer_main.cpp" ${MEDIA_BUFFER_SOURCES})
  target_include_directories(vp2s-bozo-media-buffer-check PRIVATE "${MEDIA_BUFFER_REF}/original" "${MEDIA_BUFFER_REF}/adapted")
  target_link_libraries(vp2s-bozo-media-buffer-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-media-buffer-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-media-buffer COMMAND vp2s-bozo-media-buffer-check "${MEDIA_BUFFER_REF}/adapted/streams.bin")
  foreach(VARIANT original adapted)
    set(BUTTON_DIR "${BUTTON_REF}/${VARIANT}")
    add_custom_command(OUTPUT "${BUTTON_DIR}/button_${VARIANT}_000.cpp" "${BUTTON_DIR}/button_${VARIANT}_table.cpp" "${BUTTON_DIR}/button_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_button_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${BUTTON_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
      COMMAND $<TARGET_FILE:bozo-recomp> "${BUTTON_DIR}/fixture.elf" "${BUTTON_DIR}" --prefix button_${VARIANT} --symbol-prefix button_${VARIANT}_
        --files 1 --externals "${BUTTON_DIR}/externals.txt" --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_button_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf")
    list(APPEND BUTTON_SOURCES "${BUTTON_DIR}/button_${VARIANT}_000.cpp" "${BUTTON_DIR}/button_${VARIANT}_table.cpp")
  endforeach()
  add_executable(vp2s-bozo-button-check "${VP2S_ROOT}/tests/bozo_button_main.cpp" ${BUTTON_SOURCES})
  target_include_directories(vp2s-bozo-button-check PRIVATE "${BUTTON_REF}/original" "${BUTTON_REF}/adapted")
  target_link_libraries(vp2s-bozo-button-check PRIVATE vp2s_bozo_kernel bozo_render)
  if(MINGW)
    target_link_options(vp2s-bozo-button-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-button-sheet COMMAND vp2s-bozo-button-check "${BUTTON_REF}/adapted/assets")
  foreach(VARIANT original adapted)
    set(UI_TEXT_DIR "${UI_TEXT_REF}/${VARIANT}")
    add_custom_command(OUTPUT "${UI_TEXT_DIR}/ui_text_${VARIANT}_000.cpp" "${UI_TEXT_DIR}/ui_text_${VARIANT}_table.cpp" "${UI_TEXT_DIR}/ui_text_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_ui_text_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${UI_TEXT_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
      COMMAND $<TARGET_FILE:bozo-recomp> "${UI_TEXT_DIR}/fixture.elf" "${UI_TEXT_DIR}" --prefix ui_text_${VARIANT} --symbol-prefix ui_text_${VARIANT}_
        --files 1 --externals "${UI_TEXT_DIR}/externals.txt" --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_ui_text_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf")
    list(APPEND UI_TEXT_SOURCES "${UI_TEXT_DIR}/ui_text_${VARIANT}_000.cpp" "${UI_TEXT_DIR}/ui_text_${VARIANT}_table.cpp")
    set(UI_GLYPH_DIR "${UI_TEXT_REF}/glyph_${VARIANT}")
    add_custom_command(OUTPUT "${UI_GLYPH_DIR}/ui_glyph_${VARIANT}_000.cpp" "${UI_GLYPH_DIR}/ui_glyph_${VARIANT}_table.cpp" "${UI_GLYPH_DIR}/ui_glyph_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_ui_text_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${UI_GLYPH_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT} --glyph
      COMMAND $<TARGET_FILE:bozo-recomp> "${UI_GLYPH_DIR}/fixture.elf" "${UI_GLYPH_DIR}" --prefix ui_glyph_${VARIANT} --symbol-prefix ui_glyph_${VARIANT}_
        --files 1 --externals "${UI_GLYPH_DIR}/externals.txt" --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_ui_text_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf")
    list(APPEND UI_TEXT_SOURCES "${UI_GLYPH_DIR}/ui_glyph_${VARIANT}_000.cpp" "${UI_GLYPH_DIR}/ui_glyph_${VARIANT}_table.cpp")
    set(UI_LAYER_DIR "${UI_TEXT_REF}/layer_${VARIANT}")
    add_custom_command(OUTPUT "${UI_LAYER_DIR}/ui_layer_${VARIANT}_000.cpp" "${UI_LAYER_DIR}/ui_layer_${VARIANT}_table.cpp" "${UI_LAYER_DIR}/ui_layer_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_ui_text_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${UI_LAYER_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT} --layer
      COMMAND $<TARGET_FILE:bozo-recomp> "${UI_LAYER_DIR}/fixture.elf" "${UI_LAYER_DIR}" --prefix ui_layer_${VARIANT} --symbol-prefix ui_layer_${VARIANT}_
        --files 1 --externals "${UI_LAYER_DIR}/externals.txt" --patches "${UI_LAYER_DIR}/patches.txt" --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_ui_text_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf")
    list(APPEND UI_TEXT_SOURCES "${UI_LAYER_DIR}/ui_layer_${VARIANT}_000.cpp" "${UI_LAYER_DIR}/ui_layer_${VARIANT}_table.cpp")
  endforeach()
  add_executable(vp2s-bozo-ui-text-check "${VP2S_ROOT}/tests/bozo_ui_text_main.cpp" ${UI_TEXT_SOURCES})
  add_dependencies(vp2s-bozo-ui-text-check vp2s-bozo-glyph-fixture)
  target_include_directories(vp2s-bozo-ui-text-check PRIVATE "${UI_TEXT_REF}/original" "${UI_TEXT_REF}/adapted" "${UI_TEXT_REF}/glyph_original" "${UI_TEXT_REF}/glyph_adapted" "${UI_TEXT_REF}/layer_original" "${UI_TEXT_REF}/layer_adapted")
  target_link_libraries(vp2s-bozo-ui-text-check PRIVATE vp2s_bozo_kernel bozo_render)
  if(MINGW)
    target_link_options(vp2s-bozo-ui-text-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-ui-text-capture COMMAND vp2s-bozo-ui-text-check "${GLYPH_FIXTURE}")
  set(TRIG_REF "${CMAKE_CURRENT_BINARY_DIR}/trig-reference")
  foreach(VARIANT original adapted)
    set(TRIG_DIR "${TRIG_REF}/${VARIANT}")
    add_custom_command(OUTPUT "${TRIG_DIR}/trig_${VARIANT}_000.cpp" "${TRIG_DIR}/trig_${VARIANT}_table.cpp" "${TRIG_DIR}/trig_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_trig_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${TRIG_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
      COMMAND $<TARGET_FILE:bozo-recomp> "${TRIG_DIR}/fixture.elf" "${TRIG_DIR}" --prefix trig_${VARIANT} --symbol-prefix trig_${VARIANT}_
        --files 1 --externals "${TRIG_DIR}/externals.txt" --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_trig_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf")
    list(APPEND TRIG_SOURCES "${TRIG_DIR}/trig_${VARIANT}_000.cpp" "${TRIG_DIR}/trig_${VARIANT}_table.cpp")
  endforeach()
  add_executable(vp2s-bozo-trig-check "${VP2S_ROOT}/tests/bozo_trig_main.cpp" ${TRIG_SOURCES})
  target_include_directories(vp2s-bozo-trig-check PRIVATE "${TRIG_REF}/original" "${TRIG_REF}/adapted")
  target_link_libraries(vp2s-bozo-trig-check PRIVATE vp2s_bozo_kernel)
  target_compile_options(vp2s-bozo-trig-check PRIVATE -ffp-contract=off)
  if(MINGW)
    target_link_options(vp2s-bozo-trig-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-sine-cosine COMMAND vp2s-bozo-trig-check)
  set(PARTICLES_REF "${CMAKE_CURRENT_BINARY_DIR}/particles-reference")
  foreach(VARIANT original adapted)
    set(PARTICLES_DIR "${PARTICLES_REF}/${VARIANT}")
    add_custom_command(OUTPUT "${PARTICLES_DIR}/particles_${VARIANT}_000.cpp" "${PARTICLES_DIR}/particles_${VARIANT}_table.cpp" "${PARTICLES_DIR}/particles_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_particles_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${PARTICLES_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
      COMMAND $<TARGET_FILE:bozo-recomp> "${PARTICLES_DIR}/fixture.elf" "${PARTICLES_DIR}" --prefix particles_${VARIANT} --symbol-prefix particles_${VARIANT}_
        --files 1 --externals "${PARTICLES_DIR}/externals.txt" --patches "${PARTICLES_DIR}/patches.txt" --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_particles_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf")
    list(APPEND PARTICLES_SOURCES "${PARTICLES_DIR}/particles_${VARIANT}_000.cpp" "${PARTICLES_DIR}/particles_${VARIANT}_table.cpp")
  endforeach()
  add_executable(vp2s-bozo-particles-check "${VP2S_ROOT}/tests/bozo_particles_main.cpp" ${PARTICLES_SOURCES})
  target_include_directories(vp2s-bozo-particles-check PRIVATE "${PARTICLES_REF}/original" "${PARTICLES_REF}/adapted")
  target_link_libraries(vp2s-bozo-particles-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-particles-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-particle-publications COMMAND vp2s-bozo-particles-check)
  set(PARTICLE_MOTION_REF "${CMAKE_CURRENT_BINARY_DIR}/particle-motion-reference")
  foreach(VARIANT original adapted)
    set(PARTICLE_MOTION_DIR "${PARTICLE_MOTION_REF}/${VARIANT}")
    add_custom_command(OUTPUT "${PARTICLE_MOTION_DIR}/particle_motion_${VARIANT}_000.cpp" "${PARTICLE_MOTION_DIR}/particle_motion_${VARIANT}_table.cpp" "${PARTICLE_MOTION_DIR}/particle_motion_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_particle_motion_fixture.py" "${VP2S_BOZO_DATA}/images/mod003.elf" "${PARTICLE_MOTION_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
      COMMAND $<TARGET_FILE:bozo-recomp> "${PARTICLE_MOTION_DIR}/fixture.elf" "${PARTICLE_MOTION_DIR}" --prefix particle_motion_${VARIANT} --symbol-prefix particle_motion_${VARIANT}_
        --files 1 --externals "${PARTICLE_MOTION_DIR}/externals.txt" --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_particle_motion_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod003.elf")
    list(APPEND PARTICLE_MOTION_SOURCES "${PARTICLE_MOTION_DIR}/particle_motion_${VARIANT}_000.cpp" "${PARTICLE_MOTION_DIR}/particle_motion_${VARIANT}_table.cpp")
  endforeach()
  add_executable(vp2s-bozo-particle-motion-check "${VP2S_ROOT}/tests/bozo_particle_motion_main.cpp" ${PARTICLE_MOTION_SOURCES})
  target_include_directories(vp2s-bozo-particle-motion-check PRIVATE "${PARTICLE_MOTION_REF}/original" "${PARTICLE_MOTION_REF}/adapted")
  target_link_libraries(vp2s-bozo-particle-motion-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-particle-motion-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-particle-motion COMMAND vp2s-bozo-particle-motion-check)
  # The second emitter routine 408620 (mod001 copy 277290, battle 0x1b), same harness.
  set(PARTICLE_MOTION2_REF "${CMAKE_CURRENT_BINARY_DIR}/particle-motion2-reference")
  foreach(VARIANT original adapted)
    set(PARTICLE_MOTION2_DIR "${PARTICLE_MOTION2_REF}/${VARIANT}")
    add_custom_command(OUTPUT "${PARTICLE_MOTION2_DIR}/particle_motion2_${VARIANT}_000.cpp" "${PARTICLE_MOTION2_DIR}/particle_motion2_${VARIANT}_table.cpp" "${PARTICLE_MOTION2_DIR}/particle_motion2_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_particle_motion_fixture.py" "${VP2S_BOZO_DATA}/images/mod003.elf" "${PARTICLE_MOTION2_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT} --start 0x408620 --end 0x408d68
      COMMAND $<TARGET_FILE:bozo-recomp> "${PARTICLE_MOTION2_DIR}/fixture.elf" "${PARTICLE_MOTION2_DIR}" --prefix particle_motion2_${VARIANT} --symbol-prefix particle_motion2_${VARIANT}_
        --files 1 --externals "${PARTICLE_MOTION2_DIR}/externals.txt" --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_particle_motion_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod003.elf")
    list(APPEND PARTICLE_MOTION2_SOURCES "${PARTICLE_MOTION2_DIR}/particle_motion2_${VARIANT}_000.cpp" "${PARTICLE_MOTION2_DIR}/particle_motion2_${VARIANT}_table.cpp")
  endforeach()
  add_executable(vp2s-bozo-particle-motion2-check "${VP2S_ROOT}/tests/bozo_particle_motion2_main.cpp" ${PARTICLE_MOTION2_SOURCES})
  target_include_directories(vp2s-bozo-particle-motion2-check PRIVATE "${PARTICLE_MOTION2_REF}/original" "${PARTICLE_MOTION2_REF}/adapted")
  target_link_libraries(vp2s-bozo-particle-motion2-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-particle-motion2-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-particle-motion2 COMMAND vp2s-bozo-particle-motion2-check)
  set(PARTICLE_PHYSICS_REF "${CMAKE_CURRENT_BINARY_DIR}/particle-physics-reference")
  foreach(VARIANT original adapted)
    set(PARTICLE_PHYSICS_DIR "${PARTICLE_PHYSICS_REF}/${VARIANT}")
    add_custom_command(OUTPUT "${PARTICLE_PHYSICS_DIR}/particle_physics_${VARIANT}_000.cpp" "${PARTICLE_PHYSICS_DIR}/particle_physics_${VARIANT}_table.cpp" "${PARTICLE_PHYSICS_DIR}/particle_physics_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_particle_physics_fixture.py" "${VP2S_BOZO_DATA}/images/mod003.elf" "${PARTICLE_PHYSICS_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
      COMMAND $<TARGET_FILE:bozo-recomp> "${PARTICLE_PHYSICS_DIR}/fixture.elf" "${PARTICLE_PHYSICS_DIR}" --prefix particle_physics_${VARIANT} --symbol-prefix particle_physics_${VARIANT}_
        --files 1 --externals "${PARTICLE_PHYSICS_DIR}/externals.txt" --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_particle_physics_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod003.elf")
    list(APPEND PARTICLE_PHYSICS_SOURCES "${PARTICLE_PHYSICS_DIR}/particle_physics_${VARIANT}_000.cpp" "${PARTICLE_PHYSICS_DIR}/particle_physics_${VARIANT}_table.cpp")
  endforeach()
  add_executable(vp2s-bozo-particle-physics-check "${VP2S_ROOT}/tests/bozo_particle_physics_main.cpp" ${PARTICLE_PHYSICS_SOURCES})
  target_include_directories(vp2s-bozo-particle-physics-check PRIVATE "${PARTICLE_PHYSICS_REF}/original" "${PARTICLE_PHYSICS_REF}/adapted")
  target_link_libraries(vp2s-bozo-particle-physics-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-particle-physics-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-particle-physics COMMAND vp2s-bozo-particle-physics-check)
  set(WORLD_REF "${CMAKE_CURRENT_BINARY_DIR}/world-reference")
  foreach(VARIANT original adapted)
    set(WORLD_DIR "${WORLD_REF}/${VARIANT}")
    add_custom_command(OUTPUT "${WORLD_DIR}/world_${VARIANT}_000.cpp" "${WORLD_DIR}/world_${VARIANT}_table.cpp" "${WORLD_DIR}/world_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_world_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${WORLD_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
      COMMAND $<TARGET_FILE:bozo-recomp> "${WORLD_DIR}/fixture.elf" "${WORLD_DIR}" --prefix world_${VARIANT} --symbol-prefix world_${VARIANT}_
        --files 1 --externals "${WORLD_DIR}/externals.txt" --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_world_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf")
    list(APPEND WORLD_SOURCES "${WORLD_DIR}/world_${VARIANT}_000.cpp" "${WORLD_DIR}/world_${VARIANT}_table.cpp")
  endforeach()
  add_executable(vp2s-bozo-world-check "${VP2S_ROOT}/tests/bozo_world_main.cpp" ${WORLD_SOURCES})
  target_include_directories(vp2s-bozo-world-check PRIVATE "${WORLD_REF}/original" "${WORLD_REF}/adapted")
  target_link_libraries(vp2s-bozo-world-check PRIVATE vp2s_bozo_kernel)
  target_compile_options(vp2s-bozo-world-check PRIVATE -msse4.1 -ffp-contract=off)
  if(MINGW)
    target_link_options(vp2s-bozo-world-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-object-world COMMAND vp2s-bozo-world-check)
  set(PERFORMANCE_REF "${CMAKE_CURRENT_BINARY_DIR}/performance-reference")
  foreach(VARIANT original adapted)
    set(PERFORMANCE_DIR "${PERFORMANCE_REF}/${VARIANT}")
    set(PERFORMANCE_PATCH_ARGS)
    if(VARIANT STREQUAL "adapted")
      set(PERFORMANCE_PATCH_ARGS --patches "${PERFORMANCE_DIR}/patches.txt")
    endif()
    add_custom_command(OUTPUT "${PERFORMANCE_DIR}/performance_${VARIANT}_000.cpp" "${PERFORMANCE_DIR}/performance_${VARIANT}_table.cpp" "${PERFORMANCE_DIR}/performance_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_performance_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${PERFORMANCE_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
      COMMAND $<TARGET_FILE:bozo-recomp> "${PERFORMANCE_DIR}/fixture.elf" "${PERFORMANCE_DIR}" --prefix performance_${VARIANT} --symbol-prefix performance_${VARIANT}_
        --files 1 --externals "${PERFORMANCE_DIR}/externals.txt" ${PERFORMANCE_PATCH_ARGS} --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_performance_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf")
    list(APPEND PERFORMANCE_SOURCES "${PERFORMANCE_DIR}/performance_${VARIANT}_000.cpp" "${PERFORMANCE_DIR}/performance_${VARIANT}_table.cpp")
  endforeach()
  add_executable(vp2s-bozo-performance-check "${VP2S_ROOT}/tests/bozo_performance_main.cpp" ${PERFORMANCE_SOURCES})
  target_include_directories(vp2s-bozo-performance-check PRIVATE "${PERFORMANCE_REF}/original" "${PERFORMANCE_REF}/adapted")
  target_link_libraries(vp2s-bozo-performance-check PRIVATE bozo_port)
  if(MINGW)
    target_link_options(vp2s-bozo-performance-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-performance-retirement COMMAND vp2s-bozo-performance-check)
  set(FONT_REF "${CMAKE_CURRENT_BINARY_DIR}/font-reference")
  foreach(VARIANT original adapted)
    foreach(KIND init flush defaults empty fade)
      set(FONT_DIR "${FONT_REF}/${KIND}/${VARIANT}")
      set(FONT_PATCH_ARGS)
      set(FONT_IMAGE main)
      if(NOT KIND STREQUAL "flush")
        set(FONT_IMAGE mod001)
      endif()
      if(KIND STREQUAL "fade")
        set(FONT_IMAGE mod003)
      endif()
      if(VARIANT STREQUAL "adapted" OR KIND STREQUAL "empty" OR KIND STREQUAL "fade")
        set(FONT_PATCH_ARGS --patches "${FONT_DIR}/patches.txt")
      endif()
      add_custom_command(OUTPUT "${FONT_DIR}/font_${KIND}_${VARIANT}_000.cpp" "${FONT_DIR}/font_${KIND}_${VARIANT}_table.cpp" "${FONT_DIR}/font_${KIND}_${VARIANT}_functions.h"
        COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_font_fixture.py" "${VP2S_BOZO_DATA}/images/${FONT_IMAGE}.elf" "${FONT_DIR}" --build "${VP2S_BOZO_DATA}/.." --kind ${KIND} --variant ${VARIANT}
        COMMAND $<TARGET_FILE:bozo-recomp> "${FONT_DIR}/fixture.elf" "${FONT_DIR}" --prefix font_${KIND}_${VARIANT} --symbol-prefix font_${KIND}_${VARIANT}_
          --files 1 --externals "${FONT_DIR}/externals.txt" ${FONT_PATCH_ARGS} --no-comments
        DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_font_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/${FONT_IMAGE}.elf")
      list(APPEND FONT_SOURCES "${FONT_DIR}/font_${KIND}_${VARIANT}_000.cpp" "${FONT_DIR}/font_${KIND}_${VARIANT}_table.cpp")
      list(APPEND FONT_INCLUDE "${FONT_DIR}")
    endforeach()
  endforeach()
  add_executable(vp2s-bozo-debug-font-check "${VP2S_ROOT}/tests/bozo_font_main.cpp" ${FONT_SOURCES})
  target_include_directories(vp2s-bozo-debug-font-check PRIVATE ${FONT_INCLUDE})
  target_link_libraries(vp2s-bozo-debug-font-check PRIVATE vp2s_bozo_kernel bozo_render)
  if(MINGW)
    target_link_options(vp2s-bozo-debug-font-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-debug-font-setup COMMAND vp2s-bozo-debug-font-check "${FONT_REF}/init/original/assets")
  set(COMPOSITION_REF "${CMAKE_CURRENT_BINARY_DIR}/composition-reference")
  foreach(VARIANT original adapted)
    set(COMPOSITION_DIR "${COMPOSITION_REF}/${VARIANT}")
    set(COMPOSITION_PATCH_ARGS)
    if(VARIANT STREQUAL "adapted")
      set(COMPOSITION_PATCH_ARGS --patches "${COMPOSITION_DIR}/patches.txt")
    endif()
    add_custom_command(OUTPUT "${COMPOSITION_DIR}/composition_${VARIANT}_000.cpp" "${COMPOSITION_DIR}/composition_${VARIANT}_table.cpp" "${COMPOSITION_DIR}/composition_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_composition_fixture.py" "${VP2S_BOZO_DATA}/images/main.elf" "${COMPOSITION_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
      COMMAND $<TARGET_FILE:bozo-recomp> "${COMPOSITION_DIR}/fixture.elf" "${COMPOSITION_DIR}" --prefix composition_${VARIANT} --symbol-prefix composition_${VARIANT}_
        --files 1 --externals "${COMPOSITION_DIR}/externals.txt" ${COMPOSITION_PATCH_ARGS} --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_composition_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/main.elf")
    list(APPEND COMPOSITION_SOURCES "${COMPOSITION_DIR}/composition_${VARIANT}_000.cpp" "${COMPOSITION_DIR}/composition_${VARIANT}_table.cpp")
  endforeach()
  add_executable(vp2s-bozo-composition-check "${VP2S_ROOT}/tests/bozo_composition_main.cpp" ${COMPOSITION_SOURCES})
  target_include_directories(vp2s-bozo-composition-check PRIVATE "${COMPOSITION_REF}/original" "${COMPOSITION_REF}/adapted")
  target_link_libraries(vp2s-bozo-composition-check PRIVATE vp2s_bozo_kernel bozo_render)
  if(MINGW)
    target_link_options(vp2s-bozo-composition-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-frame-composition COMMAND vp2s-bozo-composition-check)
  set(ASSETS_REF "${CMAKE_CURRENT_BINARY_DIR}/assets-reference")
  foreach(VARIANT original adapted)
    set(ASSETS_DIR "${ASSETS_REF}/${VARIANT}")
    add_custom_command(OUTPUT "${ASSETS_DIR}/assets_${VARIANT}_000.cpp" "${ASSETS_DIR}/assets_${VARIANT}_table.cpp" "${ASSETS_DIR}/assets_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_assets_fixture.py" "${VP2S_BOZO_DATA}/images/main.elf" "${ASSETS_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
      COMMAND $<TARGET_FILE:bozo-recomp> "${ASSETS_DIR}/fixture.elf" "${ASSETS_DIR}" --prefix assets_${VARIANT} --symbol-prefix assets_${VARIANT}_
        --files 1 --externals "${ASSETS_DIR}/externals.txt" --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_assets_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/main.elf")
    list(APPEND ASSETS_SOURCES "${ASSETS_DIR}/assets_${VARIANT}_000.cpp" "${ASSETS_DIR}/assets_${VARIANT}_table.cpp")
  endforeach()
  add_executable(vp2s-bozo-assets-cpu-check "${VP2S_ROOT}/tests/bozo_assets_cpu_main.cpp" ${ASSETS_SOURCES})
  target_include_directories(vp2s-bozo-assets-cpu-check PRIVATE "${ASSETS_REF}/original" "${ASSETS_REF}/adapted")
  target_link_libraries(vp2s-bozo-assets-cpu-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-assets-cpu-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-asset-producers COMMAND vp2s-bozo-assets-cpu-check)
  foreach(VARIANT original adapted)
    set(TEXTURE_DIR "${TEXTURE_REF}/${VARIANT}")
    set(TEXTURE_PATCH_ARGS --patches "${TEXTURE_DIR}/patches.txt")
    add_custom_command(OUTPUT "${TEXTURE_DIR}/texture_${VARIANT}_000.cpp" "${TEXTURE_DIR}/texture_${VARIANT}_table.cpp" "${TEXTURE_DIR}/texture_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_texture_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${TEXTURE_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
      COMMAND $<TARGET_FILE:bozo-recomp> "${TEXTURE_DIR}/fixture.elf" "${TEXTURE_DIR}" --prefix texture_${VARIANT} --symbol-prefix texture_${VARIANT}_
        --files 1 --externals "${TEXTURE_DIR}/externals.txt" ${TEXTURE_PATCH_ARGS} --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_texture_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf")
    list(APPEND TEXTURE_SOURCES "${TEXTURE_DIR}/texture_${VARIANT}_000.cpp" "${TEXTURE_DIR}/texture_${VARIANT}_table.cpp")
  endforeach()
  add_executable(vp2s-bozo-textures-check "${VP2S_ROOT}/tests/bozo_textures_main.cpp" ${TEXTURE_SOURCES})
  target_include_directories(vp2s-bozo-textures-check PRIVATE "${TEXTURE_REF}/original" "${TEXTURE_REF}/adapted")
  target_link_libraries(vp2s-bozo-textures-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-textures-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-texture-publication COMMAND vp2s-bozo-textures-check "${TEXTURE_REF}/original/assets")
  set(RESOURCE_REF "${CMAKE_CURRENT_BINARY_DIR}/resource-reference")
  foreach(VARIANT reference adapted)
    foreach(KIND resource helpers)
      if(KIND STREQUAL "resource")
        set(RESOURCE_IMAGE mod003)
      else()
        set(RESOURCE_IMAGE mod001)
      endif()
      set(RESOURCE_DIR "${RESOURCE_REF}/${KIND}/${VARIANT}")
      set(RESOURCE_PREFIX resource_${KIND}_${VARIANT})
      add_custom_command(OUTPUT "${RESOURCE_DIR}/${RESOURCE_PREFIX}_000.cpp" "${RESOURCE_DIR}/${RESOURCE_PREFIX}_table.cpp" "${RESOURCE_DIR}/${RESOURCE_PREFIX}_functions.h"
        COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_resource_fixture.py" "${VP2S_BOZO_DATA}/images/${RESOURCE_IMAGE}.elf" "${RESOURCE_DIR}" --build "${VP2S_BOZO_DATA}/.." --kind ${KIND} --variant ${VARIANT}
        COMMAND $<TARGET_FILE:bozo-recomp> "${RESOURCE_DIR}/fixture.elf" "${RESOURCE_DIR}" --prefix ${RESOURCE_PREFIX} --symbol-prefix ${RESOURCE_PREFIX}_
          --files 1 --externals "${RESOURCE_DIR}/externals.txt" --patches "${RESOURCE_DIR}/patches.txt" --no-comments
        DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_resource_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/${RESOURCE_IMAGE}.elf")
      list(APPEND RESOURCE_SOURCES "${RESOURCE_DIR}/${RESOURCE_PREFIX}_000.cpp" "${RESOURCE_DIR}/${RESOURCE_PREFIX}_table.cpp")
      list(APPEND RESOURCE_INCLUDE "${RESOURCE_DIR}")
    endforeach()
  endforeach()
  add_executable(vp2s-bozo-resource-check "${VP2S_ROOT}/tests/bozo_resource_main.cpp" ${RESOURCE_SOURCES})
  add_dependencies(vp2s-bozo-resource-check vp2s-bozo-textures-check)
  target_include_directories(vp2s-bozo-resource-check PRIVATE ${RESOURCE_INCLUDE})
  target_link_libraries(vp2s-bozo-resource-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-resource-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-resource-publication COMMAND vp2s-bozo-resource-check "${TEXTURE_REF}/original/assets" "${VP2S_BOZO_DATA}/../extract/assets/e/00e408e4a0_000.bin")
  set(BONES_REF "${CMAKE_CURRENT_BINARY_DIR}/bones-reference")
  foreach(VARIANT reference adapted)
    set(BONES_DIR "${BONES_REF}/${VARIANT}")
    add_custom_command(OUTPUT "${BONES_DIR}/bones_${VARIANT}_000.cpp" "${BONES_DIR}/bones_${VARIANT}_table.cpp" "${BONES_DIR}/bones_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_bones_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${BONES_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
      COMMAND $<TARGET_FILE:bozo-recomp> "${BONES_DIR}/fixture.elf" "${BONES_DIR}" --prefix bones_${VARIANT} --symbol-prefix bones_${VARIANT}_ --files 1 --externals "${BONES_DIR}/externals.txt" --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_bones_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${VP2S_BOZO_DATA}/images/mod003.elf")
    list(APPEND BONES_SOURCES "${BONES_DIR}/bones_${VARIANT}_000.cpp" "${BONES_DIR}/bones_${VARIANT}_table.cpp")
  endforeach()
  add_executable(vp2s-bozo-bones-check "${VP2S_ROOT}/tests/bozo_bones_main.cpp" ${BONES_SOURCES})
  target_include_directories(vp2s-bozo-bones-check PRIVATE "${BONES_REF}/reference" "${BONES_REF}/adapted")
  target_link_libraries(vp2s-bozo-bones-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-bones-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-bone-matrices COMMAND vp2s-bozo-bones-check)
  set(HEIGHT_REF "${CMAKE_CURRENT_BINARY_DIR}/height-reference")
  foreach(VARIANT reference adapted)
    set(HEIGHT_DIR "${HEIGHT_REF}/${VARIANT}")
    add_custom_command(OUTPUT "${HEIGHT_DIR}/height_${VARIANT}_000.cpp" "${HEIGHT_DIR}/height_${VARIANT}_table.cpp" "${HEIGHT_DIR}/height_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_height_fixture.py" "${VP2S_BOZO_DATA}/images/mod003.elf" "${HEIGHT_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
      COMMAND $<TARGET_FILE:bozo-recomp> "${HEIGHT_DIR}/fixture.elf" "${HEIGHT_DIR}" --prefix height_${VARIANT} --symbol-prefix height_${VARIANT}_ --files 1 --externals "${HEIGHT_DIR}/externals.txt" --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_height_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod003.elf")
    list(APPEND HEIGHT_SOURCES "${HEIGHT_DIR}/height_${VARIANT}_000.cpp" "${HEIGHT_DIR}/height_${VARIANT}_table.cpp")
  endforeach()
  foreach(VARIANT reference adapted)
    set(TERRAIN_DIR "${HEIGHT_REF}/terrain/${VARIANT}")
    add_custom_command(OUTPUT "${TERRAIN_DIR}/terrain_${VARIANT}_000.cpp" "${TERRAIN_DIR}/terrain_${VARIANT}_table.cpp" "${TERRAIN_DIR}/terrain_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_terrain_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${TERRAIN_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
      COMMAND $<TARGET_FILE:bozo-recomp> "${TERRAIN_DIR}/fixture.elf" "${TERRAIN_DIR}" --prefix terrain_${VARIANT} --symbol-prefix terrain_${VARIANT}_ --files 1 --externals "${TERRAIN_DIR}/externals.txt" --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_terrain_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf")
    list(APPEND HEIGHT_SOURCES "${TERRAIN_DIR}/terrain_${VARIANT}_000.cpp" "${TERRAIN_DIR}/terrain_${VARIANT}_table.cpp")
    list(APPEND HEIGHT_INCLUDE "${TERRAIN_DIR}")
  endforeach()
  foreach(VARIANT reference adapted)
    set(QUERY_DIR "${HEIGHT_REF}/query/${VARIANT}")
    add_custom_command(OUTPUT "${QUERY_DIR}/query_${VARIANT}_000.cpp" "${QUERY_DIR}/query_${VARIANT}_table.cpp" "${QUERY_DIR}/query_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_query_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${QUERY_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
      COMMAND $<TARGET_FILE:bozo-recomp> "${QUERY_DIR}/fixture.elf" "${QUERY_DIR}" --prefix query_${VARIANT} --symbol-prefix query_${VARIANT}_ --files 1 --externals "${QUERY_DIR}/externals.txt" --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_query_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf")
    list(APPEND HEIGHT_SOURCES "${QUERY_DIR}/query_${VARIANT}_000.cpp" "${QUERY_DIR}/query_${VARIANT}_table.cpp")
    list(APPEND HEIGHT_INCLUDE "${QUERY_DIR}")
  endforeach()
  add_executable(vp2s-bozo-height-check "${VP2S_ROOT}/tests/bozo_height_main.cpp" ${HEIGHT_SOURCES})
  target_include_directories(vp2s-bozo-height-check PRIVATE "${HEIGHT_REF}/reference" "${HEIGHT_REF}/adapted")
  target_include_directories(vp2s-bozo-height-check PRIVATE ${HEIGHT_INCLUDE})
  target_link_libraries(vp2s-bozo-height-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-height-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-height-bounds COMMAND vp2s-bozo-height-check)
  set(STRING_REF "${CMAKE_CURRENT_BINARY_DIR}/string-reference")
  add_custom_command(OUTPUT "${STRING_REF}/string_000.cpp" "${STRING_REF}/string_table.cpp" "${STRING_REF}/string_functions.h"
    COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_string_fixture.py" "${VP2S_BOZO_DATA}/../elf/main.elf" "${STRING_REF}" --build "${VP2S_BOZO_DATA}/.."
    COMMAND $<TARGET_FILE:bozo-recomp> "${STRING_REF}/fixture.elf" "${STRING_REF}" --prefix string --symbol-prefix string_ --files 1 --no-comments
    DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_string_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/../elf/main.elf")
  add_executable(vp2s-bozo-string-check "${VP2S_ROOT}/tests/bozo_string_main.cpp" "${STRING_REF}/string_000.cpp" "${STRING_REF}/string_table.cpp")
  target_include_directories(vp2s-bozo-string-check PRIVATE "${STRING_REF}")
  target_link_libraries(vp2s-bozo-string-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-string-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-bounded-string COMMAND vp2s-bozo-string-check)
  set(SCREEN_RECT_REF "${CMAKE_CURRENT_BINARY_DIR}/screen-rect-reference")
  foreach(VARIANT original adapted)
    foreach(KIND screen flush completion)
      if(KIND STREQUAL "screen")
        set(SCREEN_IMAGE mod002)
      elseif(KIND STREQUAL "flush")
        set(SCREEN_IMAGE main)
      else()
        set(SCREEN_IMAGE mod001)
      endif()
      set(SCREEN_DIR "${SCREEN_RECT_REF}/${KIND}/${VARIANT}")
      set(SCREEN_PREFIX "rect_${KIND}_${VARIANT}")
      add_custom_command(OUTPUT "${SCREEN_DIR}/${SCREEN_PREFIX}_000.cpp" "${SCREEN_DIR}/${SCREEN_PREFIX}_table.cpp" "${SCREEN_DIR}/${SCREEN_PREFIX}_functions.h"
        COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_screen_rect_fixture.py" "${VP2S_BOZO_DATA}/images/${SCREEN_IMAGE}.elf" "${SCREEN_DIR}" --build "${VP2S_BOZO_DATA}/.." --kind ${KIND} --variant ${VARIANT}
        COMMAND $<TARGET_FILE:bozo-recomp> "${SCREEN_DIR}/fixture.elf" "${SCREEN_DIR}" --prefix ${SCREEN_PREFIX} --symbol-prefix ${SCREEN_PREFIX}_
          --files 1 --externals "${SCREEN_DIR}/externals.txt" --patches "${SCREEN_DIR}/patches.txt" --no-comments
        DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_screen_rect_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/${SCREEN_IMAGE}.elf")
      list(APPEND SCREEN_RECT_SOURCES "${SCREEN_DIR}/${SCREEN_PREFIX}_000.cpp" "${SCREEN_DIR}/${SCREEN_PREFIX}_table.cpp")
      list(APPEND SCREEN_RECT_INCLUDES "${SCREEN_DIR}")
    endforeach()
  endforeach()
  add_executable(vp2s-bozo-screen-rect-check "${VP2S_ROOT}/tests/bozo_screen_rect_main.cpp" ${SCREEN_RECT_SOURCES})
  target_include_directories(vp2s-bozo-screen-rect-check PRIVATE ${SCREEN_RECT_INCLUDES})
  target_link_libraries(vp2s-bozo-screen-rect-check PRIVATE vp2s_bozo_kernel bozo_render)
  if(MINGW)
    target_link_options(vp2s-bozo-screen-rect-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-screen-rectangle COMMAND vp2s-bozo-screen-rect-check)
  add_executable(vp2s-bozo-battle-sprites-check "${VP2S_ROOT}/tests/bozo_battle_sprites_main.cpp")
  target_link_libraries(vp2s-bozo-battle-sprites-check PRIVATE vp2s_bozo_kernel bozo_render)
  if(MINGW)
    target_link_options(vp2s-bozo-battle-sprites-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-battle-sprites COMMAND vp2s-bozo-battle-sprites-check)
  add_executable(vp2s-bozo-widescreen-check "${VP2S_ROOT}/tests/bozo_widescreen_main.cpp")
  target_link_libraries(vp2s-bozo-widescreen-check PRIVATE vp2s_bozo_kernel bozo_render)
  if(MINGW)
    target_link_options(vp2s-bozo-widescreen-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-widescreen COMMAND vp2s-bozo-widescreen-check)
  add_executable(vp2s-bozo-column-capture-check "${VP2S_ROOT}/tests/bozo_column_capture_main.cpp")
  target_link_libraries(vp2s-bozo-column-capture-check PRIVATE vp2s_bozo_kernel bozo_render)
  if(MINGW)
    target_link_options(vp2s-bozo-column-capture-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-column-capture COMMAND vp2s-bozo-column-capture-check)
  set(MATH_REF "${CMAKE_CURRENT_BINARY_DIR}/math-reference")
  foreach(VARIANT original adapted)
    set(MATH_DIR "${MATH_REF}/${VARIANT}")
    add_custom_command(OUTPUT "${MATH_DIR}/math_${VARIANT}_000.cpp" "${MATH_DIR}/math_${VARIANT}_table.cpp" "${MATH_DIR}/math_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_math_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${MATH_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
      COMMAND $<TARGET_FILE:bozo-recomp> "${MATH_DIR}/fixture.elf" "${MATH_DIR}" --prefix math_${VARIANT} --symbol-prefix math_${VARIANT}_
        --files 1 --externals "${MATH_DIR}/externals.txt" --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_math_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf")
    list(APPEND MATH_SOURCES "${MATH_DIR}/math_${VARIANT}_000.cpp" "${MATH_DIR}/math_${VARIANT}_table.cpp")
  endforeach()
  add_executable(vp2s-bozo-math-check "${VP2S_ROOT}/tests/bozo_math_main.cpp" ${MATH_SOURCES})
  target_include_directories(vp2s-bozo-math-check PRIVATE "${MATH_REF}/original" "${MATH_REF}/adapted")
  target_link_libraries(vp2s-bozo-math-check PRIVATE vp2s_bozo_kernel)
  target_compile_options(vp2s-bozo-math-check PRIVATE -msse4.1 -ffp-contract=off)
  if(MINGW)
    target_link_options(vp2s-bozo-math-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-math-records COMMAND vp2s-bozo-math-check "${VP2S_BOZO_DATA}/images/mod010.elf")
  foreach(VARIANT original adapted)
    set(DISTANCE_DIR "${CMAKE_CURRENT_BINARY_DIR}/field-distance-reference/${VARIANT}")
    add_custom_command(OUTPUT "${DISTANCE_DIR}/distance_${VARIANT}_000.cpp" "${DISTANCE_DIR}/distance_${VARIANT}_table.cpp" "${DISTANCE_DIR}/distance_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_field_distance_fixture.py" "${VP2S_BOZO_DATA}/images/mod003.elf" "${DISTANCE_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
      COMMAND $<TARGET_FILE:bozo-recomp> "${DISTANCE_DIR}/fixture.elf" "${DISTANCE_DIR}" --prefix distance_${VARIANT} --symbol-prefix distance_${VARIANT}_ --files 1 --externals "${DISTANCE_DIR}/externals.txt" --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_field_distance_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod003.elf")
    list(APPEND DISTANCE_SOURCES "${DISTANCE_DIR}/distance_${VARIANT}_000.cpp" "${DISTANCE_DIR}/distance_${VARIANT}_table.cpp")
    list(APPEND DISTANCE_INCLUDES "${DISTANCE_DIR}")
  endforeach()
  add_executable(vp2s-bozo-field-distance-check "${VP2S_ROOT}/tests/bozo_field_distance_main.cpp" ${DISTANCE_SOURCES})
  target_include_directories(vp2s-bozo-field-distance-check PRIVATE ${DISTANCE_INCLUDES})
  target_link_libraries(vp2s-bozo-field-distance-check PRIVATE vp2s_bozo_kernel)
  target_compile_options(vp2s-bozo-field-distance-check PRIVATE -msse4.1 -ffp-contract=off)
  if(MINGW)
    target_link_options(vp2s-bozo-field-distance-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-field-distance COMMAND vp2s-bozo-field-distance-check)
  foreach(VARIANT original adapted)
    set(COPY_DIR "${CMAKE_CURRENT_BINARY_DIR}/frame-copy-reference/${VARIANT}")
    add_custom_command(OUTPUT "${COPY_DIR}/copy_${VARIANT}_000.cpp" "${COPY_DIR}/copy_${VARIANT}_table.cpp" "${COPY_DIR}/copy_${VARIANT}_functions.h"
      "${COPY_DIR}/copy_helpers_${VARIANT}_000.cpp" "${COPY_DIR}/copy_helpers_${VARIANT}_table.cpp" "${COPY_DIR}/copy_helpers_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_frame_copy_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${COPY_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
      COMMAND $<TARGET_FILE:bozo-recomp> "${COPY_DIR}/fixture.elf" "${COPY_DIR}" --prefix copy_${VARIANT} --symbol-prefix copy_${VARIANT}_ --files 1 --externals "${COPY_DIR}/externals.txt" --patches "${COPY_DIR}/patches.txt" --no-comments
      COMMAND $<TARGET_FILE:bozo-recomp> "${COPY_DIR}/helpers.elf" "${COPY_DIR}" --prefix copy_helpers_${VARIANT} --symbol-prefix copy_helpers_${VARIANT}_ --files 1 --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_frame_copy_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${VP2S_BOZO_DATA}/images/main.elf")
    list(APPEND COPY_SOURCES "${COPY_DIR}/copy_${VARIANT}_000.cpp" "${COPY_DIR}/copy_${VARIANT}_table.cpp" "${COPY_DIR}/copy_helpers_${VARIANT}_000.cpp" "${COPY_DIR}/copy_helpers_${VARIANT}_table.cpp")
    list(APPEND COPY_INCLUDES "${COPY_DIR}")
  endforeach()
  add_executable(vp2s-bozo-frame-copy-cpu-check "${VP2S_ROOT}/tests/bozo_frame_copy_cpu_main.cpp" ${COPY_SOURCES})
  target_include_directories(vp2s-bozo-frame-copy-cpu-check PRIVATE ${COPY_INCLUDES})
  target_link_libraries(vp2s-bozo-frame-copy-cpu-check PRIVATE vp2s_bozo_kernel bozo_render)
  if(MINGW)
    target_link_options(vp2s-bozo-frame-copy-cpu-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-frame-copy-cpu COMMAND vp2s-bozo-frame-copy-cpu-check)
  foreach(VARIANT original adapted)
    set(DOF_MATRIX_DIR "${CMAKE_CURRENT_BINARY_DIR}/dof-matrix-reference/${VARIANT}")
    add_custom_command(OUTPUT "${DOF_MATRIX_DIR}/dof_matrix_${VARIANT}_000.cpp" "${DOF_MATRIX_DIR}/dof_matrix_${VARIANT}_table.cpp" "${DOF_MATRIX_DIR}/dof_matrix_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_dof_matrix_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${DOF_MATRIX_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
      COMMAND $<TARGET_FILE:bozo-recomp> "${DOF_MATRIX_DIR}/fixture.elf" "${DOF_MATRIX_DIR}" --prefix dof_matrix_${VARIANT} --symbol-prefix dof_matrix_${VARIANT}_ --files 1 --externals "${DOF_MATRIX_DIR}/externals.txt" --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_dof_matrix_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf")
    list(APPEND DOF_MATRIX_SOURCES "${DOF_MATRIX_DIR}/dof_matrix_${VARIANT}_000.cpp" "${DOF_MATRIX_DIR}/dof_matrix_${VARIANT}_table.cpp")
    list(APPEND DOF_MATRIX_INCLUDES "${DOF_MATRIX_DIR}")
  endforeach()
  add_executable(vp2s-bozo-dof-matrix-check "${VP2S_ROOT}/tests/bozo_dof_matrix_main.cpp" ${DOF_MATRIX_SOURCES})
  target_include_directories(vp2s-bozo-dof-matrix-check PRIVATE ${DOF_MATRIX_INCLUDES})
  target_link_libraries(vp2s-bozo-dof-matrix-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-dof-matrix-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-dof-matrix COMMAND vp2s-bozo-dof-matrix-check)
  set(PRECACHE_DIR "${CMAKE_CURRENT_BINARY_DIR}/precache-reference")
  add_custom_command(OUTPUT "${PRECACHE_DIR}/precache_000.cpp" "${PRECACHE_DIR}/precache_table.cpp" "${PRECACHE_DIR}/precache_functions.h"
    COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_precache_fixture.py" "${VP2S_BOZO_DATA}/images/mod003.elf" "${PRECACHE_DIR}" --build "${VP2S_BOZO_DATA}/.."
    COMMAND $<TARGET_FILE:bozo-recomp> "${PRECACHE_DIR}/fixture.elf" "${PRECACHE_DIR}" --prefix precache --symbol-prefix precache_ --files 1 --externals "${PRECACHE_DIR}/externals.txt" --patches "${PRECACHE_DIR}/patches.txt" --no-comments
    DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_precache_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod003.elf")
  add_executable(vp2s-bozo-precache-check "${VP2S_ROOT}/tests/bozo_precache_main.cpp" "${PRECACHE_DIR}/precache_000.cpp" "${PRECACHE_DIR}/precache_table.cpp")
  target_include_directories(vp2s-bozo-precache-check PRIVATE "${PRECACHE_DIR}")
  target_link_libraries(vp2s-bozo-precache-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-precache-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-precache COMMAND vp2s-bozo-precache-check)
  set(INVERSE_PIVOT_DIR "${CMAKE_CURRENT_BINARY_DIR}/inverse-pivot-reference")
  add_custom_command(OUTPUT "${INVERSE_PIVOT_DIR}/inverse_pivot_000.cpp" "${INVERSE_PIVOT_DIR}/inverse_pivot_table.cpp" "${INVERSE_PIVOT_DIR}/inverse_pivot_functions.h"
    COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_inverse_pivot_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${INVERSE_PIVOT_DIR}" --build "${VP2S_BOZO_DATA}/.."
    COMMAND $<TARGET_FILE:bozo-recomp> "${INVERSE_PIVOT_DIR}/fixture.elf" "${INVERSE_PIVOT_DIR}" --prefix inverse_pivot --symbol-prefix inverse_pivot_ --files 1 --externals "${INVERSE_PIVOT_DIR}/externals.txt" --no-comments
    DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_inverse_pivot_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf")
  add_executable(vp2s-bozo-inverse-pivot-check "${VP2S_ROOT}/tests/bozo_inverse_pivot_main.cpp" "${INVERSE_PIVOT_DIR}/inverse_pivot_000.cpp" "${INVERSE_PIVOT_DIR}/inverse_pivot_table.cpp")
  target_include_directories(vp2s-bozo-inverse-pivot-check PRIVATE "${INVERSE_PIVOT_DIR}")
  target_link_libraries(vp2s-bozo-inverse-pivot-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-inverse-pivot-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-inverse-pivot COMMAND vp2s-bozo-inverse-pivot-check)
  set(UPDATE_POINT_DIR "${CMAKE_CURRENT_BINARY_DIR}/update-point-reference")
  set(PARTICLE_LIGHTING_DIR "${CMAKE_CURRENT_BINARY_DIR}/particle-lighting-reference")
  add_custom_command(OUTPUT "${PARTICLE_LIGHTING_DIR}/particle_lighting_000.cpp" "${PARTICLE_LIGHTING_DIR}/particle_lighting_table.cpp" "${PARTICLE_LIGHTING_DIR}/particle_lighting_functions.h"
    COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_particle_lighting_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${PARTICLE_LIGHTING_DIR}" --build "${VP2S_BOZO_DATA}/.."
    COMMAND $<TARGET_FILE:bozo-recomp> "${PARTICLE_LIGHTING_DIR}/fixture.elf" "${PARTICLE_LIGHTING_DIR}" --prefix particle_lighting --symbol-prefix particle_lighting_ --files 1 --externals "${PARTICLE_LIGHTING_DIR}/externals.txt" --no-comments
    DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_particle_lighting_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf")
  add_executable(vp2s-bozo-particle-lighting-check "${VP2S_ROOT}/tests/bozo_particle_lighting_main.cpp" "${PARTICLE_LIGHTING_DIR}/particle_lighting_000.cpp" "${PARTICLE_LIGHTING_DIR}/particle_lighting_table.cpp")
  target_include_directories(vp2s-bozo-particle-lighting-check PRIVATE "${PARTICLE_LIGHTING_DIR}")
  target_link_libraries(vp2s-bozo-particle-lighting-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-particle-lighting-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-particle-lighting COMMAND vp2s-bozo-particle-lighting-check)
  set(FACING_DIR "${CMAKE_CURRENT_BINARY_DIR}/facing-reference")
  add_custom_command(OUTPUT "${FACING_DIR}/facing_000.cpp" "${FACING_DIR}/facing_table.cpp" "${FACING_DIR}/facing_functions.h"
    COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_facing_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${FACING_DIR}" --build "${VP2S_BOZO_DATA}/.."
    COMMAND $<TARGET_FILE:bozo-recomp> "${FACING_DIR}/fixture.elf" "${FACING_DIR}" --prefix facing --symbol-prefix facing_ --files 1 --externals "${FACING_DIR}/externals.txt" --no-comments
    DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_facing_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf")
  add_executable(vp2s-bozo-facing-check "${VP2S_ROOT}/tests/bozo_facing_main.cpp" "${FACING_DIR}/facing_000.cpp" "${FACING_DIR}/facing_table.cpp")
  target_include_directories(vp2s-bozo-facing-check PRIVATE "${FACING_DIR}")
  target_link_libraries(vp2s-bozo-facing-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-facing-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-facing COMMAND vp2s-bozo-facing-check)
  set(PARTICLE_CALLBACK_DIR "${CMAKE_CURRENT_BINARY_DIR}/particle-callback-reference")
  add_custom_command(OUTPUT "${PARTICLE_CALLBACK_DIR}/particle_callback_000.cpp" "${PARTICLE_CALLBACK_DIR}/particle_callback_table.cpp" "${PARTICLE_CALLBACK_DIR}/particle_callback_functions.h"
    COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_particle_callback_fixture.py" "${VP2S_BOZO_DATA}/images/mod003.elf" "${PARTICLE_CALLBACK_DIR}" --build "${VP2S_BOZO_DATA}/.."
    COMMAND $<TARGET_FILE:bozo-recomp> "${PARTICLE_CALLBACK_DIR}/fixture.elf" "${PARTICLE_CALLBACK_DIR}" --prefix particle_callback --symbol-prefix particle_callback_ --files 1 --externals "${PARTICLE_CALLBACK_DIR}/externals.txt" --no-comments
    DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_particle_callback_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod003.elf")
  add_executable(vp2s-bozo-particle-callback-check "${VP2S_ROOT}/tests/bozo_particle_callback_main.cpp" "${PARTICLE_CALLBACK_DIR}/particle_callback_000.cpp" "${PARTICLE_CALLBACK_DIR}/particle_callback_table.cpp")
  target_include_directories(vp2s-bozo-particle-callback-check PRIVATE "${PARTICLE_CALLBACK_DIR}")
  target_link_libraries(vp2s-bozo-particle-callback-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-particle-callback-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-particle-callback COMMAND vp2s-bozo-particle-callback-check)
  add_custom_command(OUTPUT "${UPDATE_POINT_DIR}/update_point_000.cpp" "${UPDATE_POINT_DIR}/update_point_table.cpp" "${UPDATE_POINT_DIR}/update_point_functions.h"
    COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_update_point_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${UPDATE_POINT_DIR}" --build "${VP2S_BOZO_DATA}/.."
    COMMAND $<TARGET_FILE:bozo-recomp> "${UPDATE_POINT_DIR}/fixture.elf" "${UPDATE_POINT_DIR}" --prefix update_point --symbol-prefix update_point_ --files 1 --externals "${UPDATE_POINT_DIR}/externals.txt" --no-comments
    DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_update_point_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf")
  add_executable(vp2s-bozo-update-point-check "${VP2S_ROOT}/tests/bozo_update_point_main.cpp" "${UPDATE_POINT_DIR}/update_point_000.cpp" "${UPDATE_POINT_DIR}/update_point_table.cpp")
  target_include_directories(vp2s-bozo-update-point-check PRIVATE "${UPDATE_POINT_DIR}")
  target_link_libraries(vp2s-bozo-update-point-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-update-point-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-update-point COMMAND vp2s-bozo-update-point-check)
  set(QUERY_POINT_DIR "${CMAKE_CURRENT_BINARY_DIR}/query-point-reference")
  add_custom_command(OUTPUT "${QUERY_POINT_DIR}/query_point_000.cpp" "${QUERY_POINT_DIR}/query_point_table.cpp" "${QUERY_POINT_DIR}/query_point_functions.h"
    COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_query_point_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${QUERY_POINT_DIR}" --build "${VP2S_BOZO_DATA}/.."
    COMMAND $<TARGET_FILE:bozo-recomp> "${QUERY_POINT_DIR}/fixture.elf" "${QUERY_POINT_DIR}" --prefix query_point --symbol-prefix query_point_ --files 1 --externals "${QUERY_POINT_DIR}/externals.txt" --no-comments
    DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_query_point_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf")
  add_executable(vp2s-bozo-query-point-check "${VP2S_ROOT}/tests/bozo_query_point_main.cpp" "${QUERY_POINT_DIR}/query_point_000.cpp" "${QUERY_POINT_DIR}/query_point_table.cpp")
  target_include_directories(vp2s-bozo-query-point-check PRIVATE "${QUERY_POINT_DIR}")
  target_link_libraries(vp2s-bozo-query-point-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-query-point-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-query-point COMMAND vp2s-bozo-query-point-check)
  set(UPDATE_LINEAR_DIR "${CMAKE_CURRENT_BINARY_DIR}/update-linear-reference")
  add_custom_command(OUTPUT "${UPDATE_LINEAR_DIR}/update_linear_000.cpp" "${UPDATE_LINEAR_DIR}/update_linear_table.cpp" "${UPDATE_LINEAR_DIR}/update_linear_functions.h"
    COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_update_linear_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${UPDATE_LINEAR_DIR}" --build "${VP2S_BOZO_DATA}/.."
    COMMAND $<TARGET_FILE:bozo-recomp> "${UPDATE_LINEAR_DIR}/fixture.elf" "${UPDATE_LINEAR_DIR}" --prefix update_linear --symbol-prefix update_linear_ --files 1 --externals "${UPDATE_LINEAR_DIR}/externals.txt" --no-comments
    DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_update_linear_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf")
  add_executable(vp2s-bozo-update-linear-check "${VP2S_ROOT}/tests/bozo_update_linear_main.cpp" "${UPDATE_LINEAR_DIR}/update_linear_000.cpp" "${UPDATE_LINEAR_DIR}/update_linear_table.cpp")
  target_include_directories(vp2s-bozo-update-linear-check PRIVATE "${UPDATE_LINEAR_DIR}")
  target_link_libraries(vp2s-bozo-update-linear-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-update-linear-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-update-linear COMMAND vp2s-bozo-update-linear-check)
  foreach(VARIANT original adapted)
    set(HERMITE_DIR "${CMAKE_CURRENT_BINARY_DIR}/hermite-reference/${VARIANT}")
    add_custom_command(OUTPUT "${HERMITE_DIR}/hermite_${VARIANT}_000.cpp" "${HERMITE_DIR}/hermite_${VARIANT}_table.cpp" "${HERMITE_DIR}/hermite_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_hermite_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${HERMITE_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
      COMMAND $<TARGET_FILE:bozo-recomp> "${HERMITE_DIR}/fixture.elf" "${HERMITE_DIR}" --prefix hermite_${VARIANT} --symbol-prefix hermite_${VARIANT}_ --files 1 --externals "${HERMITE_DIR}/externals.txt" --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_hermite_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf")
    list(APPEND HERMITE_SOURCES "${HERMITE_DIR}/hermite_${VARIANT}_000.cpp" "${HERMITE_DIR}/hermite_${VARIANT}_table.cpp")
    list(APPEND HERMITE_INCLUDES "${HERMITE_DIR}")
  endforeach()
  add_executable(vp2s-bozo-hermite-check "${VP2S_ROOT}/tests/bozo_hermite_main.cpp" ${HERMITE_SOURCES})
  target_include_directories(vp2s-bozo-hermite-check PRIVATE ${HERMITE_INCLUDES})
  target_link_libraries(vp2s-bozo-hermite-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-hermite-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-hermite COMMAND vp2s-bozo-hermite-check)
  set(INSTALL_REF "${CMAKE_CURRENT_BINARY_DIR}/graphics-install-reference")
  foreach(VARIANT original adapted)
    set(INSTALL_DIR "${INSTALL_REF}/${VARIANT}")
    set(INSTALL_PATCH_ARGS --patches "${INSTALL_DIR}/patches.txt")
    add_custom_command(OUTPUT "${INSTALL_DIR}/install_${VARIANT}_000.cpp" "${INSTALL_DIR}/install_${VARIANT}_table.cpp" "${INSTALL_DIR}/install_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_graphics_fixture.py" "${VP2S_BOZO_DATA}/images/mod001.elf" "${INSTALL_DIR}" --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
      COMMAND $<TARGET_FILE:bozo-recomp> "${INSTALL_DIR}/fixture.elf" "${INSTALL_DIR}" --prefix install_${VARIANT} --symbol-prefix install_${VARIANT}_
        --files 1 --externals "${INSTALL_DIR}/externals.txt" ${INSTALL_PATCH_ARGS} --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_graphics_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/mod001.elf")
    list(APPEND INSTALL_SOURCES "${INSTALL_DIR}/install_${VARIANT}_000.cpp" "${INSTALL_DIR}/install_${VARIANT}_table.cpp")
  endforeach()
  add_executable(vp2s-bozo-graphics-install-check "${VP2S_ROOT}/tests/bozo_graphics_install_main.cpp" ${INSTALL_SOURCES})
  target_include_directories(vp2s-bozo-graphics-install-check PRIVATE "${INSTALL_REF}/original" "${INSTALL_REF}/adapted")
  target_link_libraries(vp2s-bozo-graphics-install-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-graphics-install-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-graphics-install COMMAND vp2s-bozo-graphics-install-check)
  set(FRAME_REF "${CMAKE_CURRENT_BINARY_DIR}/frame-reference")
  foreach(VARIANT original adapted)
    set(FRAME_DIR "${FRAME_REF}/${VARIANT}")
    set(FRAME_PATCH_ARGS)
    if(VARIANT STREQUAL "adapted")
      set(FRAME_PATCH_ARGS --patches "${FRAME_DIR}/patches.txt")
    endif()
    add_custom_command(OUTPUT "${FRAME_DIR}/frame_${VARIANT}_000.cpp" "${FRAME_DIR}/frame_${VARIANT}_table.cpp" "${FRAME_DIR}/frame_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_frame_fixture.py" "${VP2S_BOZO_DATA}/images/main.elf" "${FRAME_DIR}"
        --build "${VP2S_BOZO_DATA}/.." --variant ${VARIANT}
      COMMAND $<TARGET_FILE:bozo-recomp> "${FRAME_DIR}/fixture.elf" "${FRAME_DIR}" --prefix frame_${VARIANT} --symbol-prefix frame_${VARIANT}_
        --files 1 --externals "${FRAME_DIR}/externals.txt" ${FRAME_PATCH_ARGS} --no-comments
      DEPENDS bozo-recomp "${VP2S_ROOT}/tools/vp2_bozo_frame_fixture.py" "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/main.elf")
    list(APPEND FRAME_SOURCES "${FRAME_DIR}/frame_${VARIANT}_000.cpp" "${FRAME_DIR}/frame_${VARIANT}_table.cpp")
  endforeach()
  add_executable(vp2s-bozo-frame-check "${VP2S_ROOT}/tests/bozo_frame_main.cpp" ${FRAME_SOURCES})
  target_include_directories(vp2s-bozo-frame-check PRIVATE "${FRAME_REF}/original" "${FRAME_REF}/adapted")
  target_link_libraries(vp2s-bozo-frame-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-frame-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-frame-event COMMAND vp2s-bozo-frame-check)
  set_tests_properties(vp2s-bozo-frame-event PROPERTIES TIMEOUT 30)
  set(CSI_REF "${CMAKE_CURRENT_BINARY_DIR}/csi-native-reference")
  add_custom_command(OUTPUT "${CSI_REF}/csi__iop.cpp" "${CSI_REF}/vp2_csi_image.h" "${CSI_REF}/csi.bin"
    COMMAND ${CMAKE_COMMAND} -E env "BOZO_ENGINE_ROOT=${VP2S_BOZO_ENGINE_ROOT}" ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_sound_fixture.py"
      "${VP2S_BOZO_DATA}/../extract/iop/Csi_.irx" "${CSI_REF}" --kind csi --build "${VP2S_BOZO_DATA}/.."
    DEPENDS "${VP2S_ROOT}/tools/vp2_bozo_sound_fixture.py" "${VP2S_BOZO_DATA}/../extract/iop/Csi_.irx"
      "${VP2S_BOZO_ENGINE_ROOT}/tools/native_irx/relocate.py" "${VP2S_BOZO_ENGINE_ROOT}/tools/native_irx/recompile.py")
  add_executable(vp2s-bozo-csi-check "${VP2S_ROOT}/tests/bozo_csi_main.cpp" "${CSI_REF}/csi__iop.cpp")
  target_include_directories(vp2s-bozo-csi-check PRIVATE "${CSI_REF}")
  target_link_libraries(vp2s-bozo-csi-check PRIVATE bozo_libs)
  if(MINGW)
    target_link_options(vp2s-bozo-csi-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-csi-init COMMAND vp2s-bozo-csi-check)
  set_tests_properties(vp2s-bozo-csi-init PROPERTIES TIMEOUT 10)
  add_test(NAME vp2s-bozo-csi-seed-request COMMAND vp2s-bozo-csi-check --request "${CSI_REF}/csi.bin")
  set_tests_properties(vp2s-bozo-csi-seed-request PROPERTIES TIMEOUT 10)
  set(CSD_REF "${CMAKE_CURRENT_BINARY_DIR}/csd-native-reference")
  add_custom_command(OUTPUT "${CSD_REF}/csd__iop.cpp" "${CSD_REF}/vp2_csd_image.h"
    COMMAND ${CMAKE_COMMAND} -E env "BOZO_ENGINE_ROOT=${VP2S_BOZO_ENGINE_ROOT}" ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_sound_fixture.py"
      "${VP2S_BOZO_DATA}/../extract/iop/Csd_.irx" "${CSD_REF}" --kind csd --build "${VP2S_BOZO_DATA}/.."
    DEPENDS "${VP2S_ROOT}/tools/vp2_bozo_sound_fixture.py" "${VP2S_BOZO_DATA}/../extract/iop/Csd_.irx"
      "${VP2S_BOZO_ENGINE_ROOT}/tools/native_irx/relocate.py" "${VP2S_BOZO_ENGINE_ROOT}/tools/native_irx/recompile.py")
  set(CSM_REF "${CMAKE_CURRENT_BINARY_DIR}/csm-native-reference")
  add_custom_command(OUTPUT "${CSM_REF}/csm__iop.cpp" "${CSM_REF}/vp2_csm_image.h" "${CSM_REF}/csm_timer_reference.cpp"
    COMMAND ${CMAKE_COMMAND} -E env "BOZO_ENGINE_ROOT=${VP2S_BOZO_ENGINE_ROOT}" ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_sound_fixture.py"
      "${VP2S_BOZO_DATA}/../extract/iop/Csm_.irx" "${CSM_REF}" --kind csm --build "${VP2S_BOZO_DATA}/.."
    DEPENDS "${VP2S_ROOT}/tools/vp2_bozo_sound_fixture.py" "${VP2S_BOZO_DATA}/../extract/iop/Csm_.irx"
      "${VP2S_BOZO_ENGINE_ROOT}/tools/native_irx/relocate.py" "${VP2S_BOZO_ENGINE_ROOT}/tools/native_irx/recompile.py")
  add_executable(vp2s-bozo-csm-check "${VP2S_ROOT}/tests/bozo_csm_main.cpp" "${CSM_REF}/csm__iop.cpp")
  target_include_directories(vp2s-bozo-csm-check PRIVATE "${CSM_REF}")
  target_link_libraries(vp2s-bozo-csm-check PRIVATE bozo_libs)
  if(MINGW)
    target_link_options(vp2s-bozo-csm-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-csm-init COMMAND vp2s-bozo-csm-check)
  set_tests_properties(vp2s-bozo-csm-init PROPERTIES TIMEOUT 10)
  add_executable(vp2s-bozo-csm-timer-check "${VP2S_ROOT}/tests/bozo_csm_timer_main.cpp"
    "${CSM_REF}/csm__iop.cpp" "${CSM_REF}/csm_timer_reference.cpp")
  target_link_libraries(vp2s-bozo-csm-timer-check PRIVATE bozo_libs)
  if(MINGW)
    target_link_options(vp2s-bozo-csm-timer-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-csm-timer COMMAND vp2s-bozo-csm-timer-check)
  set_tests_properties(vp2s-bozo-csm-timer PROPERTIES TIMEOUT 10)
  add_executable(vp2s-bozo-csd-check "${VP2S_ROOT}/tests/bozo_csd_main.cpp" "${CSM_REF}/csm__iop.cpp" "${CSD_REF}/csd__iop.cpp")
  target_include_directories(vp2s-bozo-csd-check PRIVATE "${CSM_REF}" "${CSD_REF}")
  target_link_libraries(vp2s-bozo-csd-check PRIVATE bozo_libs)
  if(MINGW)
    target_link_options(vp2s-bozo-csd-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-csd-init COMMAND vp2s-bozo-csd-check)
  set_tests_properties(vp2s-bozo-csd-init PROPERTIES TIMEOUT 10)
  set(SOUND_REF "${CMAKE_CURRENT_BINARY_DIR}/sound-native-reference")
  add_custom_command(OUTPUT "${SOUND_REF}/sound_device_library_iop.cpp" "${SOUND_REF}/vp2_sound_image.h"
    COMMAND ${CMAKE_COMMAND} -E env "BOZO_ENGINE_ROOT=${VP2S_BOZO_ENGINE_ROOT}" ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_sound_fixture.py"
      "${VP2S_BOZO_DATA}/../extract/iop/Sound_Device_Library.irx" "${SOUND_REF}" --build "${VP2S_BOZO_DATA}/.."
    DEPENDS "${VP2S_ROOT}/tools/vp2_bozo_sound_fixture.py" "${VP2S_BOZO_DATA}/../extract/iop/Sound_Device_Library.irx"
      "${VP2S_BOZO_ENGINE_ROOT}/tools/native_irx/relocate.py" "${VP2S_BOZO_ENGINE_ROOT}/tools/native_irx/recompile.py")
  add_executable(vp2s-bozo-sound-check "${VP2S_ROOT}/tests/bozo_sound_main.cpp" "${SOUND_REF}/sound_device_library_iop.cpp")
  target_include_directories(vp2s-bozo-sound-check PRIVATE "${SOUND_REF}")
  target_link_libraries(vp2s-bozo-sound-check PRIVATE bozo_libs)
  if(MINGW)
    target_link_options(vp2s-bozo-sound-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-sound-provider COMMAND vp2s-bozo-sound-check)
  set_tests_properties(vp2s-bozo-sound-provider PROPERTIES TIMEOUT 10)
  set(CONTROLLER_REF "${CMAKE_CURRENT_BINARY_DIR}/controller-reference")
  add_custom_command(OUTPUT "${CONTROLLER_REF}/ds2o_d_iop.cpp" "${CONTROLLER_REF}/ds2.bin" "${CONTROLLER_REF}/vp2_controller_image.h"
    COMMAND ${CMAKE_COMMAND} -E env "BOZO_ENGINE_ROOT=${VP2S_BOZO_ENGINE_ROOT}" ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_controller_fixture.py"
      "${VP2S_BOZO_DATA}/../extract/iop/ds2o_d.irx" "${CONTROLLER_REF}" --build "${VP2S_BOZO_DATA}/.."
    DEPENDS "${VP2S_ROOT}/tools/vp2_bozo_controller_fixture.py" "${VP2S_BOZO_DATA}/../extract/iop/ds2o_d.irx"
      "${VP2S_BOZO_ENGINE_ROOT}/tools/native_irx/relocate.py" "${VP2S_BOZO_ENGINE_ROOT}/tools/native_irx/recompile.py")
  add_executable(vp2s-bozo-controller-check "${VP2S_ROOT}/tests/bozo_controller_main.cpp"
    "${VP2S_ROOT}/tests/nothing_moved.cpp" native_controller.cpp native_coop.cpp native_world.cpp "${CONTROLLER_REF}/ds2o_d_iop.cpp")
  target_include_directories(vp2s-bozo-controller-check PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
  target_link_libraries(vp2s-bozo-controller-check PRIVATE bozo_libs)
  if(MINGW)
    target_link_options(vp2s-bozo-controller-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-controller-records COMMAND vp2s-bozo-controller-check "${CONTROLLER_REF}/ds2.bin")
  set_tests_properties(vp2s-bozo-controller-records PROPERTIES TIMEOUT 10)
  set(DBC_REF "${CMAKE_CURRENT_BINARY_DIR}/dbc-native-reference")
  add_custom_command(
    OUTPUT "${DBC_REF}/dbc_manager_iop.cpp" "${DBC_REF}/vp2_dbc_image.h"
    COMMAND ${CMAKE_COMMAND} -E env "BOZO_ENGINE_ROOT=${VP2S_BOZO_ENGINE_ROOT}" ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_dbc_fixture.py"
      "${VP2S_BOZO_DATA}/../extract/iop/Dbc_Manager.irx" "${DBC_REF}" --build "${VP2S_BOZO_DATA}/.."
    DEPENDS "${VP2S_ROOT}/tools/vp2_bozo_dbc_fixture.py" "${VP2S_BOZO_DATA}/../extract/iop/Dbc_Manager.irx"
      "${VP2S_BOZO_ENGINE_ROOT}/tools/native_irx/relocate.py" "${VP2S_BOZO_ENGINE_ROOT}/tools/native_irx/recompile.py")
  add_executable(vp2s-bozo-dbc-check "${VP2S_ROOT}/tests/bozo_dbc_main.cpp" "${DBC_REF}/dbc_manager_iop.cpp")
  target_include_directories(vp2s-bozo-dbc-check PRIVATE "${DBC_REF}")
  target_link_libraries(vp2s-bozo-dbc-check PRIVATE bozo_libs)
  if(MINGW)
    target_link_options(vp2s-bozo-dbc-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-dbc-init COMMAND vp2s-bozo-dbc-check)
  set_tests_properties(vp2s-bozo-dbc-init PROPERTIES TIMEOUT 10)
  add_executable(vp2s-bozo-controller-bridge-check "${VP2S_ROOT}/tests/bozo_controller_bridge.cpp"
    "${VP2S_ROOT}/tests/nothing_moved.cpp" native_controller.cpp native_coop.cpp native_world.cpp "${CONTROLLER_REF}/ds2o_d_iop.cpp" "${DBC_REF}/dbc_manager_iop.cpp")
  target_include_directories(vp2s-bozo-controller-bridge-check PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${CONTROLLER_REF}" "${DBC_REF}")
  target_link_libraries(vp2s-bozo-controller-bridge-check PRIVATE bozo_libs)
  if(MINGW)
    target_link_options(vp2s-bozo-controller-bridge-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-controller-bridge COMMAND vp2s-bozo-controller-bridge-check --connected)
  set_tests_properties(vp2s-bozo-controller-bridge PROPERTIES TIMEOUT 10)
  add_test(NAME vp2s-bozo-module-identities COMMAND vp2s-bozo-modules-check "${VP2S_BOZO_DATA}/../extract/iop")
  set(RECORD_REF "${CMAKE_CURRENT_BINARY_DIR}/timer-record-reference")
  add_custom_command(
    OUTPUT "${RECORD_REF}/timer_record_000.cpp" "${RECORD_REF}/timer_record_table.cpp" "${RECORD_REF}/timer_record_functions.h"
    COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_timer_record_fixture.py" "${VP2S_BOZO_DATA}/images/main.elf" "${RECORD_REF}" --build "${VP2S_BOZO_DATA}/.."
    COMMAND $<TARGET_FILE:bozo-recomp> "${RECORD_REF}/fixture.elf" "${RECORD_REF}" --prefix timer_record --symbol-prefix timer_record_
      --files 1 --externals "${RECORD_REF}/externals.txt" --no-comments
    DEPENDS bozo-recomp "${VP2S_BOZO_DATA}/images/main.elf" "${VP2S_ROOT}/tools/vp2_bozo_timer_record_fixture.py"
      "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_ROOT}/tools/vp2_bozo_prepare.py")
  add_executable(vp2s-bozo-timer-callback-check "${VP2S_ROOT}/tests/bozo_timer_records.cpp"
    "${RECORD_REF}/timer_record_000.cpp" "${RECORD_REF}/timer_record_table.cpp")
  target_include_directories(vp2s-bozo-timer-callback-check PRIVATE "${RECORD_REF}")
  target_link_libraries(vp2s-bozo-timer-callback-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-timer-callback-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-timer-callback-records COMMAND vp2s-bozo-timer-callback-check)
  set(TIMING_REF "${CMAKE_CURRENT_BINARY_DIR}/timing-reference")
  foreach(VARIANT original adapted)
    set(TIMING_DIR "${TIMING_REF}/${VARIANT}")
    set(TIMING_PATCH_ARGS)
    if(VARIANT STREQUAL "adapted")
      set(TIMING_PATCH_ARGS --patches "${TIMING_DIR}/patches.txt")
    endif()
    add_custom_command(
      OUTPUT "${TIMING_DIR}/timing_${VARIANT}_000.cpp" "${TIMING_DIR}/timing_${VARIANT}_table.cpp" "${TIMING_DIR}/timing_${VARIANT}_functions.h"
      COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_timing_fixture.py" "${VP2S_BOZO_DATA}/images/main.elf" "${TIMING_DIR}" --build "${VP2S_BOZO_DATA}/.."
      COMMAND $<TARGET_FILE:bozo-recomp> "${TIMING_DIR}/fixture.elf" "${TIMING_DIR}" --prefix timing_${VARIANT}
        --symbol-prefix timing_${VARIANT}_ --files 1 --externals "${TIMING_DIR}/externals.txt" ${TIMING_PATCH_ARGS} --no-comments
      DEPENDS bozo-recomp "${VP2S_BOZO_DATA}/images/main.elf" "${VP2S_ROOT}/tools/vp2_bozo_timing_fixture.py"
        "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_ROOT}/tools/vp2_bozo_prepare.py")
    list(APPEND TIMING_SOURCES "${TIMING_DIR}/timing_${VARIANT}_000.cpp" "${TIMING_DIR}/timing_${VARIANT}_table.cpp")
  endforeach()
  add_executable(vp2s-bozo-timing-check "${VP2S_ROOT}/tests/bozo_timing_main.cpp" ${TIMING_SOURCES})
  target_include_directories(vp2s-bozo-timing-check PRIVATE "${TIMING_REF}/original" "${TIMING_REF}/adapted")
  target_link_libraries(vp2s-bozo-timing-check PRIVATE bozo_runtime_core)
  if(MINGW)
    target_link_options(vp2s-bozo-timing-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-timing-prefix COMMAND vp2s-bozo-timing-check)
  set(TIMER_REF "${CMAKE_CURRENT_BINARY_DIR}/timer-reference")
  add_custom_command(
    OUTPUT "${TIMER_REF}/timer_ref_000.cpp" "${TIMER_REF}/timer_ref_table.cpp" "${TIMER_REF}/timer_ref_functions.h"
    COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tools/vp2_bozo_timer_fixture.py" "${VP2S_BOZO_DATA}/images/main.elf" "${TIMER_REF}" --build "${VP2S_BOZO_DATA}/.."
    COMMAND $<TARGET_FILE:bozo-recomp> "${TIMER_REF}/fixture.elf" "${TIMER_REF}" --prefix timer_ref --symbol-prefix timer_original_
      --files 1 --externals "${TIMER_REF}/externals.txt" --no-comments
    DEPENDS bozo-recomp "${VP2S_BOZO_DATA}/images/main.elf" "${VP2S_ROOT}/tools/vp2_bozo_timer_fixture.py"
      "${VP2S_ROOT}/tools/vp2_bozo_kernel.py" "${VP2S_ROOT}/tools/vp2_bozo_prepare.py")
  add_executable(vp2s-bozo-timer-check "${VP2S_ROOT}/tests/bozo_timer_main.cpp"
    "${TIMER_REF}/timer_ref_000.cpp" "${TIMER_REF}/timer_ref_table.cpp")
  target_include_directories(vp2s-bozo-timer-check PRIVATE "${TIMER_REF}")
  target_link_libraries(vp2s-bozo-timer-check PRIVATE vp2s_bozo_kernel)
  if(MINGW)
    target_link_options(vp2s-bozo-timer-check PRIVATE -static)
  endif()
  add_test(NAME vp2s-bozo-timer-records COMMAND vp2s-bozo-timer-check)
  add_test(NAME vp2s-bozo-kernel-signatures COMMAND ${Python3_EXECUTABLE}
    "${VP2S_ROOT}/tests/test_bozo_kernel.py" "${VP2S_BOZO_DATA}/images/main.elf")
  include("${VP2S_BOZO_DATA}/sources.cmake")
  # Decompiled routines reached only by direct calls (tools/vp2_bozo.py DECOMP_OVERRIDES): the modules regenerated with
  # their `override` externals by tools/vp2_decomp_generate.py, in a private folder beside a shared generated tree.
  # Their files replace the shared ones; their headers (and vp2_bozo_images.h) come first.
  set(VP2S_DECOMP_GENERATED "" CACHE PATH "Optional folder of modules regenerated with decomp overrides (tools/vp2_decomp_generate.py)")
  # Generated files that all begin with the same header: compiled with it once, and part of the kernel.
  function(vp2s_generated name header options)
    add_library(${name} OBJECT ${ARGN})
    target_link_libraries(${name} PRIVATE $<TARGET_PROPERTY:vp2s_bozo_kernel,LINK_LIBRARIES>)
    target_include_directories(${name} PRIVATE $<TARGET_PROPERTY:vp2s_bozo_kernel,INCLUDE_DIRECTORIES>)
    target_compile_definitions(${name} PRIVATE $<TARGET_PROPERTY:vp2s_bozo_kernel,COMPILE_DEFINITIONS>)
    # (The game rounds its own way, set while it runs: as native_math.cpp and the engine's VU0, so that no option moves maths across that.)
    target_compile_options(${name} PRIVATE ${options} -frounding-math -ffp-contract=off)
    target_precompile_headers(${name} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/${header}")
    target_sources(vp2s_bozo_kernel PRIVATE $<TARGET_OBJECTS:${name}>)
  endfunction()
  if(VP2S_DECOMP_GENERATED)
    # Whole modules lifted into that folder (tools/vp2_decomp_modules.py): built from there, not committed.
    file(GLOB _decomp_lifted CONFIGURE_DEPENDS "${VP2S_DECOMP_GENERATED}/lifted/*.cpp" "${VP2S_DECOMP_GENERATED}/pieces/*.cpp")
    if(_decomp_lifted)
      # The drafts, mostly run in tests only (their plain C++ takes their place): -Og takes 2/5 of -O3's time.
      # But the game's VU0 programs run from there always: at -O2, in a target of their own (one precompiled header each).
      set(_decomp_vu0 ${_decomp_lifted})
      list(FILTER _decomp_vu0 INCLUDE REGEX "/vu0_programs\\.cpp$")
      list(FILTER _decomp_lifted EXCLUDE REGEX "/vu0_programs\\.cpp$")
      vp2s_generated(vp2s_bozo_drafts decomp/lifted.h "-Og" ${_decomp_lifted})
      if(_decomp_vu0)
        vp2s_generated(vp2s_bozo_vu0 decomp/lifted.h "-O2" ${_decomp_vu0})
      endif()
      set_property(SOURCE decomp/install.cpp APPEND PROPERTY COMPILE_DEFINITIONS VP2S_DECOMP_MODULES)
    endif()
    # The drafts written as plain C++ (tools/vp2_decomp_clean.py), run in the drafts' place. The EE's integers wrap.
    # With the game's records as structures (tools/vp2_clean_records.py) where that step was run.
    file(GLOB _decomp_clean CONFIGURE_DEPENDS "${VP2S_DECOMP_GENERATED}/typed/*.cpp")
    if(NOT _decomp_clean)
      file(GLOB _decomp_clean CONFIGURE_DEPENDS "${VP2S_DECOMP_GENERATED}/clean/*.cpp")
    endif()
    if(_decomp_clean)
      set(VP2S_CLEAN_OPTIMIZE "-O2" CACHE STRING "How the plain C++ is optimised")
      vp2s_generated(vp2s_bozo_clean decomp/clean.h "-fwrapv;${VP2S_CLEAN_OPTIMIZE}" ${_decomp_clean})
      set_property(SOURCE decomp/install.cpp APPEND PROPERTY COMPILE_DEFINITIONS VP2S_DECOMP_CLEAN)
    endif()
    # The generator's list of the modules it regenerated: a new one reconfigures (its files replace the shared ones).
    if(EXISTS "${VP2S_DECOMP_GENERATED}/modules.txt")
      set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${VP2S_DECOMP_GENERATED}/modules.txt")
    endif()
    set(_decomp_sources)
    foreach(_source IN LISTS VP2S_BOZO_SOURCES)
      file(RELATIVE_PATH _relative "${VP2S_BOZO_DATA}/generated" "${_source}")
      if(EXISTS "${VP2S_DECOMP_GENERATED}/${_relative}")
        list(APPEND _decomp_sources "${VP2S_DECOMP_GENERATED}/${_relative}")
      else()
        list(APPEND _decomp_sources "${_source}")
      endif()
    endforeach()
    set(VP2S_BOZO_SOURCES ${_decomp_sources})
  endif()
  add_library(vp2s_bozo_game STATIC ${VP2S_BOZO_SOURCES})
  target_link_libraries(vp2s_bozo_game PUBLIC bozo_runtime_headers)
  if(VP2S_DECOMP_GENERATED)
    target_include_directories(vp2s_bozo_game BEFORE PUBLIC "${VP2S_DECOMP_GENERATED}")
  endif()
  target_include_directories(vp2s_bozo_game PUBLIC "${VP2S_BOZO_DATA}/generated")
  # -Og: about half of -O1's compile time for the ~800 generated files, a smaller program, the same speed in the game
  # (2026-12-23: CPU time of 5 scenes within 0.5 %, end states identical).
  target_compile_options(vp2s_bozo_game PRIVATE -Og -w -ffp-contract=off)
  # The recompiled code reads and writes the records moved out of guest RAM where they are (decomp/guest_access.h).
  option(VP2S_DECOMP_WIDE "Recompiled code sees the decompiled game's moved records" OFF)
  if(VP2S_DECOMP_WIDE)
    target_include_directories(vp2s_bozo_game PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_precompile_headers(vp2s_bozo_game PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/decomp/guest_access.h")
    set_property(SOURCE decomp/moved.cpp decomp/objects.cpp decomp/install.cpp APPEND PROPERTY COMPILE_DEFINITIONS VP2S_DECOMP_WIDE)
  endif()
  add_executable(vp2s-bozo-headless main.cpp "${VP2S_BUILD_ID_CPP}" "${DBC_REF}/dbc_manager_iop.cpp" "${CONTROLLER_REF}/ds2o_d_iop.cpp" "${SOUND_REF}/sound_device_library_iop.cpp" "${CSM_REF}/csm__iop.cpp" "${CSD_REF}/csd__iop.cpp" "${CSI_REF}/csi__iop.cpp")
  target_include_directories(vp2s-bozo-headless PRIVATE "${DBC_REF}" "${CONTROLLER_REF}" "${SOUND_REF}" "${CSM_REF}" "${CSD_REF}" "${CSI_REF}")
  target_link_libraries(vp2s-bozo-headless PRIVATE vp2s_bozo_game vp2s_bozo_kernel bozo_host)
  if(VP2S_ONLINE AND TARGET bozo_netplay)   # online co-op (BozoEngine 0.7.67+)
    target_link_libraries(vp2s-bozo-headless PRIVATE bozo_netplay)
    if(COMMAND bozo_add_invites)   # invite codes: wyrmyon's UDP bridge beside the program (BozoEngine 0.7.78+)
      bozo_add_invites(vp2s-bozo-headless)
    endif()
  endif()
  if(WIN32)
    target_link_libraries(vp2s-bozo-headless PRIVATE winmm)   # diagnostic profiler timer resolution
  endif()
  target_compile_definitions(vp2s-bozo-headless PRIVATE VP2S_BOZO_IMAGES="${VP2S_BOZO_DATA}/images" $<$<NOT:$<BOOL:${VP2S_ONLINE}>>:VP2S_NO_ONLINE=1>)
  if(VP2S_BOZO_GPU_TESTS)
    target_sources(vp2s-bozo-headless PRIVATE native_capture.cpp)   # PNG writer: bozo_render (engine 0.7.20+)
    target_link_libraries(vp2s-bozo-headless PRIVATE SDL3::SDL3-static bozo_render)
    target_compile_definitions(vp2s-bozo-headless PRIVATE VP2S_BOZO_CAPTURE=1)
  endif()
  if(MINGW)
    target_link_options(vp2s-bozo-headless PRIVATE -static)
  endif()
  if(VP2S_BOZO_WINDOW)
    # The same runner with a window (--window): what a player starts. A GUI program (no console window);
    # its log goes to the user folder, or to the console it was started from.
    add_executable(vp2s-bozo main.cpp "${VP2S_BUILD_ID_CPP}" "${DBC_REF}/dbc_manager_iop.cpp" "${CONTROLLER_REF}/ds2o_d_iop.cpp" "${SOUND_REF}/sound_device_library_iop.cpp" "${CSM_REF}/csm__iop.cpp" "${CSD_REF}/csd__iop.cpp" "${CSI_REF}/csi__iop.cpp")
    target_include_directories(vp2s-bozo PRIVATE "${DBC_REF}" "${CONTROLLER_REF}" "${SOUND_REF}" "${CSM_REF}" "${CSD_REF}" "${CSI_REF}")
    target_link_libraries(vp2s-bozo PRIVATE vp2s_bozo_game vp2s_bozo_kernel bozo_host bozo_app)
    if(VP2S_ONLINE AND TARGET bozo_netplay_ui)
      target_link_libraries(vp2s-bozo PRIVATE bozo_netplay_ui)
      if(COMMAND bozo_add_invites)
        bozo_add_invites(vp2s-bozo)
      endif()
    endif()
    target_compile_definitions(vp2s-bozo PRIVATE VP2S_BOZO_IMAGES="${VP2S_BOZO_DATA}/images" VP2S_BOZO_WINDOW=1 $<$<NOT:$<BOOL:${VP2S_ONLINE}>>:VP2S_NO_ONLINE=1>)
    if(WIN32)
      target_link_libraries(vp2s-bozo PRIVATE winmm)
      # The icon and version information (vp2s_bozo.rc, the icon shared with port/app).
      enable_language(RC)
      target_sources(vp2s-bozo PRIVATE vp2s_bozo.rc)
      set_source_files_properties(vp2s_bozo.rc PROPERTIES OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/vp2s_bozo.manifest")
    endif()
    if(MINGW)
      target_link_options(vp2s-bozo PRIVATE -static -mwindows)
    endif()
  endif()
  if(VP2S_BOZO_TEST_ISO)
    add_test(NAME vp2s-bozo-startup COMMAND ${Python3_EXECUTABLE}
      "${VP2S_ROOT}/tests/test_bozo_bootstrap.py" $<TARGET_FILE:vp2s-bozo-headless> "${VP2S_BOZO_TEST_ISO}")
    set_tests_properties(vp2s-bozo-startup PROPERTIES TIMEOUT 40)
  endif()
  # Game Rate 120 through the game's frame skip (issue #26), from a save state on a field map (frame 63690).
  set(VP2S_BOZO_TEST_FIELD_STATE "" CACHE FILEPATH "Optional field save state for the Game Rate 120 test")
  if(VP2S_BOZO_TEST_ISO AND VP2S_BOZO_TEST_FIELD_STATE)
    add_test(NAME vp2s-bozo-game-rate COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_bozo_game_rate.py"
      $<TARGET_FILE:vp2s-bozo-headless> "${VP2S_BOZO_TEST_ISO}" "${VP2S_BOZO_TEST_FIELD_STATE}" 63690)
    set_tests_properties(vp2s-bozo-game-rate PROPERTIES TIMEOUT 900)
  endif()
  # Online co-op (docs/COOP_DESIGN.md): a host and a guest over 127.0.0.1 in battle 0x18, from an early-game state (the
  # player's own, so a cache path): the guest's pad alone drives characters 3-4, no desync, identical end RAM.
  set(VP2S_BOZO_TEST_COOP_STATE "" CACHE FILEPATH "Optional early-game save state (forest) for the co-op battle test")
  if(VP2S_ONLINE AND VP2S_BOZO_TEST_ISO AND VP2S_BOZO_TEST_COOP_STATE)
    add_test(NAME vp2s-bozo-coop-battle COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_bozo_coop.py"
      $<TARGET_FILE:vp2s-bozo-headless> "${VP2S_BOZO_TEST_ISO}" --frames 70500 --state "${VP2S_BOZO_TEST_COOP_STATE}"
      --battle 0x18,6,0x01000300 --host-script "${VP2S_ROOT}/tests/coop/host_battle.txt"
      --guest-script "${VP2S_ROOT}/tests/coop/guest_battle.txt" --enemy-below 816 --timeout 1700)
    set_tests_properties(vp2s-bozo-coop-battle PROPERTIES TIMEOUT 1800 RUN_SERIAL TRUE)
    # Leave (user 2026-12-16: "characters go back to the host"): the guest leaves before the attacks; the host's own
    # presses of the guest's buttons must then hit (816 -> 702, as the guest's presses do while it is there).
    add_test(NAME vp2s-bozo-coop-leave COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_bozo_coop.py"
      $<TARGET_FILE:vp2s-bozo-headless> "${VP2S_BOZO_TEST_ISO}" --frames 70500 --state "${VP2S_BOZO_TEST_COOP_STATE}"
      --battle 0x18,6,0x01000300 --host-script "${VP2S_ROOT}/tests/coop/host_leave.txt" --guest-frames 68300
      --enemy-below 816 --port 7844 --timeout 1700)
    set_tests_properties(vp2s-bozo-coop-leave PROPERTIES TIMEOUT 1800 RUN_SERIAL TRUE)
    # Four players (one character each): each guest presses only its own character's button (players 2-4 =
    # characters 2-4, x / triangle / circle); the host's x presses are dropped. All four must end on the same RAM.
    # No damage check: guests' characters stand where their players leave them (no follow AI in a session), and in
    # this battle with four players the leader's step (which walks them) runs only near its end.
    add_test(NAME vp2s-bozo-coop-four COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_bozo_coop.py"
      $<TARGET_FILE:vp2s-bozo-headless> "${VP2S_BOZO_TEST_ISO}" --frames 70500 --state "${VP2S_BOZO_TEST_COOP_STATE}"
      --battle 0x18,6,0x01000300 --host-script "${VP2S_ROOT}/tests/coop/host_battle.txt" --guests 3
      --guest-script "${VP2S_ROOT}/tests/coop/guest1_four.txt" --guest-script "${VP2S_ROOT}/tests/coop/guest2_four.txt"
      --guest-script "${VP2S_ROOT}/tests/coop/guest3_four.txt" --port 7847 --timeout 1700)
    set_tests_properties(vp2s-bozo-coop-four PROPERTIES TIMEOUT 1800 RUN_SERIAL TRUE)
    # Three players, player 2 leaves before the attacks: player 3 becomes the second player (characters 3-4) from a
    # new state, its presses hit, and the host and player 3 end on the same RAM.
    add_test(NAME vp2s-bozo-coop-leave3 COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_bozo_coop.py"
      $<TARGET_FILE:vp2s-bozo-headless> "${VP2S_BOZO_TEST_ISO}" --frames 70500 --state "${VP2S_BOZO_TEST_COOP_STATE}"
      --battle 0x18,6,0x01000300 --host-script "${VP2S_ROOT}/tests/coop/host_battle.txt" --guests 2 --guest-frames 68300
      --guest-script "${VP2S_ROOT}/tests/coop/guest1_four.txt" --guest-script "${VP2S_ROOT}/tests/coop/guest_battle.txt"
      --enemy-below 816 --port 7848 --timeout 1700)
    set_tests_properties(vp2s-bozo-coop-leave3 PROPERTIES TIMEOUT 1800 RUN_SERIAL TRUE)
    # Host settings (user 2026-12-16: "sync the host to everyone"): the host alone has Foes 1 HP on; the guest uses the
    # session's (the host's), so both games bring the enemy to 1 HP and end on the same RAM. Then the same switch turned
    # on by the host during the battle: the host resyncs and both still match.
    add_test(NAME vp2s-bozo-coop-cheats COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_bozo_coop.py"
      $<TARGET_FILE:vp2s-bozo-headless> "${VP2S_BOZO_TEST_ISO}" --frames 69000 --state "${VP2S_BOZO_TEST_COOP_STATE}"
      --battle 0x18,6,0x01000300 --host-env VP2S_CHEAT_WEAK_ENEMIES=1 --enemy-below 2 --port 7849 --timeout 1700)
    set_tests_properties(vp2s-bozo-coop-cheats PROPERTIES TIMEOUT 1800 RUN_SERIAL TRUE)
    add_test(NAME vp2s-bozo-coop-cheat-change COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_bozo_coop.py"
      $<TARGET_FILE:vp2s-bozo-headless> "${VP2S_BOZO_TEST_ISO}" --frames 69000 --state "${VP2S_BOZO_TEST_COOP_STATE}"
      --battle 0x18,6,0x01000300 --host-env VP2S_TEST_WEAK_AT=68400 --enemy-below 2 --port 7850 --timeout 1700)
    set_tests_properties(vp2s-bozo-coop-cheat-change PROPERTIES TIMEOUT 1800 RUN_SERIAL TRUE)
    # Battle movement: the guest's left stick walks their own characters (3, 4); the host's stay with the leader.
    add_test(NAME vp2s-bozo-coop-move COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_bozo_coop.py"
      $<TARGET_FILE:vp2s-bozo-headless> "${VP2S_BOZO_TEST_ISO}" --frames 69000 --state "${VP2S_BOZO_TEST_COOP_STATE}"
      --battle 0x18,6,0x01000300 --guest-script "${VP2S_ROOT}/tests/coop/guest_move.txt" --units-away 250 --port 7851 --timeout 1700)
    set_tests_properties(vp2s-bozo-coop-move PROPERTIES TIMEOUT 1800 RUN_SERIAL TRUE)
  endif()
  # Field ghosts (milestone 2): the guest's stick and R1 fly their ghost away from the leader in the bench's map 13 state.
  set(VP2S_BOZO_TEST_COOP_FIELD_STATE "" CACHE FILEPATH "Optional field save state (map 13, frame 60340) for the co-op ghost test")
  if(VP2S_BOZO_TEST_ISO AND VP2S_BOZO_TEST_COOP_FIELD_STATE)
    add_test(NAME vp2s-bozo-coop-field COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_bozo_coop.py"
      $<TARGET_FILE:vp2s-bozo-headless> "${VP2S_BOZO_TEST_ISO}" --frames 61000 --state "${VP2S_BOZO_TEST_COOP_FIELD_STATE}"
      --guest-script "${VP2S_ROOT}/tests/coop/guest_field.txt" --ghost-away 400 --port 7843 --timeout 600)
    set_tests_properties(vp2s-bozo-coop-field PROPERTIES TIMEOUT 700 RUN_SERIAL TRUE)
  endif()
  # No port code may read a moved record or object in guest RAM, where only filler is left (merges from main bring such reads).
  add_test(NAME vp2s-bozo-decomp-moved-reads COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_moved_reads.py")
  # No thread may rest inside converted C++: no state could be saved then (and no co-op guest could take the host's).
  if(VP2S_BOZO_TEST_ISO AND _decomp_clean)
    add_test(NAME vp2s-bozo-decomp-kept COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_bozo_kept.py"
      $<TARGET_FILE:vp2s-bozo-headless> "${VP2S_BOZO_TEST_ISO}")
    set_tests_properties(vp2s-bozo-decomp-kept PROPERTIES TIMEOUT 500)
  endif()
  # The drafts written as plain C++ (decomp/clean.h), each against its draft on random registers and memory.
  if(VP2S_BOZO_TEST_ISO AND _decomp_clean)
    # With the methods a class really has in each slot (method_slots.txt) and the judged list, as fast checks do. In four parts.
    foreach(_part RANGE 0 3)
      add_test(NAME vp2s-bozo-decomp-prove-${_part} COMMAND vp2s-bozo-headless --iso "${VP2S_BOZO_TEST_ISO}" --frames 1)
      set_tests_properties(vp2s-bozo-decomp-prove-${_part} PROPERTIES TIMEOUT 1800
        ENVIRONMENT "VP2S_DECOMP_PROVE=8;VP2S_DECOMP_PROVE_PART=${_part}/4;VP2S_DECOMP_PROVE_SLOTS=${VP2S_DECOMP_GENERATED}/method_slots.txt;VP2S_DECOMP_PROVE_WRONG=${VP2S_ROOT}/tools/vp2_clean_wrong_methods.txt;PS2X_PAD_NO_HOST=1;PS2X_WINDOW_NO_FOCUS=1" WORKING_DIRECTORY "${VP2S_ROOT}")
    endforeach()
  endif()
  # Decompiled routines (bozo/decomp/): the differential check over 600 frames of the map 13 field state, every routine
  # called checked with no mismatch.
  if(VP2S_BOZO_TEST_ISO AND VP2S_BOZO_TEST_COOP_FIELD_STATE)
    add_test(NAME vp2s-bozo-decomp-check COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_decomp_check.py"
      $<TARGET_FILE:vp2s-bozo-headless> "${VP2S_BOZO_TEST_ISO}" --frames 60940 --state "${VP2S_BOZO_TEST_COOP_FIELD_STATE}"
      --called Frame::takeVblanks GameData::instance)
    set_tests_properties(vp2s-bozo-decomp-check PROPERTIES TIMEOUT 700)
    # The resumable routines (field step, battle frame loop): the trace check, the originals' run against the
    # decompiled one, record by record.
    add_test(NAME vp2s-bozo-decomp-trace-field COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_decomp_trace.py"
      $<TARGET_FILE:vp2s-bozo-headless> "${VP2S_BOZO_TEST_ISO}" --expect 0x3d6df0
      -- --frames 60940 --load-state "${VP2S_BOZO_TEST_COOP_FIELD_STATE}")
    set_tests_properties(vp2s-bozo-decomp-trace-field PROPERTIES TIMEOUT 2400)
    # Its wait path (a hold after a slow update): the field's rate block (game-data block 3, +198 at 687c98 in this
    # state) cleared and a 10-update hold set by the debug poke, the same in both runs; the step waits for the vblank
    # (a stop, run on at 3d6fb0) until the hold runs out.
    add_test(NAME vp2s-bozo-decomp-trace-field-wait COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_decomp_trace.py"
      $<TARGET_FILE:vp2s-bozo-headless> "${VP2S_BOZO_TEST_ISO}" --expect 0x3d6df0 0x11f5a0 --expect-pc 0x3d6fb0 0x3d6fbc
      --env "VP2S_BOZO_DEBUG_POKE=687c98:0@60420-60480,48e2ac:02020001@60420-60430,48e274:41200000@60420-60430"
      -- --frames 60600 --load-state "${VP2S_BOZO_TEST_COOP_FIELD_STATE}")
    set_tests_properties(vp2s-bozo-decomp-trace-field-wait PROPERTIES TIMEOUT 2400)
    # The leader's talk line (Leader::talk's whole path): the talk button (CROSS) pressed six times, the story's
    # no-talk word (+198 of block 3) held at 0.
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/decomp_talk_pad.txt" "60500:CROSS/4,60700:CROSS/4,60900:CROSS/4,61100:CROSS/4,61300:CROSS/4,61500:CROSS/4\n")
    add_test(NAME vp2s-bozo-decomp-trace-talk COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_decomp_trace.py"
      $<TARGET_FILE:vp2s-bozo-headless> "${VP2S_BOZO_TEST_ISO}" --expect 0x415820 0x3ed380 --expect-pc 0x4158e4
      --env "VP2S_BOZO_DEBUG_POKE=687c98:0@60450-61840"
      -- --frames 61840 --load-state "${VP2S_BOZO_TEST_COOP_FIELD_STATE}" --pad-script "${CMAKE_CURRENT_BINARY_DIR}/decomp_talk_pad.txt")
    set_tests_properties(vp2s-bozo-decomp-trace-talk PROPERTIES TIMEOUT 2400)
  endif()
  if(VP2S_BOZO_TEST_ISO AND VP2S_BOZO_TEST_COOP_MENU_STATE)
    add_test(NAME vp2s-bozo-decomp-trace-battle COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_decomp_trace.py"
      $<TARGET_FILE:vp2s-bozo-headless> "${VP2S_BOZO_TEST_ISO}" --expect 0x36c720 0x36d410
      -- --frames 64350 --load-state "${VP2S_BOZO_TEST_COOP_MENU_STATE}" --battle 0x18)
    set_tests_properties(vp2s-bozo-decomp-trace-battle PROPERTIES TIMEOUT 2400)
    # A save state in the middle of that battle, with the game's objects out of guest RAM and its routines as C++.
    add_test(NAME vp2s-bozo-decomp-state COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_state_roundtrip.py"
      $<TARGET_FILE:vp2s-bozo-headless> "${VP2S_BOZO_TEST_ISO}" --state "${VP2S_BOZO_TEST_COOP_MENU_STATE}"
      --save-at 64000 --frames 64350 -- --battle 0x18)
    set_tests_properties(vp2s-bozo-decomp-state PROPERTIES TIMEOUT 1200)
  endif()
  # Menus (user 2026-12-15): the guest opens the camp menu with SELECT and drives it alone (Equip on its own Rufus,
  # Alicia's confirm and R2 refused, Party refused); the host's DOWN and CIRCLE do nothing. Forest state, frame 63350.
  set(VP2S_BOZO_TEST_COOP_MENU_STATE "" CACHE FILEPATH "Optional forest save state (map 79, frame 63350) for the co-op menu test")
  if(VP2S_BOZO_TEST_ISO AND VP2S_BOZO_TEST_COOP_MENU_STATE)
    add_test(NAME vp2s-bozo-coop-menu COMMAND ${Python3_EXECUTABLE} "${VP2S_ROOT}/tests/test_bozo_coop.py"
      $<TARGET_FILE:vp2s-bozo-headless> "${VP2S_BOZO_TEST_ISO}" --frames 64300 --state "${VP2S_BOZO_TEST_COOP_MENU_STATE}"
      --host-script "${VP2S_ROOT}/tests/coop/host_menu.txt" --guest-script "${VP2S_ROOT}/tests/coop/guest_menu.txt"
      --menu-cursor 5 --port 7846 --timeout 900)
    set_tests_properties(vp2s-bozo-coop-menu PROPERTIES TIMEOUT 1000 RUN_SERIAL TRUE)
  endif()
endif()
