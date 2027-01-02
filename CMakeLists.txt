cmake_minimum_required(VERSION 3.24)

project(weftforge
  VERSION 0.6.0
  DESCRIPTION "WEFTFORGE - native AI game engine"
  LANGUAGES CXX)

# ---------------------------------------------------------------------------
# Global settings
# ---------------------------------------------------------------------------
# B122: vkCreateDevice call-site guard preprocesses with exact build flags.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(WF_BUILD_TESTS "Build WEFTFORGE automated tests" ON)
option(WF_WERROR "Treat compiler warnings as errors" ON)
option(WF_BUILD_EDITOR "Build the native editor (never linked into games)" ON)
option(WF_SHIPPING "Shipping build: runtime libraries + game only, no editor/tests" OFF)
# NOTE: unfinished experimental audio adapter is not included in this public snapshot.
# AICL script runtime (vendored 0.2.8 in third_party/aicl, MIT; spec
# docs/design/AICL_SUPPORT_SPEC.md A1). Default ON; OFF trims it entirely.
option(WF_ENABLE_AICL "Build vendored AICL script runtime + host bridge" ON)

# X3 (ninety-seventh cut B group): MoltenVK Vulkan->Metal
# transition layer for macOS. Default OFF; APPLE-only lookup
# below (after weftforge_graphics). Registered in
# docs/DEPENDENCIES.md (KhronosGroup/MoltenVK v1.2.11 pin,
# Apache-2.0, SHA to be recorded at owner-approved fetch).
# Never auto-downloaded: no FetchContent path exists, and
# adding one needs the owner's nod first (zero budget).
# Fetch gate: tools/mac-xcode/moltenvk/check_moltenvk.sh.
# Mac download/link/run is NOT_VERIFIED until done on a
# real Mac; native Metal RHI (X4) is the long-term route.
option(WF_ENABLE_MOLTENVK
  "Link MoltenVK (Vulkan->Metal) on macOS; local install only, never auto-downloaded" OFF)
set(WF_MOLTENVK_ROOT "" CACHE PATH
  "MoltenVK install prefix (lib/libMoltenVK.dylib); empty = probe Homebrew/vendor defaults")

if(WF_SHIPPING)
  set(WF_BUILD_EDITOR OFF CACHE BOOL "Build the native editor" FORCE)
  set(WF_BUILD_TESTS OFF CACHE BOOL "Build WEFTFORGE automated tests" FORCE)
  add_compile_definitions(WF_SHIPPING=1)
endif()
if(WF_BUILD_TESTS AND NOT WF_BUILD_EDITOR)
  message(FATAL_ERROR
    "The test suite includes editor tests; build with WF_BUILD_EDITOR=ON "
    "(development/editor presets) or WF_BUILD_TESTS=OFF (shipping preset).")
endif()

find_package(Threads REQUIRED)

# ---------------------------------------------------------------------------
# Build info (version, git revision, compiler) generated at configure time
# ---------------------------------------------------------------------------
execute_process(
  COMMAND git rev-parse --short HEAD
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  OUTPUT_VARIABLE WF_GIT_REVISION
  OUTPUT_STRIP_TRAILING_WHITESPACE
  ERROR_QUIET)
if(NOT WF_GIT_REVISION)
  set(WF_GIT_REVISION "uncommitted")
endif()

configure_file(
  ${CMAKE_SOURCE_DIR}/cmake/build_info.h.in
  ${CMAKE_BINARY_DIR}/generated/weftforge/build_info.h
  @ONLY)

# ---------------------------------------------------------------------------
# Compiler warnings
# ---------------------------------------------------------------------------
function(wf_apply_warnings target)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    if(WF_WERROR)
      target_compile_options(${target} PRIVATE -Werror)
    endif()
  elseif(MSVC)
    # /utf-8: sources are UTF-8; without it MSVC under a
    # non-UTF-8 codepage raises C4819 (error under /WX).
    # NOMINMAX: windows.h min/max macros break std::min/max.
    # _CRT_SECURE_NO_WARNINGS: test TUs read hog/gate env vars
    # with std::getenv, whose C4996 deprecation is an error
    # under /WX (Windows verify 2026-12-26); production code
    # uses _dupenv_s where it reads the environment.
    target_compile_options(${target} PRIVATE /W4 /utf-8)
    target_compile_definitions(${target} PRIVATE
      NOMINMAX _CRT_SECURE_NO_WARNINGS)
    if(WF_WERROR)
      target_compile_options(${target} PRIVATE /WX)
    endif()
  endif()
endfunction()

# Export symbols so crash diagnostics can resolve backtrace names (Linux).
function(wf_enable_backtrace_symbols target)
  if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_link_options(${target} PRIVATE -rdynamic)
    target_link_libraries(${target} PRIVATE ${CMAKE_DL_LIBS})
  endif()
endfunction()

# ---------------------------------------------------------------------------
# Core library: weftforge_core
# ---------------------------------------------------------------------------
add_library(weftforge_core STATIC
  src/core/result.cpp
  src/core/platform.cpp
  src/core/log.cpp
  src/core/time.cpp
  src/core/filesystem.cpp
  src/core/config.cpp
  src/core/event_bus.cpp
  src/core/task_scheduler.cpp
  src/core/serialization.cpp
  src/core/memory.cpp
  src/core/module_registry.cpp
  src/core/lifecycle.cpp
  src/core/perf.cpp
  src/core/allocator.cpp
  src/core/job_system.cpp
  src/core/diagnostics.cpp
  src/core/rng.cpp
  src/core/plugin.cpp
  src/core/math.cpp
  src/core/sha256.cpp
  src/core/wf_c_api.cpp
)

target_include_directories(weftforge_core PUBLIC
  ${CMAKE_SOURCE_DIR}/include
  ${CMAKE_BINARY_DIR}/generated)

target_link_libraries(weftforge_core PUBLIC Threads::Threads)
wf_apply_warnings(weftforge_core)
# Frame pointers keep the crash handler's frame chain walkable.
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(weftforge_core PRIVATE -fno-omit-frame-pointer)
endif()

# ---------------------------------------------------------------------------
# Graphics library: platform window, Vulkan RHI, renderer, scene, assets (M2)
# ---------------------------------------------------------------------------
find_package(Vulkan REQUIRED)
find_package(X11 QUIET)
find_program(WF_GLSLANG glslangValidator REQUIRED)

set(WF_SHADER_SOURCES
  shaders/triangle.vert
  shaders/triangle.frag
  shaders/pbr.vert
  shaders/pbr.frag
  shaders/shadow.vert
  shaders/shadow.frag
  shaders/ui.vert
  shaders/ui.frag
  shaders/compute_fill.comp
  shaders/skinning.comp
  shaders/depth_prepass.vert
  shaders/depth_prepass.frag
  shaders/cluster_cull.comp
  shaders/pbr_forward_plus.vert
  shaders/pbr_forward_plus.frag
  shaders/motion_vectors.vert
  shaders/motion_vectors.frag
  shaders/light_fx_bloom_down.comp
  shaders/light_fx_bloom_up.comp
  shaders/light_fx_fullscreen.vert
  shaders/light_fx_composite.frag
  shaders/light_fx_volumetric.frag)
# Debug-draw shaders are dev-only: excluded from Shipping
# so no debug SPIR-V bytes ship (WF-M6-018 G10).
if(NOT WF_SHIPPING)
  list(APPEND WF_SHADER_SOURCES
    shaders/debug_draw.vert
    shaders/debug_draw.frag)
endif()
set(WF_SHADER_SPV_DIR ${CMAKE_BINARY_DIR}/generated/shaders)
set(WF_SHADER_SPV_FILES "")
set(WF_SHADER_EMBED_ARGS "")
foreach(shader ${WF_SHADER_SOURCES})
  get_filename_component(shader_name ${shader} NAME_WE)
  get_filename_component(shader_ext ${shader} EXT)
  string(REPLACE "." "" shader_stage ${shader_ext})
  set(spv_file ${WF_SHADER_SPV_DIR}/${shader_name}_${shader_stage}.spv)
  add_custom_command(
    OUTPUT ${spv_file}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${WF_SHADER_SPV_DIR}
    COMMAND ${WF_GLSLANG} -V ${CMAKE_SOURCE_DIR}/${shader} -o ${spv_file}
    DEPENDS ${CMAKE_SOURCE_DIR}/${shader}
    COMMENT "Compiling shader ${shader}")
  list(APPEND WF_SHADER_SPV_FILES ${spv_file})
  list(APPEND WF_SHADER_EMBED_ARGS "${shader_name}_${shader_stage}=${spv_file}")
endforeach()
set(WF_SHADERS_HEADER ${CMAKE_BINARY_DIR}/generated/weftforge/shaders_embedded.h)
add_custom_command(
  OUTPUT ${WF_SHADERS_HEADER}
  COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/generated/weftforge
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/embed_shaders.py ${WF_SHADERS_HEADER} ${WF_SHADER_EMBED_ARGS}
  DEPENDS ${WF_SHADER_SPV_FILES} ${CMAKE_SOURCE_DIR}/tools/embed_shaders.py
  COMMENT "Embedding SPIR-V shaders")
add_custom_target(weftforge_shaders DEPENDS ${WF_SHADERS_HEADER})

add_library(weftforge_graphics STATIC
  src/platform/window_headless.cpp
  src/platform/window_x11.cpp
  src/platform/window_win32.cpp
  src/rhi/vulkan_backend.cpp
  src/render/renderer.cpp
  src/scene/scene.cpp
  src/assets/image_io.cpp
  src/assets/gltf_loader.cpp
  src/assets/asset_foundation.cpp
  src/render/frame_graph.cpp
  src/render/pso_cache.cpp
  src/render/frame_graph_lifetime.cpp
  src/render/quality_tier.cpp
  src/render/forward_plus.cpp
  src/render/temporal.cpp
  src/render/light_fx.cpp
)
# Debug draw implementation is excluded from Shipping builds
# (WF-M6-018 gate G10): the header provides inline no-ops
# under WF_SHIPPING, so no DebugDraw symbols are emitted.
if(NOT WF_SHIPPING)
  target_sources(weftforge_graphics PRIVATE src/render/debug_draw.cpp)
endif()
add_dependencies(weftforge_graphics weftforge_shaders)
target_include_directories(weftforge_graphics PRIVATE
  ${CMAKE_SOURCE_DIR}/third_party
  ${CMAKE_SOURCE_DIR}/third_party/stb)
target_link_libraries(weftforge_graphics PUBLIC weftforge_core Vulkan::Vulkan)
wf_apply_warnings(weftforge_graphics)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  # Third-party single-header libraries (stb) are not warning-clean.
  set_source_files_properties(src/assets/image_io.cpp PROPERTIES COMPILE_OPTIONS "-w")
endif()
if(X11_FOUND)
  target_compile_definitions(weftforge_graphics PRIVATE WF_HAVE_X11)
  target_link_libraries(weftforge_graphics PRIVATE X11::X11)
  message(STATUS "WEFTFORGE: X11 window backend enabled")
else()
  message(STATUS "WEFTFORGE: X11 not found, headless window backend only")
endif()

# X3: MoltenVK lookup (APPLE only; non-APPLE builds are
# untouched beyond the option definition above). Local
# installs only -- this block never downloads anything and
# there is deliberately no FetchContent fallback (zero
# budget; a download needs the owner's nod, see
# tools/mac-xcode/moltenvk/). find_package(Vulkan) above
# still provides headers/loader; MoltenVK is the Metal
# implementation underneath. HINTS mirror the candidate
# paths in check_moltenvk.sh so script and CMake agree.
# Found: imported target wf_moltenvk links into graphics
# and WF_HAVE_MOLTENVK=1 is defined. Not found: named
# WARNING and MoltenVK stays disabled -- never pretend it
# is enabled. Mac link/run remains NOT_VERIFIED.
if(WF_ENABLE_MOLTENVK AND NOT APPLE)
  message(WARNING
    "WF_MOLTENVK_IGNORED_NON_APPLE: WF_ENABLE_MOLTENVK=ON "
    "has no effect on non-APPLE platforms; MoltenVK not enabled")
elseif(WF_ENABLE_MOLTENVK AND APPLE)
  find_library(WF_MOLTENVK_LIBRARY
    NAMES MoltenVK libMoltenVK
    HINTS
      "${WF_MOLTENVK_ROOT}/lib"
      "${WF_MOLTENVK_ROOT}"
      "${WF_MOLTENVK_ROOT}/MoltenVK/dylib/macOS"
      "${CMAKE_SOURCE_DIR}/third_party/moltenvk-local/MoltenVK/dylib/macOS"
      "${CMAKE_SOURCE_DIR}/third_party/moltenvk-local/lib"
      /opt/homebrew/opt/molten-vk/lib
      /usr/local/opt/molten-vk/lib
      /opt/homebrew/lib
      /usr/local/lib
      "$ENV{HOME}/VulkanSDK/macOS/lib")
  find_path(WF_MOLTENVK_INCLUDE_DIR
    NAMES MoltenVK/mvk_vulkan.h
    HINTS
      "${WF_MOLTENVK_ROOT}/include"
      "${WF_MOLTENVK_ROOT}/MoltenVK/include"
      "${CMAKE_SOURCE_DIR}/third_party/moltenvk-local/MoltenVK/include"
      /opt/homebrew/opt/molten-vk/include
      /usr/local/opt/molten-vk/include
      "$ENV{HOME}/VulkanSDK/macOS/include")
  if(WF_MOLTENVK_LIBRARY)
    if(NOT TARGET wf_moltenvk)
      add_library(wf_moltenvk UNKNOWN IMPORTED)
      set_target_properties(wf_moltenvk PROPERTIES
        IMPORTED_LOCATION "${WF_MOLTENVK_LIBRARY}")
      if(WF_MOLTENVK_INCLUDE_DIR)
        set_target_properties(wf_moltenvk PROPERTIES
          INTERFACE_INCLUDE_DIRECTORIES
            "${WF_MOLTENVK_INCLUDE_DIR}")
      endif()
    endif()
    target_link_libraries(weftforge_graphics PUBLIC wf_moltenvk)
    target_compile_definitions(weftforge_graphics
      PUBLIC WF_HAVE_MOLTENVK=1)
    message(STATUS
      "WEFTFORGE: MoltenVK enabled (X3): ${WF_MOLTENVK_LIBRARY} "
      "(Mac link/run NOT_VERIFIED until built and run on a real Mac)")
  else()
    message(WARNING
      "WF_MOLTENVK_NOT_FOUND: WF_ENABLE_MOLTENVK=ON but no "
      "libMoltenVK found (probed WF_MOLTENVK_ROOT, "
      "third_party/moltenvk-local, Homebrew molten-vk, "
      "~/VulkanSDK). MoltenVK stays DISABLED; nothing was "
      "downloaded. Owner-approved fetch: "
      "tools/mac-xcode/moltenvk/check_moltenvk.sh "
      "--fetch --owner-approved (see docs/DEPENDENCIES.md X3).")
  endif()
endif()

add_executable(weftforge_viewer apps/viewer/main.cpp)
target_link_libraries(weftforge_viewer PRIVATE weftforge_graphics)
wf_apply_warnings(weftforge_viewer)
wf_enable_backtrace_symbols(weftforge_viewer)

# ---------------------------------------------------------------------------
# World runtime library: coordinates, instances, time, persistence,
# partition/streaming (ADR-0011). Runtime library: depends only on core
# (plus vendored nlohmann/json for save files); never links editor code.
# ---------------------------------------------------------------------------
add_library(weftforge_world STATIC
  src/world/world_coord.cpp
  src/world/world_instance.cpp
  src/world/time_system.cpp
  src/world/world_save.cpp
  src/world/partition.cpp
  src/world/observatory.cpp
  src/world/teleport.cpp
  src/world/teleport_service.cpp
  src/world/heightfield_landing.cpp
)
target_include_directories(weftforge_world PRIVATE ${CMAKE_SOURCE_DIR}/third_party)
target_link_libraries(weftforge_world PUBLIC weftforge_core)
wf_apply_warnings(weftforge_world)

# ---------------------------------------------------------------------------
# Physics library: WEFT WORLD PHYSICS (M5, ADR-0012). Runtime library:
# depends on the world runtime only; never links editor or graphics.
# WF-M5-001 ships the architecture skeleton (registries, region
# reconciliation, fixed-step driver, snapshots); dynamics land in
# WF-M5-002..005.
# ---------------------------------------------------------------------------
add_library(weftforge_physics STATIC
  src/physics/physics_region.cpp
  src/physics/physics_world.cpp
  src/physics/fixed_step_driver.cpp
  src/physics/solver_settings.cpp
  src/physics/collision_shape.cpp
  src/physics/convex_hull.cpp
  src/physics/shape_registry.cpp
  src/physics/broadphase.cpp
  src/physics/production_broadphase.cpp
  src/physics/narrowphase.cpp
  src/physics/narrowphase_convex.cpp
  src/physics/rigid_solver.cpp
  src/physics/teleport_adapter.cpp
  src/physics/landing_validation.cpp
  src/physics/weft_body.cpp
  src/physics/physics_save_format.cpp
  src/physics/physics_save.cpp
  src/physics/physics_debug.cpp
  src/physics/physics_observatory.cpp
  src/physics/physics_benchmark.cpp
)

add_executable(wfphys_dump apps/wfphys_dump/main.cpp)
target_link_libraries(wfphys_dump PRIVATE weftforge_physics)
wf_apply_warnings(wfphys_dump)

# Crash fault-injection child for WF-M5-008 P3 (design S8): the
# persistence tests kill it mid-save and verify the surviving
# save. Test tool only; not part of any shipped package.
add_executable(wf_save_crash_child apps/save_crash_child/main.cpp)
target_link_libraries(wf_save_crash_child PRIVATE weftforge_physics)
wf_apply_warnings(wf_save_crash_child)

add_executable(wf_save_seed apps/save_seed/main.cpp)
target_link_libraries(wf_save_seed PRIVATE weftforge_physics)
wf_apply_warnings(wf_save_seed)
target_link_libraries(weftforge_physics PUBLIC weftforge_world)
wf_apply_warnings(weftforge_physics)
# Determinism contract (ADR-0012 s.4): FP contraction must not change
# results between build machines of the same target.
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(weftforge_physics PRIVATE -ffp-contract=off)
endif()

# ---------------------------------------------------------------------------
# World render library: WEFT FAR HORIZON projection of world chunks into
# the scene/RHI renderer (WF-M4-006). Runtime library; never links editor.
# ---------------------------------------------------------------------------
add_library(weftforge_world_render STATIC
  src/render/far_horizon.cpp
)
target_link_libraries(weftforge_world_render PUBLIC weftforge_graphics weftforge_world)
wf_apply_warnings(weftforge_world_render)

add_executable(weftforge_world_viewer apps/world/main.cpp)
target_link_libraries(weftforge_world_viewer PRIVATE weftforge_world_render)
wf_apply_warnings(weftforge_world_viewer)
wf_enable_backtrace_symbols(weftforge_world_viewer)

# ---------------------------------------------------------------------------
# Game runtime library (WF-M4-008): native game UI, ESC menu, layered
# world/UI presentation. Links runtime libraries only; the editor is
# never part of this dependency graph.
# ---------------------------------------------------------------------------
add_library(weftforge_runtime STATIC
  src/runtime/ui_font.cpp
  src/runtime/ui_renderer.cpp
  src/runtime/game_ui.cpp
  src/runtime/gamepad_linux.cpp
  src/runtime/layered_presenter.cpp
)
target_include_directories(weftforge_runtime PRIVATE ${CMAKE_SOURCE_DIR}/third_party)
target_link_libraries(weftforge_runtime PUBLIC weftforge_world_render weftforge_physics)
wf_apply_warnings(weftforge_runtime)

add_executable(weftforge_game apps/game/main.cpp)
target_link_libraries(weftforge_game PRIVATE weftforge_runtime)
wf_apply_warnings(weftforge_game)
wf_enable_backtrace_symbols(weftforge_game)

# ---------------------------------------------------------------------------
# Framework library (WF-M7-001): shared interface contract freeze for
# M7 (assets/input/save/observatory-accounting/template-metadata
# versioned contracts + template manifest validation). Depends on
# core only; every M7 line negotiates against these contracts.
# ---------------------------------------------------------------------------
add_library(weftforge_framework STATIC
  src/framework/contract.cpp
  src/framework/logic.cpp
  src/framework/ui_foundation.cpp
  src/framework/ui_ledger.cpp
  src/framework/template_infra.cpp
  src/framework/animation.cpp
  src/framework/foot_ik.cpp
  src/framework/vehicle_core.cpp
  src/framework/agent_bridge.cpp
  src/framework/audio.cpp
  src/framework/text_layout.cpp
  src/framework/racing.cpp
  src/framework/tuning_ui.cpp
  src/framework/rpg.cpp
  src/framework/physics2d.cpp
  src/framework/platformer2d.cpp
  src/framework/arpg.cpp
  src/framework/full3d.cpp
  src/framework/galvn.cpp
  src/framework/galvn_present.cpp
  src/framework/fpstps.cpp
  src/framework/rtstd.cpp
  src/framework/skin_render.cpp
  src/framework/gpu_skeletal.cpp
  src/framework/minimap_lease.cpp
)
target_link_libraries(weftforge_framework PUBLIC weftforge_core)
wf_apply_warnings(weftforge_framework)

# AICL runtime + bridge (A1). Vendored sources compile without project warnings.
if(WF_ENABLE_AICL)
  add_library(weftforge_aicl STATIC
    third_party/aicl/util.cpp
    third_party/aicl/lexer.cpp
    third_party/aicl/parser.cpp
    third_party/aicl/compiler.cpp
    third_party/aicl/vm.cpp
    third_party/aicl/stdlib.cpp
    third_party/aicl/ai.cpp
    src/framework/aicl_runtime.cpp
  )
  target_include_directories(weftforge_aicl PUBLIC ${CMAKE_SOURCE_DIR}/include)
  target_include_directories(weftforge_aicl PRIVATE ${CMAKE_SOURCE_DIR}/third_party/aicl)
  target_link_libraries(weftforge_aicl PUBLIC weftforge_framework Threads::Threads)
  target_compile_definitions(weftforge_aicl PUBLIC WF_ENABLE_AICL=1)
  if(MSVC)
    # Vendored sources carry UTF-8 literals and use std::max;
    # without /utf-8 + NOMINMAX they fail under a non-UTF-8
    # codepage / windows.h macros (Windows verify 2026-12-26).
    # Warnings stay off for third-party code (no /W4 /WX here).
    target_compile_options(weftforge_aicl PRIVATE /utf-8)
    target_compile_definitions(weftforge_aicl PRIVATE
      NOMINMAX _CRT_SECURE_NO_WARNINGS)
  endif()
endif()


# Shipping package: assembles build/package from the game binary and
# runs the shipping audit (allowlist, sensitive-string scan, editor
# symbol audit, SHA-256 manifest). Packaging fails if the audit does.
add_custom_target(shipping_package
  COMMAND ${CMAKE_COMMAND} -E env python3 ${CMAKE_SOURCE_DIR}/tools/package_shipping.py
          --binary $<TARGET_FILE:weftforge_game>
          --out ${CMAKE_BINARY_DIR}/package
          --license ${CMAKE_SOURCE_DIR}/LICENSE
  DEPENDS weftforge_game
  COMMENT "Assembling and auditing the Shipping package")

# ---------------------------------------------------------------------------
# Editor UI library: Dear ImGui (ADR-0008). Editor-only; game targets never
# link this. Third-party sources compile without project warnings.
# ---------------------------------------------------------------------------
if(WF_BUILD_EDITOR)
add_library(weftforge_imgui STATIC
  third_party/imgui/imgui.cpp
  third_party/imgui/imgui_draw.cpp
  third_party/imgui/imgui_tables.cpp
  third_party/imgui/imgui_widgets.cpp
)
target_include_directories(weftforge_imgui PUBLIC ${CMAKE_SOURCE_DIR}/third_party/imgui)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(weftforge_imgui PRIVATE -w)
endif()

# ---------------------------------------------------------------------------
# Editor core library: document model, commands, persistence, scene builder
# (ADR-0007/0009). Editor-only; runtime libraries never link this.
# ---------------------------------------------------------------------------
add_library(weftforge_editor_core STATIC
  src/editor/id.cpp
  src/editor/document.cpp
  src/editor/commands.cpp
  src/editor/document_io.cpp
  src/editor/scene_builder.cpp
  src/editor/project.cpp
  src/editor/asset_library.cpp
)
target_include_directories(weftforge_editor_core PRIVATE ${CMAKE_SOURCE_DIR}/third_party)
target_link_libraries(weftforge_editor_core PUBLIC weftforge_graphics)
wf_apply_warnings(weftforge_editor_core)

# ---------------------------------------------------------------------------
# Editor application library + binary (M3 phase 2). Editor-only; game
# targets never link this (ADR-0007 build isolation).
# ---------------------------------------------------------------------------
add_library(weftforge_editor STATIC
  src/editor/ui_context.cpp
  src/editor/ui_renderer.cpp
  src/editor/editor_app.cpp
  src/editor/script_runner.cpp
  src/editor/minimap.cpp
  src/editor/minimap_panel.cpp
  src/editor/minimap_teleport.cpp
  src/editor/physics_panel.cpp
  src/editor/physics_panel_ui.cpp
)
# The editor hosts live worlds (minimap demo drives a real
# PhysicsWorld + TeleportService); physics is engine public API
# (ADR-0007 layering: Editor -> Engine Public API). Shipping
# never links the editor library, so isolation is unaffected.
target_link_libraries(weftforge_editor PUBLIC weftforge_editor_core weftforge_imgui weftforge_world weftforge_physics)
wf_apply_warnings(weftforge_editor)
# One-hundred-seventh cut B group: Windows reverify4
# (2026-12-27) died in src/editor/
# editor_app.cpp with fatal error C1128 (COFF section
# count over the format limit) after the editor panel
# headers grew that TU; MSVC itself names /bigobj as
# the remedy. Applied MSVC-only and editor-target-only:
# every TU in this library includes the same panel
# header family, so the next TU would hit the same
# limit one reverify cycle later, while /bigobj
# changes no codegen semantics (only the object-file
# section-count format). Linux/GNU/Clang builds are
# untouched. Splitting editor_app.cpp was rejected for
# this debt fix: it is a large refactor of a 4k-line TU
# with its own regression surface, whereas the limit
# is a file-format ceiling, not a code defect.
# Windows remains NOT_VERIFIED until the fifth
# Windows reverify runs this configuration.
if(MSVC)
  target_compile_options(weftforge_editor PRIVATE /bigobj)
endif()
# Eighty-ninth cut B group: Mac Cocoa window backend
# first step. The Objective-C++ NSWindow +
# CAMetalLayer source registers only on APPLE and is
# never compiled elsewhere; the platform-independent
# data layer (editor_cocoa_window89.h) is header-only.
# Compilation on a real Mac is NOT_VERIFIED (the
# preparation VM has no Mac/Xcode); static check in
# tools/editor-cocoa89/verify_cocoa89.py.
# Ninetieth cut B group wiring: the same .mm defines
# the wf::Window bridge factory create_window routes
# WindowBackend::Cocoa to on APPLE (registered by the
# editor app for --cocoa; editor_cocoa_wiring90.h).
# No new source file; registration stays APPLE-only.
if(APPLE)
  enable_language(OBJCXX)
  target_sources(weftforge_editor PRIVATE
    src/editor/cocoa_window.mm)
  set_source_files_properties(src/editor/cocoa_window.mm
    PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
  target_link_libraries(weftforge_editor PUBLIC
    "-framework Cocoa" "-framework QuartzCore"
    "-framework Metal")
endif()

add_executable(weftforge_editor_app apps/editor/main.cpp)
set_target_properties(weftforge_editor_app PROPERTIES OUTPUT_NAME weftforge_editor)
target_link_libraries(weftforge_editor_app PRIVATE weftforge_editor)
wf_apply_warnings(weftforge_editor_app)
wf_enable_backtrace_symbols(weftforge_editor_app)
endif()  # WF_BUILD_EDITOR

# ---------------------------------------------------------------------------
# Smoke application and benchmark tool
# ---------------------------------------------------------------------------
add_executable(weftforge_smoke apps/smoke/main.cpp)
target_link_libraries(weftforge_smoke PRIVATE weftforge_core)
wf_apply_warnings(weftforge_smoke)
wf_enable_backtrace_symbols(weftforge_smoke)

# Win32 acceptance program (WF-M6-021 stage 6): scripted
# real-window lifecycle + rendering evidence on the Windows
# node; prints a named refusal off Windows.
add_executable(weftforge_win32_acceptance apps/win32_acceptance/main.cpp)
target_link_libraries(weftforge_win32_acceptance PRIVATE weftforge_graphics)
wf_apply_warnings(weftforge_win32_acceptance)
wf_enable_backtrace_symbols(weftforge_win32_acceptance)

# TD-04I performance-gate evidence runner (WF-M6-022).
add_executable(weftforge_td04i_evidence apps/td04i_evidence/main.cpp)
target_link_libraries(weftforge_td04i_evidence PRIVATE weftforge_physics)
wf_apply_warnings(weftforge_td04i_evidence)
wf_enable_backtrace_symbols(weftforge_td04i_evidence)

add_executable(weftforge_bench apps/bench/main.cpp)
target_link_libraries(weftforge_bench PRIVATE weftforge_core weftforge_physics)
target_include_directories(weftforge_bench PRIVATE ${CMAKE_SOURCE_DIR})
wf_apply_warnings(weftforge_bench)
wf_enable_backtrace_symbols(weftforge_bench)

# ---------------------------------------------------------------------------
# Tests (Catch2 v3.7.1 amalgamated, ADR-0005; test-only dependency)
# ---------------------------------------------------------------------------
if(WF_BUILD_TESTS)
  enable_testing()

  add_library(weftforge_catch2 STATIC third_party/catch2/catch_amalgamated.cpp)
  target_include_directories(weftforge_catch2 PUBLIC ${CMAKE_SOURCE_DIR}/third_party/catch2)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_catch2 PRIVATE -w)
  endif()

  add_executable(weftforge_tests
    tests/test_main.cpp
    tests/test_platform.cpp
    tests/test_time.cpp
    tests/test_filesystem_config.cpp
    tests/test_event_task.cpp
    tests/test_resource_serialization.cpp
    tests/test_module_lifecycle.cpp
    tests/test_perf.cpp
    tests/test_allocator.cpp
    tests/test_job_system.cpp
    tests/test_diagnostics.cpp
    tests/test_rng.cpp
    tests/test_plugin.cpp
    tests/test_integration_m1.cpp
    tests/test_math.cpp
    tests/test_window.cpp
    tests/test_rhi.cpp
    tests/test_render.cpp
    tests/test_gltf.cpp
    tests/test_editor_ui.cpp
    tests/test_gpu_allocator.cpp
    tests/test_editor_core.cpp
  tests/test_color.cpp
  tests/test_mipmaps.cpp
    tests/test_editor_app.cpp
    tests/test_world_coord.cpp
    tests/test_world_time.cpp
    tests/test_world_save.cpp
    tests/test_partition.cpp
    tests/test_streaming.cpp
    tests/test_far_horizon.cpp
    tests/test_observatory.cpp
    tests/test_game_ui.cpp
    tests/test_world_acceptance.cpp
    tests/test_teleport_design.cpp
    tests/test_teleport_service.cpp
    tests/test_teleport_physics_adapter.cpp
    tests/test_teleport_landing_validation.cpp
    tests/test_teleport_velocity.cpp
    tests/test_editor_minimap.cpp
    tests/test_minimap_teleport.cpp
    tests/test_minimap_layer_isolation.cpp
    tests/test_physics_skeleton.cpp
  tests/test_physics_shapes.cpp
    tests/test_physics_hull_parallel.cpp
    tests/test_m6_stage1.cpp
    tests/test_m6_stage2.cpp
    tests/test_m6_stage3.cpp
    tests/test_m6_stage4.cpp
    tests/test_m6_stage5.cpp
    tests/test_power_loss_equivalent.cpp
    tests/test_physics_broadphase_design.cpp
    tests/test_physics_broadphase_production.cpp
    tests/test_physics_narrowphase.cpp
    tests/test_physics_narrowphase_convex.cpp
    tests/test_physics_solver.cpp
    tests/test_physics_region.cpp
    tests/test_physics_body.cpp
    tests/test_teleport_character.cpp
    tests/test_physics_persistence_format.cpp
    tests/test_physics_persistence_save.cpp
    tests/test_physics_persistence_p3.cpp
    tests/test_physics_observatory.cpp
    tests/test_physics_observatory_p3.cpp
    tests/test_physics_panel.cpp
    tests/test_m5_integration.cpp
    tests/test_framework_contract.cpp
    tests/test_framework_integration.cpp
    tests/test_framework_logic_ui.cpp
    tests/test_framework_batch3.cpp
    tests/test_framework_evidence.cpp
    tests/test_framework_batch4.cpp
    tests/test_framework_batch5.cpp
    tests/test_framework_batch6.cpp
    tests/test_framework_batch7.cpp
    tests/test_framework_batch8.cpp
    tests/test_framework_batch9.cpp
    tests/test_framework_batch10.cpp
    tests/test_framework_batch11.cpp
    tests/test_framework_batch12.cpp
    tests/test_framework_batch13.cpp
    tests/test_framework_batch14.cpp
    tests/test_framework_batch15.cpp
    tests/test_framework_batch16.cpp
    tests/test_framework_batch17.cpp
    tests/test_framework_batch18.cpp
    tests/test_framework_batch19.cpp
    tests/test_framework_batch20.cpp
    tests/test_framework_batch21.cpp
    tests/test_framework_batch22.cpp
    tests/test_framework_batch23.cpp
    tests/test_framework_batch24.cpp
    tests/test_framework_batch25.cpp
    tests/test_framework_batch26.cpp
    tests/test_framework_batch27.cpp
    tests/test_framework_batch28.cpp
    tests/test_framework_batch29.cpp
    tests/test_framework_batch30.cpp
    tests/test_framework_batch31.cpp
    tests/test_framework_batch32.cpp
    tests/test_framework_batch33.cpp
    tests/test_framework_batch34.cpp
    tests/test_framework_batch35.cpp
    tests/test_framework_batch36.cpp
    tests/test_framework_batch37.cpp
    tests/test_framework_batch38.cpp
    tests/test_framework_batch39.cpp
    tests/test_framework_batch40.cpp
    tests/test_framework_batch41.cpp
    tests/test_framework_batch42.cpp
    tests/test_framework_batch43.cpp
    tests/test_framework_batch44.cpp
    tests/test_framework_batch45.cpp
    tests/test_framework_batch46.cpp
    tests/test_framework_batch47.cpp
    tests/test_framework_batch48.cpp
    tests/test_framework_batch49.cpp
    tests/test_framework_batch50.cpp
    tests/test_framework_batch53.cpp
    tests/test_framework_batch54.cpp
    tests/test_framework_batch55.cpp
    tests/test_framework_batch56.cpp
    tests/test_framework_batch57.cpp
    tests/test_framework_batch58.cpp
    tests/test_framework_batch59.cpp
    tests/test_framework_batch60.cpp
    tests/test_framework_batch61.cpp
    tests/test_framework_batch62.cpp
    tests/test_framework_batch63.cpp
    tests/test_framework_batch64.cpp
    tests/test_framework_batch65.cpp
    tests/test_framework_batch66.cpp
    tests/test_framework_batch67.cpp
    tests/test_framework_batch68.cpp
    tests/test_framework_batch69.cpp
    tests/test_framework_batch70.cpp
    tests/test_framework_batch71.cpp
    tests/test_framework_batch72.cpp
    tests/test_framework_batch73.cpp
    tests/test_framework_batch74.cpp
    tests/test_framework_batch75.cpp
    tests/test_framework_batch76.cpp
    tests/test_framework_batch77.cpp
    tests/test_framework_batch78.cpp
    tests/test_framework_batch79.cpp
    tests/test_framework_batch80.cpp
    tests/test_framework_batch81.cpp
    tests/test_a1_persistence.cpp
    tests/test_a2_weight_normalization.cpp
    tests/test_a3_foot_ik.cpp
    tests/test_a7_a8.cpp
    tests/test_a6_null_audio.cpp
    tests/test_a11_vehicle_core.cpp
    tests/test_v1_software.cpp
    tests/test_csm_drs.cpp
    tests/test_terrain_collision.cpp
    tests/test_world_streaming.cpp
    tests/test_integration_slice.cpp
    tests/test_audio_node_graph.cpp
    tests/test_cloth_rope.cpp
    tests/test_replication.cpp
    tests/test_animation_ext.cpp
    tests/test_pcg_graph.cpp
    tests/test_material_graph.cpp
    tests/test_ai_behavior.cpp
    tests/test_save_versioning.cpp
    tests/test_input_actions.cpp
    tests/test_localization_accessibility.cpp
    tests/test_weather.cpp
    tests/test_shallow_water.cpp
    tests/test_destruction.cpp
    tests/test_vehicle_dynamics.cpp
    tests/test_integration_slice2.cpp
    tests/test_editor_core_ext.cpp
    tests/test_asset_pipeline.cpp
    tests/test_import_parsers.cpp
    tests/test_animation_clip.cpp
    tests/test_software_render.cpp
    tests/test_profiler_telemetry.cpp
    tests/test_gameplay_data.cpp
    tests/test_ecs_parallel.cpp
    tests/test_script_vm.cpp
    tests/test_ui_layout_widgets.cpp
    tests/test_font_raster.cpp
    tests/test_ui_glyph_hud.cpp
    tests/test_main_menu_composite.cpp
    tests/test_replay_photo.cpp
    tests/test_resource_manager.cpp
    tests/test_resource_file_io.cpp
    tests/test_ecosystem.cpp
    tests/test_building.cpp
    tests/test_movement_fishing.cpp
    tests/test_survival_schedule.cpp
    tests/test_integration_slice3.cpp
    tests/test_terrain_gen.cpp
    tests/test_terrain_software_render.cpp
    tests/test_spatial_audio.cpp
    tests/test_profile_settings.cpp
    tests/test_udp_transport.cpp
    tests/test_frame_graph_plan.cpp
    tests/test_shader_stages.cpp
    tests/test_m8_m11_advance.cpp
    tests/test_m8_m11_advance2.cpp
    tests/test_m8_m11_advance3.cpp
    tests/test_m8_m11_advance4.cpp
    tests/test_m8_m11_advance5.cpp
    tests/test_m8_m11_advance6.cpp
    tests/test_m8_m11_advance7.cpp
    tests/test_m8_m11_advance8.cpp
    tests/test_m8_m11_advance9.cpp
    tests/test_terrain_vulkan.cpp
    tests/test_aicl_host.cpp
  )
  target_link_libraries(weftforge_tests PRIVATE weftforge_core weftforge_graphics weftforge_world weftforge_physics weftforge_world_render weftforge_runtime weftforge_framework weftforge_editor_core weftforge_editor weftforge_imgui weftforge_catch2)
  if(WF_ENABLE_AICL)
    target_sources(weftforge_tests PRIVATE tests/test_aicl_runtime.cpp tests/test_aicl_hot_reload.cpp tests/test_aicl_console.cpp tests/test_m8_m11_advance10.cpp tests/test_m8_m11_advance11.cpp tests/test_m8_m11_advance12.cpp tests/test_m8_m11_advance13.cpp tests/test_m8_m11_advance14.cpp tests/test_m8_m11_advance15.cpp)
    target_link_libraries(weftforge_tests PRIVATE weftforge_aicl)
  endif()
  # advance16 test carries its own main (also runs under
  # ThreadSanitizer), so it is a separate executable, never
  # linked into the Catch2 weftforge_tests binary.
  add_executable(weftforge_advance16_tests
    tests/test_m8_m11_advance16.cpp)
  target_include_directories(weftforge_advance16_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  find_package(Threads REQUIRED)
  target_link_libraries(weftforge_advance16_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance16_tests)
  add_test(NAME weftforge_advance16_tests
    COMMAND weftforge_advance16_tests)
  # advance17 test likewise carries its own main (also
  # runs under ThreadSanitizer for the cancellable pool).
  add_executable(weftforge_advance17_tests
    tests/test_m8_m11_advance17.cpp)
  target_include_directories(weftforge_advance17_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance17_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance17_tests)
  add_test(NAME weftforge_advance17_tests
    COMMAND weftforge_advance17_tests)
  # advance18 test likewise carries its own main (also
  # runs under ThreadSanitizer for the progress pool).
  add_executable(weftforge_advance18_tests
    tests/test_m8_m11_advance18.cpp)
  target_include_directories(weftforge_advance18_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance18_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance18_tests)
  add_test(NAME weftforge_advance18_tests
    COMMAND weftforge_advance18_tests)
  # advance19 test likewise carries its own main (also
  # runs under ThreadSanitizer for the progress stream).
  add_executable(weftforge_advance19_tests
    tests/test_m8_m11_advance19.cpp)
  target_include_directories(weftforge_advance19_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance19_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance19_tests)
  add_test(NAME weftforge_advance19_tests
    COMMAND weftforge_advance19_tests)
  # advance20 test likewise carries its own main (also
  # runs under ThreadSanitizer for the snapshot batch).
  add_executable(weftforge_advance20_tests
    tests/test_m8_m11_advance20.cpp)
  target_include_directories(weftforge_advance20_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance20_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance20_tests)
  add_test(NAME weftforge_advance20_tests
    COMMAND weftforge_advance20_tests)
  # advance21 test likewise carries its own main (also
  # runs under ThreadSanitizer for the multi-worker
  # batch determinism check).
  add_executable(weftforge_advance21_tests
    tests/test_m8_m11_advance21.cpp)
  target_include_directories(weftforge_advance21_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance21_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance21_tests)
  add_test(NAME weftforge_advance21_tests
    COMMAND weftforge_advance21_tests)
  # advance22 test likewise carries its own main.
  add_executable(weftforge_advance22_tests
    tests/test_m8_m11_advance22.cpp)
  target_include_directories(weftforge_advance22_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance22_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance22_tests)
  add_test(NAME weftforge_advance22_tests
    COMMAND weftforge_advance22_tests)
  # advance23 test likewise carries its own main (also
  # runs under ThreadSanitizer for the verdict gate).
  add_executable(weftforge_advance23_tests
    tests/test_m8_m11_advance23.cpp)
  target_include_directories(weftforge_advance23_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance23_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance23_tests)
  add_test(NAME weftforge_advance23_tests
    COMMAND weftforge_advance23_tests)
  # advance23 demo tools (header-only data layer; the
  # AICL demo links the vendored runtime when enabled).
  add_executable(m9_regression_dry_demo
    tools/m9_regression_dry_demo.cpp)
  target_include_directories(m9_regression_dry_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_regression_dry_demo PRIVATE
    Threads::Threads)
  wf_apply_warnings(m9_regression_dry_demo)
  add_executable(m10_svg_batch_verify_demo
    tools/m10_svg_batch_verify_demo.cpp)
  target_include_directories(m10_svg_batch_verify_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m10_svg_batch_verify_demo PRIVATE
    Threads::Threads)
  wf_apply_warnings(m10_svg_batch_verify_demo)
  add_executable(m11_verdict_thread_batch_demo
    tools/m11_verdict_thread_batch_demo.cpp)
  target_include_directories(m11_verdict_thread_batch_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m11_verdict_thread_batch_demo PRIVATE
    Threads::Threads)
  wf_apply_warnings(m11_verdict_thread_batch_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_panel_batch_cursor_demo
      tools/aicl_panel_batch_cursor_demo.cpp)
    target_include_directories(aicl_panel_batch_cursor_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_panel_batch_cursor_demo PRIVATE
      weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_panel_batch_cursor_demo)
  endif()
  # advance24 test likewise carries its own main (also
  # runs under ThreadSanitizer for the merged snapshot).
  add_executable(weftforge_advance24_tests
    tests/test_m8_m11_advance24.cpp)
  target_include_directories(weftforge_advance24_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance24_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance24_tests)
  add_test(NAME weftforge_advance24_tests
    COMMAND weftforge_advance24_tests)
  # advance24 demo tools (header-only data layer; the
  # AICL demo links the vendored runtime when enabled).
  add_executable(m9_regression_spotcheck_demo
    tools/m9_regression_spotcheck_demo.cpp)
  target_include_directories(m9_regression_spotcheck_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_regression_spotcheck_demo PRIVATE
    Threads::Threads)
  wf_apply_warnings(m9_regression_spotcheck_demo)
  add_executable(m10_svg_batch_chain_demo
    tools/m10_svg_batch_chain_demo.cpp)
  target_include_directories(m10_svg_batch_chain_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m10_svg_batch_chain_demo PRIVATE
    Threads::Threads)
  wf_apply_warnings(m10_svg_batch_chain_demo)
  add_executable(m11_verdict_progress_merged_demo
    tools/m11_verdict_progress_merged_demo.cpp)
  target_include_directories(m11_verdict_progress_merged_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m11_verdict_progress_merged_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m11_verdict_progress_merged_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_panel_error_detail_demo
      tools/aicl_panel_error_detail_demo.cpp)
    target_include_directories(aicl_panel_error_detail_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_panel_error_detail_demo PRIVATE
      weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_panel_error_detail_demo)
  endif()
  # advance25 test likewise carries its own main (also
  # runs under ThreadSanitizer for the console render).
  add_executable(weftforge_advance25_tests
    tests/test_m8_m11_advance25.cpp)
  target_include_directories(weftforge_advance25_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance25_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance25_tests)
  add_test(NAME weftforge_advance25_tests
    COMMAND weftforge_advance25_tests)
  # advance25 demo tools (header-only data layer; the
  # AICL demo links the vendored runtime when enabled).
  add_executable(m9_camera_spotcheck_demo
    tools/m9_camera_spotcheck_demo.cpp)
  target_include_directories(m9_camera_spotcheck_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_camera_spotcheck_demo PRIVATE
    Threads::Threads)
  wf_apply_warnings(m9_camera_spotcheck_demo)
  add_executable(m10_svg_batch_index_recovery_demo
    tools/m10_svg_batch_index_recovery_demo.cpp)
  target_include_directories(
    m10_svg_batch_index_recovery_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m10_svg_batch_index_recovery_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m10_svg_batch_index_recovery_demo)
  add_executable(m11_verdict_progress_console_demo
    tools/m11_verdict_progress_console_demo.cpp)
  target_include_directories(
    m11_verdict_progress_console_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m11_verdict_progress_console_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m11_verdict_progress_console_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_panel_enter_toggle_demo
      tools/aicl_panel_enter_toggle_demo.cpp)
    target_include_directories(aicl_panel_enter_toggle_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_panel_enter_toggle_demo PRIVATE
      weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_panel_enter_toggle_demo)
  endif()
  # advance26 test likewise carries its own main (also
  # runs under ThreadSanitizer for the report render).
  add_executable(weftforge_advance26_tests
    tests/test_m8_m11_advance26.cpp)
  target_include_directories(weftforge_advance26_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance26_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance26_tests)
  add_test(NAME weftforge_advance26_tests
    COMMAND weftforge_advance26_tests)
  # advance26 demo tools (header-only data layer; the
  # AICL demo links the vendored runtime when enabled).
  add_executable(m9_camera_fresh_rerender_demo
    tools/m9_camera_fresh_rerender_demo.cpp)
  target_include_directories(m9_camera_fresh_rerender_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_camera_fresh_rerender_demo PRIVATE
    Threads::Threads)
  wf_apply_warnings(m9_camera_fresh_rerender_demo)
  add_executable(m10_svg_batch_tamper_localization_demo
    tools/m10_svg_batch_tamper_localization_demo.cpp)
  target_include_directories(
    m10_svg_batch_tamper_localization_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m10_svg_batch_tamper_localization_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m10_svg_batch_tamper_localization_demo)
  add_executable(m11_verdict_progress_determinism_report_demo
    tools/m11_verdict_progress_determinism_report_demo.cpp)
  target_include_directories(
    m11_verdict_progress_determinism_report_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m11_verdict_progress_determinism_report_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m11_verdict_progress_determinism_report_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_panel_enter_poll_sequence_demo
      tools/aicl_panel_enter_poll_sequence_demo.cpp)
    target_include_directories(
      aicl_panel_enter_poll_sequence_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_panel_enter_poll_sequence_demo
      PRIVATE weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_panel_enter_poll_sequence_demo)
  endif()
  # advance27 test likewise carries its own main (also
  # runs under ThreadSanitizer for the report render).
  add_executable(weftforge_advance27_tests
    tests/test_m8_m11_advance27.cpp)
  target_include_directories(weftforge_advance27_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance27_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance27_tests)
  add_test(NAME weftforge_advance27_tests
    COMMAND weftforge_advance27_tests)
  # advance27 demo tools (header-only data layer; the
  # AICL demo links the vendored runtime when enabled).
  add_executable(m9_fresh_camera_regression_demo
    tools/m9_fresh_camera_regression_demo.cpp)
  target_include_directories(m9_fresh_camera_regression_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_fresh_camera_regression_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m9_fresh_camera_regression_demo)
  add_executable(m10_svg_batch_tamper_audit_json_demo
    tools/m10_svg_batch_tamper_audit_json_demo.cpp)
  target_include_directories(
    m10_svg_batch_tamper_audit_json_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m10_svg_batch_tamper_audit_json_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m10_svg_batch_tamper_audit_json_demo)
  add_executable(m11_deterministic_report_demo
    tools/m11_deterministic_report_demo.cpp)
  target_include_directories(m11_deterministic_report_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m11_deterministic_report_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m11_deterministic_report_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_panel_expansion_diff_demo
      tools/aicl_panel_expansion_diff_demo.cpp)
    target_include_directories(aicl_panel_expansion_diff_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_panel_expansion_diff_demo
      PRIVATE weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_panel_expansion_diff_demo)
  endif()
  # advance28 test likewise carries its own main
  # (pure data/text layer, no threads of its own).
  add_executable(weftforge_advance28_tests
    tests/test_m8_m11_advance28.cpp)
  target_include_directories(weftforge_advance28_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance28_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance28_tests)
  add_test(NAME weftforge_advance28_tests
    COMMAND weftforge_advance28_tests)
  # advance28 demo tools (header-only data layer; the
  # AICL marker demo is pure data, no vendored runtime).
  add_executable(m9_four_category_dry_batch_demo
    tools/m9_four_category_dry_batch_demo.cpp)
  target_include_directories(m9_four_category_dry_batch_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_four_category_dry_batch_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m9_four_category_dry_batch_demo)
  add_executable(m10_svg_batch_audit_index_cross_check_demo
    tools/m10_svg_batch_audit_index_cross_check_demo.cpp)
  target_include_directories(
    m10_svg_batch_audit_index_cross_check_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m10_svg_batch_audit_index_cross_check_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m10_svg_batch_audit_index_cross_check_demo)
  add_executable(aicl_panel_expanded_marker_demo
    tools/aicl_panel_expanded_marker_demo.cpp)
  target_include_directories(aicl_panel_expanded_marker_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(aicl_panel_expanded_marker_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(aicl_panel_expanded_marker_demo)
  add_executable(m11_deterministic_dual_text_demo
    tools/m11_deterministic_dual_text_demo.cpp)
  target_include_directories(m11_deterministic_dual_text_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m11_deterministic_dual_text_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m11_deterministic_dual_text_demo)
  # advance29 test likewise carries its own main
  # (pure data/text layer, no threads of its own).
  add_executable(weftforge_advance29_tests
    tests/test_m8_m11_advance29.cpp)
  target_include_directories(weftforge_advance29_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance29_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance29_tests)
  add_test(NAME weftforge_advance29_tests
    COMMAND weftforge_advance29_tests)
  # advance29 demo tools (header-only data layer; the
  # M9 demo runs a real ffmpeg encode, the AICL demo
  # links the vendored runtime when enabled).
  add_executable(m9_dry_batch_rotate_encode_demo
    tools/m9_dry_batch_rotate_encode_demo.cpp)
  target_include_directories(m9_dry_batch_rotate_encode_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_dry_batch_rotate_encode_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m9_dry_batch_rotate_encode_demo)
  add_executable(m10_audit_cross_check_chain_demo
    tools/m10_audit_cross_check_chain_demo.cpp)
  target_include_directories(
    m10_audit_cross_check_chain_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m10_audit_cross_check_chain_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m10_audit_cross_check_chain_demo)
  add_executable(m11_dual_text_thread_batch_demo
    tools/m11_dual_text_thread_batch_demo.cpp)
  target_include_directories(m11_dual_text_thread_batch_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m11_dual_text_thread_batch_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m11_dual_text_thread_batch_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_expanded_marker_poll_sequence_demo
      tools/aicl_expanded_marker_poll_sequence_demo.cpp)
    target_include_directories(
      aicl_expanded_marker_poll_sequence_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(
      aicl_expanded_marker_poll_sequence_demo
      PRIVATE weftforge_aicl Threads::Threads)
    wf_apply_warnings(
      aicl_expanded_marker_poll_sequence_demo)
  endif()
  # advance30 test likewise carries its own main
  # (pure data/text layer, no threads of its own).
  add_executable(weftforge_advance30_tests
    tests/test_m8_m11_advance30.cpp)
  target_include_directories(weftforge_advance30_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance30_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance30_tests)
  add_test(NAME weftforge_advance30_tests
    COMMAND weftforge_advance30_tests)
  # advance30 demo tools (header-only data layer; the
  # M9 demo runs a real ffmpeg encode, the AICL demo
  # links the vendored runtime when enabled).
  add_executable(m9_rotate_camera_encode_demo
    tools/m9_rotate_camera_encode_demo.cpp)
  target_include_directories(m9_rotate_camera_encode_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_rotate_camera_encode_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m9_rotate_camera_encode_demo)
  add_executable(m10_batch_two_tamper_localize_demo
    tools/m10_batch_two_tamper_localize_demo.cpp)
  target_include_directories(
    m10_batch_two_tamper_localize_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m10_batch_two_tamper_localize_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m10_batch_two_tamper_localize_demo)
  add_executable(m11_dual_text_progress_stream_demo
    tools/m11_dual_text_progress_stream_demo.cpp)
  target_include_directories(
    m11_dual_text_progress_stream_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m11_dual_text_progress_stream_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m11_dual_text_progress_stream_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_marker_keyboard_nav_demo
      tools/aicl_marker_keyboard_nav_demo.cpp)
    target_include_directories(aicl_marker_keyboard_nav_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_marker_keyboard_nav_demo
      PRIVATE weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_marker_keyboard_nav_demo)
  endif()
  # advance31 test likewise carries its own main
  # (pure data/text layer, no threads of its own).
  add_executable(weftforge_advance31_tests
    tests/test_m8_m11_advance31.cpp)
  target_include_directories(weftforge_advance31_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance31_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance31_tests)
  add_test(NAME weftforge_advance31_tests
    COMMAND weftforge_advance31_tests)
  # advance31 demo tools (header-only data layer; the
  # M9 demo runs a real ffmpeg encode, the AICL demo
  # links the vendored runtime when enabled).
  add_executable(m9_rotate_beach_encode_demo
    tools/m9_rotate_beach_encode_demo.cpp)
  target_include_directories(m9_rotate_beach_encode_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_rotate_beach_encode_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m9_rotate_beach_encode_demo)
  add_executable(m10_batch_two_tamper_audit_json_demo
    tools/m10_batch_two_tamper_audit_json_demo.cpp)
  target_include_directories(
    m10_batch_two_tamper_audit_json_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m10_batch_two_tamper_audit_json_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m10_batch_two_tamper_audit_json_demo)
  add_executable(m11_progress_stream_hash_chain_demo
    tools/m11_progress_stream_hash_chain_demo.cpp)
  target_include_directories(
    m11_progress_stream_hash_chain_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m11_progress_stream_hash_chain_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m11_progress_stream_hash_chain_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_nav_detail_merged_demo
      tools/aicl_nav_detail_merged_demo.cpp)
    target_include_directories(aicl_nav_detail_merged_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_nav_detail_merged_demo
      PRIVATE weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_nav_detail_merged_demo)
  endif()
  # advance32 test likewise carries its own main
  # (pure data/text layer, no threads of its own).
  add_executable(weftforge_advance32_tests
    tests/test_m8_m11_advance32.cpp)
  target_include_directories(weftforge_advance32_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance32_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance32_tests)
  add_test(NAME weftforge_advance32_tests
    COMMAND weftforge_advance32_tests)
  # advance32 demo tools (header-only data layer; the
  # M9 demo runs a real ffmpeg encode, the AICL demo
  # links the vendored runtime when enabled).
  add_executable(m9_rotate_fresh_encode_demo
    tools/m9_rotate_fresh_encode_demo.cpp)
  target_include_directories(m9_rotate_fresh_encode_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_rotate_fresh_encode_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m9_rotate_fresh_encode_demo)
  add_executable(m10_multi_localized_audit_cross_check_demo
    tools/m10_multi_localized_audit_cross_check_demo.cpp)
  target_include_directories(
    m10_multi_localized_audit_cross_check_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m10_multi_localized_audit_cross_check_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m10_multi_localized_audit_cross_check_demo)
  add_executable(m11_hash_chain_console_verify_demo
    tools/m11_hash_chain_console_verify_demo.cpp)
  target_include_directories(
    m11_hash_chain_console_verify_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m11_hash_chain_console_verify_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m11_hash_chain_console_verify_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_nav_detail_merged_prune_demo
      tools/aicl_nav_detail_merged_prune_demo.cpp)
    target_include_directories(
      aicl_nav_detail_merged_prune_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_nav_detail_merged_prune_demo
      PRIVATE weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_nav_detail_merged_prune_demo)
  endif()
  # advance33 test likewise carries its own main
  # (pure data/text layer, no threads of its own).
  add_executable(weftforge_advance33_tests
    tests/test_m8_m11_advance33.cpp)
  target_include_directories(weftforge_advance33_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance33_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance33_tests)
  add_test(NAME weftforge_advance33_tests
    COMMAND weftforge_advance33_tests)
  # advance33 demo tools (header-only data layer; the
  # M9 demo runs a real ffmpeg encode, the AICL demo
  # links the vendored runtime when enabled).
  add_executable(m9_rotate2_synthetic_encode_demo
    tools/m9_rotate2_synthetic_encode_demo.cpp)
  target_include_directories(m9_rotate2_synthetic_encode_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_rotate2_synthetic_encode_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m9_rotate2_synthetic_encode_demo)
  add_executable(m10_cross_check_batch_chain_demo
    tools/m10_cross_check_batch_chain_demo.cpp)
  target_include_directories(
    m10_cross_check_batch_chain_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m10_cross_check_batch_chain_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m10_cross_check_batch_chain_demo)
  add_executable(m11_chain_deterministic_merged_demo
    tools/m11_chain_deterministic_merged_demo.cpp)
  target_include_directories(
    m11_chain_deterministic_merged_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m11_chain_deterministic_merged_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m11_chain_deterministic_merged_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_detail_diff_event_merge_demo
      tools/aicl_detail_diff_event_merge_demo.cpp)
    target_include_directories(
      aicl_detail_diff_event_merge_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_detail_diff_event_merge_demo
      PRIVATE weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_detail_diff_event_merge_demo)
  endif()
  # advance34 test likewise carries its own main
  # (pure data/text layer, no threads of its own).
  add_executable(weftforge_advance34_tests
    tests/test_m8_m11_advance34.cpp)
  target_include_directories(weftforge_advance34_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance34_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance34_tests)
  add_test(NAME weftforge_advance34_tests
    COMMAND weftforge_advance34_tests)
  # advance34 demo tools (header-only data layer; the
  # M9 demo runs a real ffmpeg encode, the AICL demo
  # links the vendored runtime when enabled).
  add_executable(m9_rotate2_camera_encode_demo
    tools/m9_rotate2_camera_encode_demo.cpp)
  target_include_directories(m9_rotate2_camera_encode_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_rotate2_camera_encode_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m9_rotate2_camera_encode_demo)
  add_executable(m10_full_chain_multi_localized_demo
    tools/m10_full_chain_multi_localized_demo.cpp)
  target_include_directories(
    m10_full_chain_multi_localized_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m10_full_chain_multi_localized_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m10_full_chain_multi_localized_demo)
  add_executable(m11_merged_chain_console_report_demo
    tools/m11_merged_chain_console_report_demo.cpp)
  target_include_directories(
    m11_merged_chain_console_report_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m11_merged_chain_console_report_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m11_merged_chain_console_report_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_event_merge_text_sequence_demo
      tools/aicl_event_merge_text_sequence_demo.cpp)
    target_include_directories(
      aicl_event_merge_text_sequence_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_event_merge_text_sequence_demo
      PRIVATE weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_event_merge_text_sequence_demo)
  endif()
  # advance35 test likewise carries its own main
  # (pure data/text layer, no threads of its own).
  add_executable(weftforge_advance35_tests
    tests/test_m8_m11_advance35.cpp)
  target_include_directories(weftforge_advance35_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance35_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance35_tests)
  add_test(NAME weftforge_advance35_tests
    COMMAND weftforge_advance35_tests)
  # advance35 demo tools (header-only data layer; the
  # M9 demo runs a real ffmpeg encode, the AICL demo
  # links the vendored runtime when enabled).
  add_executable(m9_rotate2_beach_encode_demo
    tools/m9_rotate2_beach_encode_demo.cpp)
  target_include_directories(m9_rotate2_beach_encode_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_rotate2_beach_encode_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m9_rotate2_beach_encode_demo)
  add_executable(m10_multi3_audit_cross_check_demo
    tools/m10_multi3_audit_cross_check_demo.cpp)
  target_include_directories(
    m10_multi3_audit_cross_check_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m10_multi3_audit_cross_check_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m10_multi3_audit_cross_check_demo)
  add_executable(m11_merged_report_chain_full_verify_demo
    tools/m11_merged_report_chain_full_verify_demo.cpp)
  target_include_directories(
    m11_merged_report_chain_full_verify_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m11_merged_report_chain_full_verify_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m11_merged_report_chain_full_verify_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_text_sequence_diff_cross_demo
      tools/aicl_text_sequence_diff_cross_demo.cpp)
    target_include_directories(
      aicl_text_sequence_diff_cross_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_text_sequence_diff_cross_demo
      PRIVATE weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_text_sequence_diff_cross_demo)
  endif()
  # advance36 test likewise carries its own main
  # (pure data/text layer, no threads of its own).
  add_executable(weftforge_advance36_tests
    tests/test_m8_m11_advance36.cpp)
  target_include_directories(weftforge_advance36_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance36_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance36_tests)
  add_test(NAME weftforge_advance36_tests
    COMMAND weftforge_advance36_tests)
  # advance36 demo tools (header-only data layer; the
  # M9 demo runs a real ffmpeg encode, the AICL demo
  # links the vendored runtime when enabled).
  add_executable(m9_rotate2_fresh_encode_demo
    tools/m9_rotate2_fresh_encode_demo.cpp)
  target_include_directories(m9_rotate2_fresh_encode_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_rotate2_fresh_encode_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m9_rotate2_fresh_encode_demo)
  add_executable(m10_multi3_cross_fullchain_demo
    tools/m10_multi3_cross_fullchain_demo.cpp)
  target_include_directories(
    m10_multi3_cross_fullchain_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m10_multi3_cross_fullchain_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m10_multi3_cross_fullchain_demo)
  add_executable(m11_full_verify_console_merged_report_demo
    tools/m11_full_verify_console_merged_report_demo.cpp)
  target_include_directories(
    m11_full_verify_console_merged_report_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m11_full_verify_console_merged_report_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m11_full_verify_console_merged_report_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_cross_event_text_merge_demo
      tools/aicl_cross_event_text_merge_demo.cpp)
    target_include_directories(
      aicl_cross_event_text_merge_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_cross_event_text_merge_demo
      PRIVATE weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_cross_event_text_merge_demo)
  endif()
  # advance37 test likewise carries its own main
  # (pure data/text layer, no threads of its own).
  add_executable(weftforge_advance37_tests
    tests/test_m8_m11_advance37.cpp)
  target_include_directories(weftforge_advance37_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance37_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance37_tests)
  add_test(NAME weftforge_advance37_tests
    COMMAND weftforge_advance37_tests)
  # advance37 demo tools (header-only data layer; the
  # M9 demo runs a real ffmpeg encode, the AICL demo
  # links the vendored runtime when enabled).
  add_executable(m9_rotate3_synthetic_encode_demo
    tools/m9_rotate3_synthetic_encode_demo.cpp)
  target_include_directories(m9_rotate3_synthetic_encode_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_rotate3_synthetic_encode_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m9_rotate3_synthetic_encode_demo)
  add_executable(m10_multi3_fullchain_audit_json_demo
    tools/m10_multi3_fullchain_audit_json_demo.cpp)
  target_include_directories(
    m10_multi3_fullchain_audit_json_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m10_multi3_fullchain_audit_json_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m10_multi3_fullchain_audit_json_demo)
  add_executable(m11_merged_report_hash_chain_tail_demo
    tools/m11_merged_report_hash_chain_tail_demo.cpp)
  target_include_directories(
    m11_merged_report_hash_chain_tail_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m11_merged_report_hash_chain_tail_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m11_merged_report_hash_chain_tail_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_merged_text_nav_sequence_demo
      tools/aicl_merged_text_nav_sequence_demo.cpp)
    target_include_directories(
      aicl_merged_text_nav_sequence_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_merged_text_nav_sequence_demo
      PRIVATE weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_merged_text_nav_sequence_demo)
  endif()
  # advance38 test likewise carries its own main
  # (pure data/text layer, no threads of its own).
  add_executable(weftforge_advance38_tests
    tests/test_m8_m11_advance38.cpp)
  target_include_directories(weftforge_advance38_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance38_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance38_tests)
  add_test(NAME weftforge_advance38_tests
    COMMAND weftforge_advance38_tests)
  # advance38 demo tools (header-only data layer; the
  # M9 demo runs a real ffmpeg encode, the AICL demo
  # links the vendored runtime when enabled).
  add_executable(m9_rotate3_camera_encode_demo
    tools/m9_rotate3_camera_encode_demo.cpp)
  target_include_directories(m9_rotate3_camera_encode_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_rotate3_camera_encode_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m9_rotate3_camera_encode_demo)
  add_executable(m10_multi3_batch_export_index_demo
    tools/m10_multi3_batch_export_index_demo.cpp)
  target_include_directories(
    m10_multi3_batch_export_index_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m10_multi3_batch_export_index_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m10_multi3_batch_export_index_demo)
  add_executable(m11_chain_tail_console_merge_demo
    tools/m11_chain_tail_console_merge_demo.cpp)
  target_include_directories(
    m11_chain_tail_console_merge_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m11_chain_tail_console_merge_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m11_chain_tail_console_merge_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_nav_sequence_detail_merge_demo
      tools/aicl_nav_sequence_detail_merge_demo.cpp)
    target_include_directories(
      aicl_nav_sequence_detail_merge_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_nav_sequence_detail_merge_demo
      PRIVATE weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_nav_sequence_detail_merge_demo)
  endif()
  # advance39 test likewise carries its own main
  # (pure data/text layer, no threads of its own).
  add_executable(weftforge_advance39_tests
    tests/test_m8_m11_advance39.cpp)
  target_include_directories(weftforge_advance39_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance39_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance39_tests)
  add_test(NAME weftforge_advance39_tests
    COMMAND weftforge_advance39_tests)
  # advance39 demo tools (header-only data layer; the
  # M9 demo runs a real ffmpeg encode, the AICL demo
  # links the vendored runtime when enabled).
  add_executable(m9_rotate3_beach_encode_demo
    tools/m9_rotate3_beach_encode_demo.cpp)
  target_include_directories(m9_rotate3_beach_encode_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_rotate3_beach_encode_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m9_rotate3_beach_encode_demo)
  add_executable(m10_multi3_audit_export_cross_demo
    tools/m10_multi3_audit_export_cross_demo.cpp)
  target_include_directories(
    m10_multi3_audit_export_cross_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m10_multi3_audit_export_cross_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m10_multi3_audit_export_cross_demo)
  add_executable(m11_console_merge_chain_full_demo
    tools/m11_console_merge_chain_full_demo.cpp)
  target_include_directories(
    m11_console_merge_chain_full_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m11_console_merge_chain_full_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m11_console_merge_chain_full_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_detail_merge_event_text_demo
      tools/aicl_detail_merge_event_text_demo.cpp)
    target_include_directories(
      aicl_detail_merge_event_text_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_detail_merge_event_text_demo
      PRIVATE weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_detail_merge_event_text_demo)
  endif()
  # advance40 test likewise carries its own main
  # (pure data/text layer, no threads of its own).
  add_executable(weftforge_advance40_tests
    tests/test_m8_m11_advance40.cpp)
  target_include_directories(weftforge_advance40_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance40_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance40_tests)
  add_test(NAME weftforge_advance40_tests
    COMMAND weftforge_advance40_tests)
  # advance40 demo tools (header-only data layer; the
  # M9 demo runs a real ffmpeg encode, the AICL demo
  # links the vendored runtime when enabled).
  add_executable(m9_rotate3_fresh_encode_demo
    tools/m9_rotate3_fresh_encode_demo.cpp)
  target_include_directories(m9_rotate3_fresh_encode_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_rotate3_fresh_encode_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m9_rotate3_fresh_encode_demo)
  add_executable(m10_multi3_batch_index_cross_demo
    tools/m10_multi3_batch_index_cross_demo.cpp)
  target_include_directories(
    m10_multi3_batch_index_cross_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m10_multi3_batch_index_cross_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m10_multi3_batch_index_cross_demo)
  add_executable(m11_chain_full_deterministic_tail_demo
    tools/m11_chain_full_deterministic_tail_demo.cpp)
  target_include_directories(
    m11_chain_full_deterministic_tail_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m11_chain_full_deterministic_tail_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m11_chain_full_deterministic_tail_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_event_text_nav_merge_demo
      tools/aicl_event_text_nav_merge_demo.cpp)
    target_include_directories(
      aicl_event_text_nav_merge_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_event_text_nav_merge_demo
      PRIVATE weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_event_text_nav_merge_demo)
  endif()
  # advance41 tests likewise carry their own mains
  # (pure data/text layers; M11 demo uses real threads).
  add_executable(weftforge_advance41_m9m10_tests
    tests/test_m8_m11_advance41_m9m10.cpp)
  target_include_directories(weftforge_advance41_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance41_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance41_m9m10_tests)
  add_test(NAME weftforge_advance41_m9m10_tests
    COMMAND weftforge_advance41_m9m10_tests)
  add_executable(weftforge_advance41_aicl_m11_tests
    tests/test_m8_m11_advance41_aicl_m11.cpp)
  target_include_directories(weftforge_advance41_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance41_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance41_aicl_m11_tests)
  add_test(NAME weftforge_advance41_aicl_m11_tests
    COMMAND weftforge_advance41_aicl_m11_tests)
  # advance41 demo tools (header-only data layer; the
  # M9 demo runs a real ffmpeg encode, the AICL demo
  # links the vendored runtime when enabled).
  add_executable(m9_rotate4_synthetic_encode_demo
    tools/m9_rotate4_synthetic_encode_demo.cpp)
  target_include_directories(m9_rotate4_synthetic_encode_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_rotate4_synthetic_encode_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m9_rotate4_synthetic_encode_demo)
  add_executable(m10_twenty_stage_audit_export_chain_demo
    tools/m10_twenty_stage_audit_export_chain_demo.cpp)
  target_include_directories(
    m10_twenty_stage_audit_export_chain_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m10_twenty_stage_audit_export_chain_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m10_twenty_stage_audit_export_chain_demo)
  add_executable(m11_tail_console_merged_report_demo
    tools/m11_tail_console_merged_report_demo.cpp)
  target_include_directories(
    m11_tail_console_merged_report_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m11_tail_console_merged_report_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m11_tail_console_merged_report_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_nav_merge_detail_expand_verify_demo
      tools/aicl_nav_merge_detail_expand_verify_demo.cpp)
    target_include_directories(
      aicl_nav_merge_detail_expand_verify_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_nav_merge_detail_expand_verify_demo
      PRIVATE weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_nav_merge_detail_expand_verify_demo)
  endif()
  # advance42 tests likewise carry their own mains
  # (pure data/text layers; M11 demo uses real threads).
  add_executable(weftforge_advance42_m9m10_tests
    tests/test_m8_m11_advance42_m9m10.cpp)
  target_include_directories(weftforge_advance42_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance42_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance42_m9m10_tests)
  add_test(NAME weftforge_advance42_m9m10_tests
    COMMAND weftforge_advance42_m9m10_tests)
  add_executable(weftforge_advance42_aicl_m11_tests
    tests/test_m8_m11_advance42_aicl_m11.cpp)
  target_include_directories(weftforge_advance42_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance42_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance42_aicl_m11_tests)
  add_test(NAME weftforge_advance42_aicl_m11_tests
    COMMAND weftforge_advance42_aicl_m11_tests)
  # advance42 demo tools (header-only data layer; the
  # M9 demo runs a real ffmpeg encode, the AICL demo
  # links the vendored runtime when enabled).
  add_executable(m9_rotate4_camera_encode_demo
    tools/m9_rotate4_camera_encode_demo.cpp)
  target_include_directories(m9_rotate4_camera_encode_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_rotate4_camera_encode_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m9_rotate4_camera_encode_demo)
  add_executable(m10_twentytwo_stage_batch_index_export_demo
    tools/m10_twentytwo_stage_batch_index_export_demo.cpp)
  target_include_directories(
    m10_twentytwo_stage_batch_index_export_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m10_twentytwo_stage_batch_index_export_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m10_twentytwo_stage_batch_index_export_demo)
  add_executable(m11_console_merge_chain_tail_verify_demo
    tools/m11_console_merge_chain_tail_verify_demo.cpp)
  target_include_directories(
    m11_console_merge_chain_tail_verify_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m11_console_merge_chain_tail_verify_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m11_console_merge_chain_tail_verify_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_detail_verify_event_text_merge_demo
      tools/aicl_detail_verify_event_text_merge_demo.cpp)
    target_include_directories(
      aicl_detail_verify_event_text_merge_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_detail_verify_event_text_merge_demo
      PRIVATE weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_detail_verify_event_text_merge_demo)
  endif()
  # advance43 tests likewise carry their own mains
  # (pure data/text layers; M11 demo uses real threads).
  add_executable(weftforge_advance43_m9m10_tests
    tests/test_m8_m11_advance43_m9m10.cpp)
  target_include_directories(weftforge_advance43_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance43_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance43_m9m10_tests)
  add_test(NAME weftforge_advance43_m9m10_tests
    COMMAND weftforge_advance43_m9m10_tests)
  add_executable(weftforge_advance43_aicl_m11_tests
    tests/test_m8_m11_advance43_aicl_m11.cpp)
  target_include_directories(weftforge_advance43_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance43_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance43_aicl_m11_tests)
  add_test(NAME weftforge_advance43_aicl_m11_tests
    COMMAND weftforge_advance43_aicl_m11_tests)
  # advance43 demo tools (header-only data layer; the
  # M9 demo runs a real ffmpeg encode, the AICL demo
  # links the vendored runtime when enabled).
  add_executable(m9_rotate4_beach_encode_demo
    tools/m9_rotate4_beach_encode_demo.cpp)
  target_include_directories(m9_rotate4_beach_encode_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_rotate4_beach_encode_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m9_rotate4_beach_encode_demo)
  add_executable(m10_twentyfour_stage_audit_chain_export_demo
    tools/m10_twentyfour_stage_audit_chain_export_demo.cpp)
  target_include_directories(
    m10_twentyfour_stage_audit_chain_export_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m10_twentyfour_stage_audit_chain_export_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m10_twentyfour_stage_audit_chain_export_demo)
  add_executable(m11_chain_tail_deterministic_merged_demo
    tools/m11_chain_tail_deterministic_merged_demo.cpp)
  target_include_directories(
    m11_chain_tail_deterministic_merged_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m11_chain_tail_deterministic_merged_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m11_chain_tail_deterministic_merged_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_event_merge_nav_detail_verify_demo
      tools/aicl_event_merge_nav_detail_verify_demo.cpp)
    target_include_directories(
      aicl_event_merge_nav_detail_verify_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_event_merge_nav_detail_verify_demo
      PRIVATE weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_event_merge_nav_detail_verify_demo)
  endif()
  # advance44 tests likewise carry their own mains
  # (pure data/text layers; M11 demo uses real threads).
  add_executable(weftforge_advance44_m9m10_tests
    tests/test_m8_m11_advance44_m9m10.cpp)
  target_include_directories(weftforge_advance44_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance44_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance44_m9m10_tests)
  add_test(NAME weftforge_advance44_m9m10_tests
    COMMAND weftforge_advance44_m9m10_tests)
  add_executable(weftforge_advance44_aicl_m11_tests
    tests/test_m8_m11_advance44_aicl_m11.cpp)
  target_include_directories(weftforge_advance44_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance44_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance44_aicl_m11_tests)
  add_test(NAME weftforge_advance44_aicl_m11_tests
    COMMAND weftforge_advance44_aicl_m11_tests)
  # advance44 demo tools (header-only data layer; the
  # M9 demo runs a real ffmpeg encode, the AICL demo
  # links the vendored runtime when enabled).
  add_executable(m9_rotate4_fresh_encode_demo
    tools/m9_rotate4_fresh_encode_demo.cpp)
  target_include_directories(m9_rotate4_fresh_encode_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_rotate4_fresh_encode_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m9_rotate4_fresh_encode_demo)
  add_executable(
    m10_twentysix_stage_batch_index_full_chain_export_demo
    tools/m10_twentysix_stage_batch_index_full_chain_export_demo.cpp)
  target_include_directories(
    m10_twentysix_stage_batch_index_full_chain_export_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m10_twentysix_stage_batch_index_full_chain_export_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m10_twentysix_stage_batch_index_full_chain_export_demo)
  add_executable(m11_deterministic_merged_console_tail_demo
    tools/m11_deterministic_merged_console_tail_demo.cpp)
  target_include_directories(
    m11_deterministic_merged_console_tail_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m11_deterministic_merged_console_tail_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m11_deterministic_merged_console_tail_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_nav_detail_event_text_merge_demo
      tools/aicl_nav_detail_event_text_merge_demo.cpp)
    target_include_directories(
      aicl_nav_detail_event_text_merge_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_nav_detail_event_text_merge_demo
      PRIVATE weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_nav_detail_event_text_merge_demo)
  endif()
  # advance45 tests likewise carry their own mains
  # (pure data/text layers; M11 demo uses real threads).
  add_executable(weftforge_advance45_m9m10_tests
    tests/test_m8_m11_advance45_m9m10.cpp)
  target_include_directories(weftforge_advance45_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance45_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance45_m9m10_tests)
  add_test(NAME weftforge_advance45_m9m10_tests
    COMMAND weftforge_advance45_m9m10_tests)
  add_executable(weftforge_advance45_aicl_m11_tests
    tests/test_m8_m11_advance45_aicl_m11.cpp)
  target_include_directories(weftforge_advance45_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance45_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance45_aicl_m11_tests)
  add_test(NAME weftforge_advance45_aicl_m11_tests
    COMMAND weftforge_advance45_aicl_m11_tests)
  # advance45 demo tools (header-only data layer; the
  # M9 demo runs a real ffmpeg encode, the AICL demo
  # links the vendored runtime when enabled).
  add_executable(m9_rotate5_synthetic_encode_demo
    tools/m9_rotate5_synthetic_encode_demo.cpp)
  target_include_directories(m9_rotate5_synthetic_encode_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_rotate5_synthetic_encode_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m9_rotate5_synthetic_encode_demo)
  add_executable(
    m10_twentyeight_stage_audit_full_chain_export_demo
    tools/m10_twentyeight_stage_audit_full_chain_export_demo.cpp)
  target_include_directories(
    m10_twentyeight_stage_audit_full_chain_export_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m10_twentyeight_stage_audit_full_chain_export_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m10_twentyeight_stage_audit_full_chain_export_demo)
  add_executable(m11_console_tail_hash_chain_full_demo
    tools/m11_console_tail_hash_chain_full_demo.cpp)
  target_include_directories(
    m11_console_tail_hash_chain_full_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m11_console_tail_hash_chain_full_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m11_console_tail_hash_chain_full_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_event_text_detail_expand_verify_demo
      tools/aicl_event_text_detail_expand_verify_demo.cpp)
    target_include_directories(
      aicl_event_text_detail_expand_verify_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_event_text_detail_expand_verify_demo
      PRIVATE weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_event_text_detail_expand_verify_demo)
  endif()
  # advance46 tests likewise carry their own mains
  # (pure data/text layers; M11 demo uses real threads).
  add_executable(weftforge_advance46_m9m10_tests
    tests/test_m8_m11_advance46_m9m10.cpp)
  target_include_directories(weftforge_advance46_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance46_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance46_m9m10_tests)
  add_test(NAME weftforge_advance46_m9m10_tests
    COMMAND weftforge_advance46_m9m10_tests)
  add_executable(weftforge_advance46_aicl_m11_tests
    tests/test_m8_m11_advance46_aicl_m11.cpp)
  target_include_directories(weftforge_advance46_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance46_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance46_aicl_m11_tests)
  add_test(NAME weftforge_advance46_aicl_m11_tests
    COMMAND weftforge_advance46_aicl_m11_tests)
  # advance46 demo tools (header-only data layer; the
  # M9 demo runs a real ffmpeg encode, the AICL demo
  # links the vendored runtime when enabled).
  add_executable(m9_rotate5_camera_encode_demo
    tools/m9_rotate5_camera_encode_demo.cpp)
  target_include_directories(m9_rotate5_camera_encode_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_rotate5_camera_encode_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m9_rotate5_camera_encode_demo)
  add_executable(
    m10_thirty_stage_batch_index_chain_full_export_demo
    tools/m10_thirty_stage_batch_index_chain_full_export_demo.cpp)
  target_include_directories(
    m10_thirty_stage_batch_index_chain_full_export_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m10_thirty_stage_batch_index_chain_full_export_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m10_thirty_stage_batch_index_chain_full_export_demo)
  add_executable(m11_hash_chain_full_deterministic_tail_demo
    tools/m11_hash_chain_full_deterministic_tail_demo.cpp)
  target_include_directories(
    m11_hash_chain_full_deterministic_tail_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m11_hash_chain_full_deterministic_tail_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m11_hash_chain_full_deterministic_tail_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_detail_verify_nav_event_merge_demo
      tools/aicl_detail_verify_nav_event_merge_demo.cpp)
    target_include_directories(
      aicl_detail_verify_nav_event_merge_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_detail_verify_nav_event_merge_demo
      PRIVATE weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_detail_verify_nav_event_merge_demo)
  endif()
  # advance47 tests likewise carry their own mains
  # (pure data/text layers; M11 demo uses real threads).
  add_executable(weftforge_advance47_m9m10_tests
    tests/test_m8_m11_advance47_m9m10.cpp)
  target_include_directories(weftforge_advance47_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance47_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance47_m9m10_tests)
  add_test(NAME weftforge_advance47_m9m10_tests
    COMMAND weftforge_advance47_m9m10_tests)
  add_executable(weftforge_advance47_aicl_m11_tests
    tests/test_m8_m11_advance47_aicl_m11.cpp)
  target_include_directories(weftforge_advance47_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance47_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance47_aicl_m11_tests)
  add_test(NAME weftforge_advance47_aicl_m11_tests
    COMMAND weftforge_advance47_aicl_m11_tests)
  # advance47 demo tools (header-only data layer; the
  # M9 demo runs a real ffmpeg encode, the AICL demo
  # links the vendored runtime when enabled).
  add_executable(m9_rotate5_beach_encode_demo
    tools/m9_rotate5_beach_encode_demo.cpp)
  target_include_directories(m9_rotate5_beach_encode_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_rotate5_beach_encode_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m9_rotate5_beach_encode_demo)
  add_executable(
    m10_thirtytwo_stage_audit_chain_full_export_demo
    tools/m10_thirtytwo_stage_audit_chain_full_export_demo.cpp)
  target_include_directories(
    m10_thirtytwo_stage_audit_chain_full_export_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m10_thirtytwo_stage_audit_chain_full_export_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m10_thirtytwo_stage_audit_chain_full_export_demo)
  add_executable(m11_deterministic_tail_console_merge_demo
    tools/m11_deterministic_tail_console_merge_demo.cpp)
  target_include_directories(
    m11_deterministic_tail_console_merge_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m11_deterministic_tail_console_merge_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m11_deterministic_tail_console_merge_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_nav_event_detail_text_demo
      tools/aicl_nav_event_detail_text_demo.cpp)
    target_include_directories(
      aicl_nav_event_detail_text_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_nav_event_detail_text_demo
      PRIVATE weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_nav_event_detail_text_demo)
  endif()
  # advance48 tests likewise carry their own mains
  # (pure data/text layers; M11 demo uses real threads).
  add_executable(weftforge_advance48_m9m10_tests
    tests/test_m8_m11_advance48_m9m10.cpp)
  target_include_directories(weftforge_advance48_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance48_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance48_m9m10_tests)
  add_test(NAME weftforge_advance48_m9m10_tests
    COMMAND weftforge_advance48_m9m10_tests)
  add_executable(weftforge_advance48_aicl_m11_tests
    tests/test_m8_m11_advance48_aicl_m11.cpp)
  target_include_directories(weftforge_advance48_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance48_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance48_aicl_m11_tests)
  add_test(NAME weftforge_advance48_aicl_m11_tests
    COMMAND weftforge_advance48_aicl_m11_tests)
  # advance48 demo tools (header-only data layer; the
  # M9 demo runs a real ffmpeg encode, the AICL demo
  # links the vendored runtime when enabled).
  add_executable(m9_rotate5_fresh_encode_demo
    tools/m9_rotate5_fresh_encode_demo.cpp)
  target_include_directories(m9_rotate5_fresh_encode_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_rotate5_fresh_encode_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m9_rotate5_fresh_encode_demo)
  add_executable(
    m10_thirtyfour_stage_batch_index_export_chain_full_export_demo
    tools/m10_thirtyfour_stage_batch_index_export_chain_full_export_demo.cpp)
  target_include_directories(
    m10_thirtyfour_stage_batch_index_export_chain_full_export_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m10_thirtyfour_stage_batch_index_export_chain_full_export_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m10_thirtyfour_stage_batch_index_export_chain_full_export_demo)
  add_executable(m11_console_merge_chain_tail_demo
    tools/m11_console_merge_chain_tail_demo.cpp)
  target_include_directories(
    m11_console_merge_chain_tail_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m11_console_merge_chain_tail_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m11_console_merge_chain_tail_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_detail_text_event_merge_demo
      tools/aicl_detail_text_event_merge_demo.cpp)
    target_include_directories(
      aicl_detail_text_event_merge_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_detail_text_event_merge_demo
      PRIVATE weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_detail_text_event_merge_demo)
  endif()
  # advance49 tests likewise carry their own mains
  # (pure data/text layers; M11 demo uses real threads).
  add_executable(weftforge_advance49_m9m10_tests
    tests/test_m8_m11_advance49_m9m10.cpp)
  target_include_directories(weftforge_advance49_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance49_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance49_m9m10_tests)
  add_test(NAME weftforge_advance49_m9m10_tests
    COMMAND weftforge_advance49_m9m10_tests)
  add_executable(weftforge_advance49_aicl_m11_tests
    tests/test_m8_m11_advance49_aicl_m11.cpp)
  target_include_directories(weftforge_advance49_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance49_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance49_aicl_m11_tests)
  add_test(NAME weftforge_advance49_aicl_m11_tests
    COMMAND weftforge_advance49_aicl_m11_tests)
  # advance49 demo tools (header-only data layer; the
  # M9 demo runs a real ffmpeg encode, the AICL demo
  # links the vendored runtime when enabled).
  add_executable(m9_rotate6_synthetic_encode_demo
    tools/m9_rotate6_synthetic_encode_demo.cpp)
  target_include_directories(m9_rotate6_synthetic_encode_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_rotate6_synthetic_encode_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m9_rotate6_synthetic_encode_demo)
  add_executable(
    m10_thirtysix_stage_audit_full_chain_demo
    tools/m10_thirtysix_stage_audit_full_chain_demo.cpp)
  target_include_directories(
    m10_thirtysix_stage_audit_full_chain_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m10_thirtysix_stage_audit_full_chain_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m10_thirtysix_stage_audit_full_chain_demo)
  add_executable(m11_hash_chain_tail_deterministic_merge_demo
    tools/m11_hash_chain_tail_deterministic_merge_demo.cpp)
  target_include_directories(
    m11_hash_chain_tail_deterministic_merge_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m11_hash_chain_tail_deterministic_merge_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m11_hash_chain_tail_deterministic_merge_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_event_merge_nav_detail_demo
      tools/aicl_event_merge_nav_detail_demo.cpp)
    target_include_directories(
      aicl_event_merge_nav_detail_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_event_merge_nav_detail_demo
      PRIVATE weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_event_merge_nav_detail_demo)
  endif()
  # advance50 tests likewise carry their own mains
  # (pure data/text layers; M11 demo uses real threads).
  add_executable(weftforge_advance50_m9m10_tests
    tests/test_m8_m11_advance50_m9m10.cpp)
  target_include_directories(weftforge_advance50_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance50_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance50_m9m10_tests)
  add_test(NAME weftforge_advance50_m9m10_tests
    COMMAND weftforge_advance50_m9m10_tests)
  add_executable(weftforge_advance50_aicl_m11_tests
    tests/test_m8_m11_advance50_aicl_m11.cpp)
  target_include_directories(weftforge_advance50_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance50_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance50_aicl_m11_tests)
  add_test(NAME weftforge_advance50_aicl_m11_tests
    COMMAND weftforge_advance50_aicl_m11_tests)
  # fifty-first cut: editor GUI shell layout/panel models +
  # ADNL bridge interface/mock (header-only, own main; GUI
  # window NOT_VERIFIED headless, no real ADNL brain).
  add_executable(weftforge_editor_shell_adnl51_tests
    tests/test_editor_shell_adnl51.cpp)
  target_include_directories(weftforge_editor_shell_adnl51_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor_shell_adnl51_tests)
  add_test(NAME weftforge_editor_shell_adnl51_tests
    COMMAND weftforge_editor_shell_adnl51_tests)
  # advance51 tests likewise carry their own mains.
  add_executable(weftforge_advance51_m9m10_tests
    tests/test_m8_m11_advance51_m9m10.cpp)
  target_include_directories(weftforge_advance51_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance51_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance51_m9m10_tests)
  add_test(NAME weftforge_advance51_m9m10_tests
    COMMAND weftforge_advance51_m9m10_tests)
  add_executable(weftforge_advance51_aicl_m11_tests
    tests/test_m8_m11_advance51_aicl_m11.cpp)
  target_include_directories(weftforge_advance51_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance51_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance51_aicl_m11_tests)
  add_test(NAME weftforge_advance51_aicl_m11_tests
    COMMAND weftforge_advance51_aicl_m11_tests)
  # fifty-second cut: editor GUI docking/real-data panels,
  # ADNL ECS snapshot, advance52 tests + demos.
  add_executable(weftforge_editor_gui52_tests
    tests/test_editor_gui52.cpp)
  target_include_directories(weftforge_editor_gui52_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui)
  target_link_libraries(weftforge_editor_gui52_tests PRIVATE
    weftforge_editor_core weftforge_imgui)
  wf_apply_warnings(weftforge_editor_gui52_tests)
  add_test(NAME weftforge_editor_gui52_tests
    COMMAND weftforge_editor_gui52_tests)
  add_executable(weftforge_adnl_ecs52_tests
    tests/test_adnl_ecs52.cpp)
  target_include_directories(weftforge_adnl_ecs52_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_adnl_ecs52_tests)
  add_test(NAME weftforge_adnl_ecs52_tests
    COMMAND weftforge_adnl_ecs52_tests)
  add_executable(weftforge_advance52_m9m10_tests
    tests/test_m8_m11_advance52_m9m10.cpp)
  target_include_directories(weftforge_advance52_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance52_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance52_m9m10_tests)
  add_test(NAME weftforge_advance52_m9m10_tests
    COMMAND weftforge_advance52_m9m10_tests)
  add_executable(weftforge_advance52_aicl_m11_tests
    tests/test_m8_m11_advance52_aicl_m11.cpp)
  target_include_directories(
    weftforge_advance52_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance52_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance52_aicl_m11_tests)
  add_test(NAME weftforge_advance52_aicl_m11_tests
    COMMAND weftforge_advance52_aicl_m11_tests)
  # fifty-third cut: editor step3 + advance53 tests.
  add_executable(weftforge_editor53_tests
    tests/test_editor53.cpp)
  target_include_directories(weftforge_editor53_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor53_tests)
  add_test(NAME weftforge_editor53_tests
    COMMAND weftforge_editor53_tests)
  add_executable(weftforge_advance53_m9m10_tests
    tests/test_m8_m11_advance53_m9m10.cpp)
  target_include_directories(weftforge_advance53_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance53_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance53_m9m10_tests)
  add_test(NAME weftforge_advance53_m9m10_tests
    COMMAND weftforge_advance53_m9m10_tests)
  add_executable(weftforge_advance53_aicl_m11_tests
    tests/test_m8_m11_advance53_aicl_m11.cpp)
  target_include_directories(weftforge_advance53_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance53_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance53_aicl_m11_tests)
  add_test(NAME weftforge_advance53_aicl_m11_tests
    COMMAND weftforge_advance53_aicl_m11_tests)
  # fifty-fourth cut: editor step4 + advance54 tests.
  add_executable(weftforge_editor54_tests
    tests/test_editor54.cpp)
  target_include_directories(weftforge_editor54_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor54_tests)
  add_test(NAME weftforge_editor54_tests
    COMMAND weftforge_editor54_tests)
  # fifty-fifth cut: editor step5 tests.
  add_executable(weftforge_editor55_tests
    tests/test_editor55.cpp)
  target_include_directories(weftforge_editor55_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor55_tests)
  add_test(NAME weftforge_editor55_tests
    COMMAND weftforge_editor55_tests)
  add_executable(weftforge_advance54_m9m10_tests
    tests/test_m8_m11_advance54_m9m10.cpp)
  target_include_directories(weftforge_advance54_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance54_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance54_m9m10_tests)
  add_test(NAME weftforge_advance54_m9m10_tests
    COMMAND weftforge_advance54_m9m10_tests)
  add_executable(weftforge_advance54_aicl_m11_tests
    tests/test_m8_m11_advance54_aicl_m11.cpp)
  target_include_directories(weftforge_advance54_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance54_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance54_aicl_m11_tests)
  add_test(NAME weftforge_advance54_aicl_m11_tests
    COMMAND weftforge_advance54_aicl_m11_tests)
  # fifty-fifth cut C group: advance55 tests.
  add_executable(weftforge_advance55_m9m10_tests
    tests/test_m8_m11_advance55_m9m10.cpp)
  target_include_directories(weftforge_advance55_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance55_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance55_m9m10_tests)
  add_test(NAME weftforge_advance55_m9m10_tests
    COMMAND weftforge_advance55_m9m10_tests)
  add_executable(weftforge_advance55_aicl_m11_tests
    tests/test_m8_m11_advance55_aicl_m11.cpp)
  target_include_directories(weftforge_advance55_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance55_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance55_aicl_m11_tests)
  add_test(NAME weftforge_advance55_aicl_m11_tests
    COMMAND weftforge_advance55_aicl_m11_tests)
  # fifty-sixth cut: editor step6 + advance56 tests.
  add_executable(weftforge_editor56_tests
    tests/test_editor56.cpp)
  target_include_directories(weftforge_editor56_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor56_tests)
  add_test(NAME weftforge_editor56_tests
    COMMAND weftforge_editor56_tests)
  # fifty-seventh cut: editor step7 tests.
  add_executable(weftforge_editor57_tests
    tests/test_editor57.cpp)
  target_include_directories(weftforge_editor57_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor57_tests)
  add_test(NAME weftforge_editor57_tests
    COMMAND weftforge_editor57_tests)
  # fifty-eighth cut: editor step8 tests.
  add_executable(weftforge_editor58_tests
    tests/test_editor58.cpp)
  target_include_directories(weftforge_editor58_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor58_tests)
  add_test(NAME weftforge_editor58_tests
    COMMAND weftforge_editor58_tests)
  # fifty-ninth cut B group: editor step9 tests.
  add_executable(weftforge_editor59_tests
    tests/test_editor59.cpp)
  target_include_directories(weftforge_editor59_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor59_tests)
  add_test(NAME weftforge_editor59_tests
    COMMAND weftforge_editor59_tests)
  # sixtieth cut B group: editor step10 tests.
  add_executable(weftforge_editor60_tests
    tests/test_editor60.cpp)
  target_include_directories(weftforge_editor60_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor60_tests)
  add_test(NAME weftforge_editor60_tests
    COMMAND weftforge_editor60_tests)
  # sixty-first cut B group: editor step11 tests.
  add_executable(weftforge_editor61_tests
    tests/test_editor61.cpp)
  target_include_directories(weftforge_editor61_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor61_tests)
  add_test(NAME weftforge_editor61_tests
    COMMAND weftforge_editor61_tests)
  # sixty-second cut B group: editor step12 tests.
  add_executable(weftforge_editor62_tests
    tests/test_editor62.cpp)
  target_include_directories(weftforge_editor62_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor62_tests)
  add_test(NAME weftforge_editor62_tests
    COMMAND weftforge_editor62_tests)
  # sixty-third cut B group: editor step13 tests.
  add_executable(weftforge_editor63_tests
    tests/test_editor63.cpp)
  target_include_directories(weftforge_editor63_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor63_tests)
  add_test(NAME weftforge_editor63_tests
    COMMAND weftforge_editor63_tests)
  # sixty-fourth cut B group: editor step14 tests.
  add_executable(weftforge_editor64_tests
    tests/test_editor64.cpp)
  target_include_directories(weftforge_editor64_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor64_tests)
  add_test(NAME weftforge_editor64_tests
    COMMAND weftforge_editor64_tests)
  # sixty-fifth cut B group: editor step15 tests.
  add_executable(weftforge_editor65_tests
    tests/test_editor65.cpp)
  target_include_directories(weftforge_editor65_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor65_tests)
  add_test(NAME weftforge_editor65_tests
    COMMAND weftforge_editor65_tests)
  # sixty-sixth cut B group: editor step16 tests.
  add_executable(weftforge_editor66_tests
    tests/test_editor66.cpp)
  target_include_directories(weftforge_editor66_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor66_tests)
  add_test(NAME weftforge_editor66_tests
    COMMAND weftforge_editor66_tests)
  # sixty-seventh cut B group: editor step17 tests.
  add_executable(weftforge_editor67_tests
    tests/test_editor67.cpp)
  target_include_directories(weftforge_editor67_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor67_tests)
  add_test(NAME weftforge_editor67_tests
    COMMAND weftforge_editor67_tests)
  # sixty-eighth cut B group: editor step18 tests.
  add_executable(weftforge_editor68_tests
    tests/test_editor68.cpp)
  target_include_directories(weftforge_editor68_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor68_tests)
  add_test(NAME weftforge_editor68_tests
    COMMAND weftforge_editor68_tests)
  # sixty-ninth cut B group: editor step19 tests.
  add_executable(weftforge_editor69_tests
    tests/test_editor69.cpp)
  target_include_directories(weftforge_editor69_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor69_tests)
  add_test(NAME weftforge_editor69_tests
    COMMAND weftforge_editor69_tests)
  # seventieth cut B group: editor step20 tests.
  add_executable(weftforge_editor70_tests
    tests/test_editor70.cpp)
  target_include_directories(weftforge_editor70_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor70_tests)
  add_test(NAME weftforge_editor70_tests
    COMMAND weftforge_editor70_tests)
  # seventy-first cut B group: editor step21 tests.
  add_executable(weftforge_editor71_tests
    tests/test_editor71.cpp)
  target_include_directories(weftforge_editor71_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor71_tests)
  add_test(NAME weftforge_editor71_tests
    COMMAND weftforge_editor71_tests)
  # seventy-second cut B group: editor step22 tests.
  add_executable(weftforge_editor72_tests
    tests/test_editor72.cpp)
  target_include_directories(weftforge_editor72_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor72_tests)
  add_test(NAME weftforge_editor72_tests
    COMMAND weftforge_editor72_tests)
  # seventy-third cut B group: editor step23 tests.
  add_executable(weftforge_editor73_tests
    tests/test_editor73.cpp)
  target_include_directories(weftforge_editor73_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor73_tests)
  add_test(NAME weftforge_editor73_tests
    COMMAND weftforge_editor73_tests)
  # seventy-fifth cut B group: editor step24 tests.
  add_executable(weftforge_editor75_tests
    tests/test_editor75.cpp)
  target_include_directories(weftforge_editor75_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor75_tests)
  add_test(NAME weftforge_editor75_tests
    COMMAND weftforge_editor75_tests)
  # seventy-sixth cut B group: editor step25 real
  # ImGui panel rendering tests (headless context).
  add_executable(weftforge_editor76_tests
    tests/test_editor76.cpp)
  target_include_directories(weftforge_editor76_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui)
  target_link_libraries(weftforge_editor76_tests PRIVATE
    weftforge_editor_core weftforge_imgui)
  wf_apply_warnings(weftforge_editor76_tests)
  add_test(NAME weftforge_editor76_tests
    COMMAND weftforge_editor76_tests)
  # seventy-seventh cut B group: editor step26 real
  # ImGui panel rendering second batch tests
  # (headless context).
  add_executable(weftforge_editor77_tests
    tests/test_editor77.cpp)
  target_include_directories(weftforge_editor77_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui)
  target_link_libraries(weftforge_editor77_tests PRIVATE
    weftforge_editor_core weftforge_imgui)
  wf_apply_warnings(weftforge_editor77_tests)
  add_test(NAME weftforge_editor77_tests
    COMMAND weftforge_editor77_tests)
  # seventy-eighth cut B group: editor step27 real
  # ImGui panel rendering third batch tests
  # (headless context).
  add_executable(weftforge_editor78_tests
    tests/test_editor78.cpp)
  target_include_directories(weftforge_editor78_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui)
  target_link_libraries(weftforge_editor78_tests PRIVATE
    weftforge_editor_core weftforge_imgui)
  wf_apply_warnings(weftforge_editor78_tests)
  add_test(NAME weftforge_editor78_tests
    COMMAND weftforge_editor78_tests)
  # seventy-ninth cut B group: editor step28 real
  # ImGui panel rendering fourth batch tests
  # (headless context).
  add_executable(weftforge_editor79_tests
    tests/test_editor79.cpp)
  target_include_directories(weftforge_editor79_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui)
  target_link_libraries(weftforge_editor79_tests PRIVATE
    weftforge_editor_core weftforge_imgui)
  wf_apply_warnings(weftforge_editor79_tests)
  add_test(NAME weftforge_editor79_tests
    COMMAND weftforge_editor79_tests)
  # eightieth cut B group: editor step29 real
  # ImGui panel rendering fifth batch tests
  # (headless context).
  add_executable(weftforge_editor80_tests
    tests/test_editor80.cpp)
  target_include_directories(weftforge_editor80_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui)
  target_link_libraries(weftforge_editor80_tests PRIVATE
    weftforge_editor_core weftforge_imgui)
  wf_apply_warnings(weftforge_editor80_tests)
  add_test(NAME weftforge_editor80_tests
    COMMAND weftforge_editor80_tests)
  # eighty-first cut B group: editor step30 real
  # ImGui panel rendering sixth batch tests
  # (headless context).
  add_executable(weftforge_editor81_tests
    tests/test_editor81.cpp)
  target_include_directories(weftforge_editor81_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui)
  target_link_libraries(weftforge_editor81_tests PRIVATE
    weftforge_editor_core weftforge_imgui)
  wf_apply_warnings(weftforge_editor81_tests)
  add_test(NAME weftforge_editor81_tests
    COMMAND weftforge_editor81_tests)
  # eighty-second cut B group: editor step31 real
  # ImGui panel rendering seventh batch tests
  # (headless context).
  add_executable(weftforge_editor82_tests
    tests/test_editor82.cpp)
  target_include_directories(weftforge_editor82_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui)
  target_link_libraries(weftforge_editor82_tests PRIVATE
    weftforge_editor_core weftforge_imgui)
  wf_apply_warnings(weftforge_editor82_tests)
  add_test(NAME weftforge_editor82_tests
    COMMAND weftforge_editor82_tests)
  # eighty-third cut B group: editor step32 real
  # ImGui panel rendering eighth batch tests
  # (headless context).
  add_executable(weftforge_editor83_tests
    tests/test_editor83.cpp)
  target_include_directories(weftforge_editor83_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui)
  target_link_libraries(weftforge_editor83_tests PRIVATE
    weftforge_editor_core weftforge_imgui)
  wf_apply_warnings(weftforge_editor83_tests)
  add_test(NAME weftforge_editor83_tests
    COMMAND weftforge_editor83_tests)
  # eighty-fourth cut B group: editor step33 real
  # ImGui panel rendering ninth batch tests
  # (headless context).
  add_executable(weftforge_editor84_tests
    tests/test_editor84.cpp)
  target_include_directories(weftforge_editor84_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui)
  target_link_libraries(weftforge_editor84_tests PRIVATE
    weftforge_editor_core weftforge_imgui)
  wf_apply_warnings(weftforge_editor84_tests)
  add_test(NAME weftforge_editor84_tests
    COMMAND weftforge_editor84_tests)
  # eighty-fifth cut B group: editor step33 real
  # ImGui panel rendering tenth batch tests
  # (headless context).
  add_executable(weftforge_editor85_tests
    tests/test_editor85.cpp)
  target_include_directories(weftforge_editor85_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui)
  target_link_libraries(weftforge_editor85_tests PRIVATE
    weftforge_editor_core weftforge_imgui)
  wf_apply_warnings(weftforge_editor85_tests)
  add_test(NAME weftforge_editor85_tests
    COMMAND weftforge_editor85_tests)
  # eighty-sixth cut B group: editor step33 real
  # ImGui panel rendering eleventh (final) batch
  # tests (headless context).
  add_executable(weftforge_editor86_tests
    tests/test_editor86.cpp)
  target_include_directories(weftforge_editor86_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui)
  target_link_libraries(weftforge_editor86_tests PRIVATE
    weftforge_editor_core weftforge_imgui)
  wf_apply_warnings(weftforge_editor86_tests)
  add_test(NAME weftforge_editor86_tests
    COMMAND weftforge_editor86_tests)
  # eighty-seventh cut B group: editor step34
  # whole-window integration evidence tests
  # (headless context, software raster).
  add_executable(weftforge_editor87_tests
    tests/test_editor87.cpp)
  target_include_directories(weftforge_editor87_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb)
  target_link_libraries(weftforge_editor87_tests PRIVATE
    weftforge_editor_core weftforge_imgui)
  wf_apply_warnings(weftforge_editor87_tests)
  add_test(NAME weftforge_editor87_tests
    COMMAND weftforge_editor87_tests)
  # eighty-ninth cut B group: Mac Cocoa window
  # backend first step, platform-independent data
  # layer tests (single TU, no native window; the
  # APPLE-only .mm compilation is NOT_VERIFIED).
  add_executable(weftforge_editor_cocoa89_tests
    tests/test_editor_cocoa89.cpp)
  target_include_directories(weftforge_editor_cocoa89_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor_cocoa89_tests)
  add_test(NAME weftforge_editor_cocoa89_tests
    COMMAND weftforge_editor_cocoa89_tests)
  # ninetieth cut B group: Cocoa wiring data layer
  # tests (factory decision, --cocoa selection/parse,
  # real create_window non-APPLE named refusal via
  # the platform TU included in the test; the
  # APPLE-only .mm compilation and real Mac run stay
  # NOT_VERIFIED).
  add_executable(weftforge_editor_cocoa90_tests
    tests/test_editor_cocoa90.cpp)
  # The test includes window_headless.cpp directly;
  # on Windows create_window routes Win32 to
  # create_win32_window (window_win32.cpp, normally in
  # weftforge_graphics, which this single-TU test does
  # not link), so compile that TU in on WIN32 or the
  # link fails LNK2019 (Windows-host probe6). System libs
  # (user32/gdi32/shell32) are in the default link line.
  if(WIN32)
    target_sources(weftforge_editor_cocoa90_tests PRIVATE
      src/platform/window_win32.cpp)
  endif()
  target_include_directories(weftforge_editor_cocoa90_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor_cocoa90_tests)
  add_test(NAME weftforge_editor_cocoa90_tests
    COMMAND weftforge_editor_cocoa90_tests)
  # ninety-third cut B group: editor ini real-window
  # wiring (versioned layout/ImGui ini siblings,
  # startup refusal preserves files) + shortcut
  # dispatch completion (29 chords: 21 executed,
  # 8 no-backend named refusals) tests, single TU;
  # real-window GUI/clicks/key presses NOT_VERIFIED.
  add_executable(weftforge_editor93_tests
    tests/test_editor93.cpp)
  target_include_directories(weftforge_editor93_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor93_tests)
  add_test(NAME weftforge_editor93_tests
    COMMAND weftforge_editor93_tests)
  # ninety-fourth cut B group: shortcut no-backend
  # 8 actions gain real backends (save-as dialog
  # data layer/play-stop state machine/import queue/
  # add-node/keyframe/find/reset-details) tests,
  # single TU; real-window/native dialog/PIE
  # runtime NOT_VERIFIED.
  add_executable(weftforge_editor94_tests
    tests/test_editor94.cpp)
  target_include_directories(weftforge_editor94_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor94_tests)
  add_test(NAME weftforge_editor94_tests
    COMMAND weftforge_editor94_tests)
  # hundredth cut B group: UE4/UE5/Unity6 gap table
  # re-evaluation (29 entries, claims const false)
  # tests, single TU; real-window/real GPU/Mac
  # real-machine NOT_VERIFIED.
  add_executable(weftforge_editor100_tests
    tests/test_editor100.cpp)
  target_include_directories(weftforge_editor100_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor100_tests)
  add_test(NAME weftforge_editor100_tests
    COMMAND weftforge_editor100_tests)
  add_executable(weftforge_advance56_m9m10_tests
    tests/test_m8_m11_advance56_m9m10.cpp)
  target_include_directories(weftforge_advance56_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance56_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance56_m9m10_tests)
  add_test(NAME weftforge_advance56_m9m10_tests
    COMMAND weftforge_advance56_m9m10_tests)
  add_executable(weftforge_advance56_aicl_m11_tests
    tests/test_m8_m11_advance56_aicl_m11.cpp)
  target_include_directories(weftforge_advance56_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance56_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance56_aicl_m11_tests)
  add_test(NAME weftforge_advance56_aicl_m11_tests
    COMMAND weftforge_advance56_aicl_m11_tests)
  # fifty-seventh cut C group: advance57 tests.
  add_executable(weftforge_advance57_m9m10_tests
    tests/test_m8_m11_advance57_m9m10.cpp)
  target_include_directories(weftforge_advance57_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance57_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance57_m9m10_tests)
  add_test(NAME weftforge_advance57_m9m10_tests
    COMMAND weftforge_advance57_m9m10_tests)
  add_executable(weftforge_advance57_aicl_m11_tests
    tests/test_m8_m11_advance57_aicl_m11.cpp)
  target_include_directories(weftforge_advance57_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance57_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance57_aicl_m11_tests)
  add_test(NAME weftforge_advance57_aicl_m11_tests
    COMMAND weftforge_advance57_aicl_m11_tests)
  # fifty-eighth cut C group: advance58 tests.
  add_executable(weftforge_advance58_m9m10_tests
    tests/test_m8_m11_advance58_m9m10.cpp)
  target_include_directories(weftforge_advance58_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance58_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance58_m9m10_tests)
  add_test(NAME weftforge_advance58_m9m10_tests
    COMMAND weftforge_advance58_m9m10_tests)
  add_executable(weftforge_advance58_aicl_m11_tests
    tests/test_m8_m11_advance58_aicl_m11.cpp)
  target_include_directories(weftforge_advance58_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance58_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance58_aicl_m11_tests)
  add_test(NAME weftforge_advance58_aicl_m11_tests
    COMMAND weftforge_advance58_aicl_m11_tests)
  # fifty-ninth cut C group: advance59 tests.
  add_executable(weftforge_advance59_m9m10_tests
    tests/test_m8_m11_advance59_m9m10.cpp)
  target_include_directories(weftforge_advance59_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance59_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance59_m9m10_tests)
  add_test(NAME weftforge_advance59_m9m10_tests
    COMMAND weftforge_advance59_m9m10_tests)
  add_executable(weftforge_advance59_aicl_m11_tests
    tests/test_m8_m11_advance59_aicl_m11.cpp)
  target_include_directories(weftforge_advance59_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance59_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance59_aicl_m11_tests)
  add_test(NAME weftforge_advance59_aicl_m11_tests
    COMMAND weftforge_advance59_aicl_m11_tests)
  # sixtieth cut C group: advance60 tests.
  add_executable(weftforge_advance60_m9m10_tests
    tests/test_m8_m11_advance60_m9m10.cpp)
  target_include_directories(weftforge_advance60_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance60_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance60_m9m10_tests)
  add_test(NAME weftforge_advance60_m9m10_tests
    COMMAND weftforge_advance60_m9m10_tests)
  add_executable(weftforge_advance60_aicl_m11_tests
    tests/test_m8_m11_advance60_aicl_m11.cpp)
  target_include_directories(weftforge_advance60_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance60_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance60_aicl_m11_tests)
  add_test(NAME weftforge_advance60_aicl_m11_tests
    COMMAND weftforge_advance60_aicl_m11_tests)
  # sixty-first cut C group: advance61 tests.
  add_executable(weftforge_advance61_m9m10_tests
    tests/test_m8_m11_advance61_m9m10.cpp)
  target_include_directories(weftforge_advance61_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance61_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance61_m9m10_tests)
  add_test(NAME weftforge_advance61_m9m10_tests
    COMMAND weftforge_advance61_m9m10_tests)
  add_executable(weftforge_advance61_aicl_m11_tests
    tests/test_m8_m11_advance61_aicl_m11.cpp)
  target_include_directories(weftforge_advance61_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance61_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance61_aicl_m11_tests)
  add_test(NAME weftforge_advance61_aicl_m11_tests
    COMMAND weftforge_advance61_aicl_m11_tests)
  # sixty-second cut C group: advance62 tests.
  add_executable(weftforge_advance62_m9m10_tests
    tests/test_m8_m11_advance62_m9m10.cpp)
  target_include_directories(weftforge_advance62_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance62_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance62_m9m10_tests)
  add_test(NAME weftforge_advance62_m9m10_tests
    COMMAND weftforge_advance62_m9m10_tests)
  add_executable(weftforge_advance62_aicl_m11_tests
    tests/test_m8_m11_advance62_aicl_m11.cpp)
  target_include_directories(weftforge_advance62_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance62_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance62_aicl_m11_tests)
  add_test(NAME weftforge_advance62_aicl_m11_tests
    COMMAND weftforge_advance62_aicl_m11_tests)
  # sixty-third cut C group: advance63 tests.
  add_executable(weftforge_advance63_m9m10_tests
    tests/test_m8_m11_advance63_m9m10.cpp)
  target_include_directories(weftforge_advance63_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance63_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance63_m9m10_tests)
  add_test(NAME weftforge_advance63_m9m10_tests
    COMMAND weftforge_advance63_m9m10_tests)
  add_executable(weftforge_advance63_aicl_m11_tests
    tests/test_m8_m11_advance63_aicl_m11.cpp)
  target_include_directories(weftforge_advance63_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance63_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance63_aicl_m11_tests)
  add_test(NAME weftforge_advance63_aicl_m11_tests
    COMMAND weftforge_advance63_aicl_m11_tests)
  # sixty-fourth cut C group: advance64 tests.
  add_executable(weftforge_advance64_m9m10_tests
    tests/test_m8_m11_advance64_m9m10.cpp)
  target_include_directories(weftforge_advance64_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance64_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance64_m9m10_tests)
  add_test(NAME weftforge_advance64_m9m10_tests
    COMMAND weftforge_advance64_m9m10_tests)
  add_executable(weftforge_advance64_aicl_m11_tests
    tests/test_m8_m11_advance64_aicl_m11.cpp)
  target_include_directories(weftforge_advance64_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance64_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance64_aicl_m11_tests)
  add_test(NAME weftforge_advance64_aicl_m11_tests
    COMMAND weftforge_advance64_aicl_m11_tests)
  # sixty-fifth cut C group: advance65 tests.
  add_executable(weftforge_advance65_m9m10_tests
    tests/test_m8_m11_advance65_m9m10.cpp)
  target_include_directories(weftforge_advance65_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance65_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance65_m9m10_tests)
  add_test(NAME weftforge_advance65_m9m10_tests
    COMMAND weftforge_advance65_m9m10_tests)
  add_executable(weftforge_advance65_aicl_m11_tests
    tests/test_m8_m11_advance65_aicl_m11.cpp)
  target_include_directories(weftforge_advance65_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance65_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance65_aicl_m11_tests)
  add_test(NAME weftforge_advance65_aicl_m11_tests
    COMMAND weftforge_advance65_aicl_m11_tests)
  # sixty-sixth cut C group: advance66 tests.
  add_executable(weftforge_advance66_m9m10_tests
    tests/test_m8_m11_advance66_m9m10.cpp)
  target_include_directories(weftforge_advance66_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance66_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance66_m9m10_tests)
  add_test(NAME weftforge_advance66_m9m10_tests
    COMMAND weftforge_advance66_m9m10_tests)
  add_executable(weftforge_advance66_aicl_m11_tests
    tests/test_m8_m11_advance66_aicl_m11.cpp)
  target_include_directories(weftforge_advance66_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance66_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance66_aicl_m11_tests)
  add_test(NAME weftforge_advance66_aicl_m11_tests
    COMMAND weftforge_advance66_aicl_m11_tests)
  # sixty-seventh cut C group: advance67 tests.
  add_executable(weftforge_advance67_m9m10_tests
    tests/test_m8_m11_advance67_m9m10.cpp)
  target_include_directories(weftforge_advance67_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance67_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance67_m9m10_tests)
  add_test(NAME weftforge_advance67_m9m10_tests
    COMMAND weftforge_advance67_m9m10_tests)
  add_executable(weftforge_advance67_aicl_m11_tests
    tests/test_m8_m11_advance67_aicl_m11.cpp)
  target_include_directories(weftforge_advance67_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance67_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance67_aicl_m11_tests)
  add_test(NAME weftforge_advance67_aicl_m11_tests
    COMMAND weftforge_advance67_aicl_m11_tests)
  # sixty-eighth cut C group: advance68 tests.
  add_executable(weftforge_advance68_m9m10_tests
    tests/test_m8_m11_advance68_m9m10.cpp)
  target_include_directories(weftforge_advance68_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance68_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance68_m9m10_tests)
  add_test(NAME weftforge_advance68_m9m10_tests
    COMMAND weftforge_advance68_m9m10_tests)
  add_executable(weftforge_advance68_aicl_m11_tests
    tests/test_m8_m11_advance68_aicl_m11.cpp)
  target_include_directories(weftforge_advance68_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance68_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance68_aicl_m11_tests)
  add_test(NAME weftforge_advance68_aicl_m11_tests
    COMMAND weftforge_advance68_aicl_m11_tests)
  # sixty-ninth cut C group: advance69 tests.
  add_executable(weftforge_advance69_m9m10_tests
    tests/test_m8_m11_advance69_m9m10.cpp)
  target_include_directories(weftforge_advance69_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance69_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance69_m9m10_tests)
  add_test(NAME weftforge_advance69_m9m10_tests
    COMMAND weftforge_advance69_m9m10_tests)
  add_executable(weftforge_advance69_aicl_m11_tests
    tests/test_m8_m11_advance69_aicl_m11.cpp)
  target_include_directories(weftforge_advance69_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance69_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance69_aicl_m11_tests)
  add_test(NAME weftforge_advance69_aicl_m11_tests
    COMMAND weftforge_advance69_aicl_m11_tests)
  # seventieth cut C group: advance70 tests.
  add_executable(weftforge_advance70_m9m10_tests
    tests/test_m8_m11_advance70_m9m10.cpp)
  target_include_directories(weftforge_advance70_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance70_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance70_m9m10_tests)
  add_test(NAME weftforge_advance70_m9m10_tests
    COMMAND weftforge_advance70_m9m10_tests)
  add_executable(weftforge_advance70_aicl_m11_tests
    tests/test_m8_m11_advance70_aicl_m11.cpp)
  target_include_directories(weftforge_advance70_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance70_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance70_aicl_m11_tests)
  add_test(NAME weftforge_advance70_aicl_m11_tests
    COMMAND weftforge_advance70_aicl_m11_tests)
  # seventy-first cut C group: advance71 tests.
  add_executable(weftforge_advance71_m9m10_tests
    tests/test_m8_m11_advance71_m9m10.cpp)
  target_include_directories(weftforge_advance71_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance71_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance71_m9m10_tests)
  add_test(NAME weftforge_advance71_m9m10_tests
    COMMAND weftforge_advance71_m9m10_tests)
  add_executable(weftforge_advance71_aicl_m11_tests
    tests/test_m8_m11_advance71_aicl_m11.cpp)
  target_include_directories(weftforge_advance71_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance71_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance71_aicl_m11_tests)
  add_test(NAME weftforge_advance71_aicl_m11_tests
    COMMAND weftforge_advance71_aicl_m11_tests)
  # seventy-second cut C group: advance72 tests.
  add_executable(weftforge_advance72_m9m10_tests
    tests/test_m8_m11_advance72_m9m10.cpp)
  target_include_directories(weftforge_advance72_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance72_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance72_m9m10_tests)
  add_test(NAME weftforge_advance72_m9m10_tests
    COMMAND weftforge_advance72_m9m10_tests)
  add_executable(weftforge_advance72_aicl_m11_tests
    tests/test_m8_m11_advance72_aicl_m11.cpp)
  target_include_directories(weftforge_advance72_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance72_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance72_aicl_m11_tests)
  add_test(NAME weftforge_advance72_aicl_m11_tests
    COMMAND weftforge_advance72_aicl_m11_tests)
  # seventy-third cut C group: advance73 tests.
  add_executable(weftforge_advance73_m9m10_tests
    tests/test_m8_m11_advance73_m9m10.cpp)
  target_include_directories(weftforge_advance73_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance73_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance73_m9m10_tests)
  add_test(NAME weftforge_advance73_m9m10_tests
    COMMAND weftforge_advance73_m9m10_tests)
  add_executable(weftforge_advance73_aicl_m11_tests
    tests/test_m8_m11_advance73_aicl_m11.cpp)
  target_include_directories(weftforge_advance73_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance73_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance73_aicl_m11_tests)
  add_test(NAME weftforge_advance73_aicl_m11_tests
    COMMAND weftforge_advance73_aicl_m11_tests)
  # seventy-fourth cut C group: advance74 tests.
  add_executable(weftforge_advance74_m9m10_tests
    tests/test_m8_m11_advance74_m9m10.cpp)
  target_include_directories(weftforge_advance74_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance74_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance74_m9m10_tests)
  add_test(NAME weftforge_advance74_m9m10_tests
    COMMAND weftforge_advance74_m9m10_tests)
  add_executable(weftforge_advance74_aicl_m11_tests
    tests/test_m8_m11_advance74_aicl_m11.cpp)
  target_include_directories(weftforge_advance74_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance74_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance74_aicl_m11_tests)
  add_test(NAME weftforge_advance74_aicl_m11_tests
    COMMAND weftforge_advance74_aicl_m11_tests)
  # seventy-fifth cut C group: advance75 tests.
  add_executable(weftforge_advance75_m9m10_tests
    tests/test_m8_m11_advance75_m9m10.cpp)
  target_include_directories(weftforge_advance75_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance75_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance75_m9m10_tests)
  add_test(NAME weftforge_advance75_m9m10_tests
    COMMAND weftforge_advance75_m9m10_tests)
  add_executable(weftforge_advance75_aicl_m11_tests
    tests/test_m8_m11_advance75_aicl_m11.cpp)
  target_include_directories(weftforge_advance75_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance75_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance75_aicl_m11_tests)
  add_test(NAME weftforge_advance75_aicl_m11_tests
    COMMAND weftforge_advance75_aicl_m11_tests)
  # seventy-sixth cut C group: advance76 tests.
  add_executable(weftforge_advance76_m9m10_tests
    tests/test_m8_m11_advance76_m9m10.cpp)
  target_include_directories(weftforge_advance76_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance76_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance76_m9m10_tests)
  add_test(NAME weftforge_advance76_m9m10_tests
    COMMAND weftforge_advance76_m9m10_tests)
  add_executable(weftforge_advance76_aicl_m11_tests
    tests/test_m8_m11_advance76_aicl_m11.cpp)
  target_include_directories(weftforge_advance76_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance76_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance76_aicl_m11_tests)
  add_test(NAME weftforge_advance76_aicl_m11_tests
    COMMAND weftforge_advance76_aicl_m11_tests)
  # seventy-seventh cut C group: advance77 tests.
  add_executable(weftforge_advance77_m9m10_tests
    tests/test_m8_m11_advance77_m9m10.cpp)
  target_include_directories(weftforge_advance77_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance77_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance77_m9m10_tests)
  add_test(NAME weftforge_advance77_m9m10_tests
    COMMAND weftforge_advance77_m9m10_tests)
  add_executable(weftforge_advance77_aicl_m11_tests
    tests/test_m8_m11_advance77_aicl_m11.cpp)
  target_include_directories(weftforge_advance77_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance77_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance77_aicl_m11_tests)
  add_test(NAME weftforge_advance77_aicl_m11_tests
    COMMAND weftforge_advance77_aicl_m11_tests)
  # seventy-eighth cut C group: advance78 tests.
  add_executable(weftforge_advance78_m9m10_tests
    tests/test_m8_m11_advance78_m9m10.cpp)
  target_include_directories(weftforge_advance78_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance78_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance78_m9m10_tests)
  add_test(NAME weftforge_advance78_m9m10_tests
    COMMAND weftforge_advance78_m9m10_tests)
  add_executable(weftforge_advance78_aicl_m11_tests
    tests/test_m8_m11_advance78_aicl_m11.cpp)
  target_include_directories(weftforge_advance78_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance78_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance78_aicl_m11_tests)
  add_test(NAME weftforge_advance78_aicl_m11_tests
    COMMAND weftforge_advance78_aicl_m11_tests)
  # seventy-ninth cut C group: advance79 tests.
  add_executable(weftforge_advance79_m9m10_tests
    tests/test_m8_m11_advance79_m9m10.cpp)
  target_include_directories(weftforge_advance79_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance79_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance79_m9m10_tests)
  add_test(NAME weftforge_advance79_m9m10_tests
    COMMAND weftforge_advance79_m9m10_tests)
  add_executable(weftforge_advance79_aicl_m11_tests
    tests/test_m8_m11_advance79_aicl_m11.cpp)
  target_include_directories(weftforge_advance79_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance79_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance79_aicl_m11_tests)
  add_test(NAME weftforge_advance79_aicl_m11_tests
    COMMAND weftforge_advance79_aicl_m11_tests)
  # eightieth cut C group: advance80 tests.
  add_executable(weftforge_advance80_m9m10_tests
    tests/test_m8_m11_advance80_m9m10.cpp)
  target_include_directories(weftforge_advance80_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance80_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance80_m9m10_tests)
  add_test(NAME weftforge_advance80_m9m10_tests
    COMMAND weftforge_advance80_m9m10_tests)
  add_executable(weftforge_advance80_aicl_m11_tests
    tests/test_m8_m11_advance80_aicl_m11.cpp)
  target_include_directories(weftforge_advance80_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance80_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance80_aicl_m11_tests)
  add_test(NAME weftforge_advance80_aicl_m11_tests
    COMMAND weftforge_advance80_aicl_m11_tests)
  # eighty-first cut C group: advance81 tests.
  add_executable(weftforge_advance81_m9m10_tests
    tests/test_m8_m11_advance81_m9m10.cpp)
  target_include_directories(weftforge_advance81_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance81_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance81_m9m10_tests)
  add_test(NAME weftforge_advance81_m9m10_tests
    COMMAND weftforge_advance81_m9m10_tests)
  add_executable(weftforge_advance81_aicl_m11_tests
    tests/test_m8_m11_advance81_aicl_m11.cpp)
  target_include_directories(weftforge_advance81_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance81_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance81_aicl_m11_tests)
  add_test(NAME weftforge_advance81_aicl_m11_tests
    COMMAND weftforge_advance81_aicl_m11_tests)
  # eighty-second cut C group: advance82 tests.
  add_executable(weftforge_advance82_m9m10_tests
    tests/test_m8_m11_advance82_m9m10.cpp)
  target_include_directories(weftforge_advance82_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance82_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance82_m9m10_tests)
  add_test(NAME weftforge_advance82_m9m10_tests
    COMMAND weftforge_advance82_m9m10_tests)
  add_executable(weftforge_advance82_aicl_m11_tests
    tests/test_m8_m11_advance82_aicl_m11.cpp)
  target_include_directories(weftforge_advance82_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance82_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance82_aicl_m11_tests)
  add_test(NAME weftforge_advance82_aicl_m11_tests
    COMMAND weftforge_advance82_aicl_m11_tests)
  # eighty-third cut C group: advance83 tests.
  add_executable(weftforge_advance83_m9m10_tests
    tests/test_m8_m11_advance83_m9m10.cpp)
  target_include_directories(weftforge_advance83_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance83_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance83_m9m10_tests)
  add_test(NAME weftforge_advance83_m9m10_tests
    COMMAND weftforge_advance83_m9m10_tests)
  add_executable(weftforge_advance83_aicl_m11_tests
    tests/test_m8_m11_advance83_aicl_m11.cpp)
  target_include_directories(weftforge_advance83_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance83_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance83_aicl_m11_tests)
  add_test(NAME weftforge_advance83_aicl_m11_tests
    COMMAND weftforge_advance83_aicl_m11_tests)
  # eighty-fourth cut C group: advance84 tests.
  add_executable(weftforge_advance84_m9m10_tests
    tests/test_m8_m11_advance84_m9m10.cpp)
  target_include_directories(weftforge_advance84_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance84_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance84_m9m10_tests)
  add_test(NAME weftforge_advance84_m9m10_tests
    COMMAND weftforge_advance84_m9m10_tests)
  add_executable(weftforge_advance84_aicl_m11_tests
    tests/test_m8_m11_advance84_aicl_m11.cpp)
  target_include_directories(weftforge_advance84_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance84_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance84_aicl_m11_tests)
  add_test(NAME weftforge_advance84_aicl_m11_tests
    COMMAND weftforge_advance84_aicl_m11_tests)
  # eighty-fifth cut C group: advance85 tests.
  add_executable(weftforge_advance85_m9m10_tests
    tests/test_m8_m11_advance85_m9m10.cpp)
  target_include_directories(weftforge_advance85_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance85_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance85_m9m10_tests)
  add_test(NAME weftforge_advance85_m9m10_tests
    COMMAND weftforge_advance85_m9m10_tests)
  add_executable(weftforge_advance85_aicl_m11_tests
    tests/test_m8_m11_advance85_aicl_m11.cpp)
  target_include_directories(weftforge_advance85_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance85_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance85_aicl_m11_tests)
  add_test(NAME weftforge_advance85_aicl_m11_tests
    COMMAND weftforge_advance85_aicl_m11_tests)
  # eighty-sixth cut C group: advance86 tests.
  add_executable(weftforge_advance86_m9m10_tests
    tests/test_m8_m11_advance86_m9m10.cpp)
  target_include_directories(weftforge_advance86_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance86_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance86_m9m10_tests)
  add_test(NAME weftforge_advance86_m9m10_tests
    COMMAND weftforge_advance86_m9m10_tests)
  add_executable(weftforge_advance86_aicl_m11_tests
    tests/test_m8_m11_advance86_aicl_m11.cpp)
  target_include_directories(weftforge_advance86_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance86_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance86_aicl_m11_tests)
  add_test(NAME weftforge_advance86_aicl_m11_tests
    COMMAND weftforge_advance86_aicl_m11_tests)
  # eighty-seventh cut C group: advance87 tests.
  add_executable(weftforge_advance87_m9m10_tests
    tests/test_m8_m11_advance87_m9m10.cpp)
  target_include_directories(weftforge_advance87_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance87_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance87_m9m10_tests)
  add_test(NAME weftforge_advance87_m9m10_tests
    COMMAND weftforge_advance87_m9m10_tests)
  add_executable(weftforge_advance87_aicl_m11_tests
    tests/test_m8_m11_advance87_aicl_m11.cpp)
  target_include_directories(weftforge_advance87_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance87_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance87_aicl_m11_tests)
  add_test(NAME weftforge_advance87_aicl_m11_tests
    COMMAND weftforge_advance87_aicl_m11_tests)
  # eighty-eighth cut C group: advance88 tests.
  add_executable(weftforge_advance88_m9m10_tests
    tests/test_m8_m11_advance88_m9m10.cpp)
  target_include_directories(weftforge_advance88_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance88_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance88_m9m10_tests)
  add_test(NAME weftforge_advance88_m9m10_tests
    COMMAND weftforge_advance88_m9m10_tests)
  add_executable(weftforge_advance88_aicl_m11_tests
    tests/test_m8_m11_advance88_aicl_m11.cpp)
  target_include_directories(weftforge_advance88_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance88_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance88_aicl_m11_tests)
  add_test(NAME weftforge_advance88_aicl_m11_tests
    COMMAND weftforge_advance88_aicl_m11_tests)
  # eighty-ninth cut C group: advance89 tests.
  add_executable(weftforge_advance89_m9m10_tests
    tests/test_m8_m11_advance89_m9m10.cpp)
  target_include_directories(weftforge_advance89_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance89_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance89_m9m10_tests)
  add_test(NAME weftforge_advance89_m9m10_tests
    COMMAND weftforge_advance89_m9m10_tests)
  add_executable(weftforge_advance89_aicl_m11_tests
    tests/test_m8_m11_advance89_aicl_m11.cpp)
  target_include_directories(weftforge_advance89_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance89_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance89_aicl_m11_tests)
  add_test(NAME weftforge_advance89_aicl_m11_tests
    COMMAND weftforge_advance89_aicl_m11_tests)
  # ninetieth cut C group: advance90 tests.
  add_executable(weftforge_advance90_m9m10_tests
    tests/test_m8_m11_advance90_m9m10.cpp)
  target_include_directories(weftforge_advance90_m9m10_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance90_m9m10_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance90_m9m10_tests)
  add_test(NAME weftforge_advance90_m9m10_tests
    COMMAND weftforge_advance90_m9m10_tests)
  add_executable(weftforge_advance90_aicl_m11_tests
    tests/test_m8_m11_advance90_aicl_m11.cpp)
  target_include_directories(weftforge_advance90_aicl_m11_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance90_aicl_m11_tests PRIVATE
    Threads::Threads)
  wf_apply_warnings(weftforge_advance90_aicl_m11_tests)
  add_test(NAME weftforge_advance90_aicl_m11_tests
    COMMAND weftforge_advance90_aicl_m11_tests)
  # ninety-first cut C group: advance91 tests.
  add_executable(weftforge_advance91_m9m10_tests
    tests/test_m8_m11_advance91_m9m10.cpp)
  target_include_directories(weftforge_advance91_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance91_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance91_m9m10_tests)
  add_test(NAME weftforge_advance91_m9m10_tests
    COMMAND weftforge_advance91_m9m10_tests)
  add_executable(weftforge_advance91_aicl_m11_tests
    tests/test_m8_m11_advance91_aicl_m11.cpp)
  target_include_directories(weftforge_advance91_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance91_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance91_aicl_m11_tests)
  add_test(NAME weftforge_advance91_aicl_m11_tests
    COMMAND weftforge_advance91_aicl_m11_tests)
  # ninety-second cut C group: advance92 tests.
  add_executable(weftforge_advance92_m9m10_tests
    tests/test_m8_m11_advance92_m9m10.cpp)
  target_include_directories(weftforge_advance92_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance92_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance92_m9m10_tests)
  add_test(NAME weftforge_advance92_m9m10_tests
    COMMAND weftforge_advance92_m9m10_tests)
  add_executable(weftforge_advance92_aicl_m11_tests
    tests/test_m8_m11_advance92_aicl_m11.cpp)
  target_include_directories(weftforge_advance92_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance92_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance92_aicl_m11_tests)
  add_test(NAME weftforge_advance92_aicl_m11_tests
    COMMAND weftforge_advance92_aicl_m11_tests)
  # ninety-third cut C group: advance93 tests.
  add_executable(weftforge_advance93_m9m10_tests
    tests/test_m8_m11_advance93_m9m10.cpp)
  target_include_directories(weftforge_advance93_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance93_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance93_m9m10_tests)
  add_test(NAME weftforge_advance93_m9m10_tests
    COMMAND weftforge_advance93_m9m10_tests)
  add_executable(weftforge_advance93_aicl_m11_tests
    tests/test_m8_m11_advance93_aicl_m11.cpp)
  target_include_directories(weftforge_advance93_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance93_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance93_aicl_m11_tests)
  add_test(NAME weftforge_advance93_aicl_m11_tests
    COMMAND weftforge_advance93_aicl_m11_tests)
  # ninety-fourth cut C group: advance94 tests.
  add_executable(weftforge_advance94_m9m10_tests
    tests/test_m8_m11_advance94_m9m10.cpp)
  target_include_directories(weftforge_advance94_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance94_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance94_m9m10_tests)
  add_test(NAME weftforge_advance94_m9m10_tests
    COMMAND weftforge_advance94_m9m10_tests)
  add_executable(weftforge_advance94_aicl_m11_tests
    tests/test_m8_m11_advance94_aicl_m11.cpp)
  target_include_directories(weftforge_advance94_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance94_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance94_aicl_m11_tests)
  add_test(NAME weftforge_advance94_aicl_m11_tests
    COMMAND weftforge_advance94_aicl_m11_tests)
  # ninety-fifth cut C group: advance95 tests.
  add_executable(weftforge_advance95_m9m10_tests
    tests/test_m8_m11_advance95_m9m10.cpp)
  target_include_directories(weftforge_advance95_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance95_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance95_m9m10_tests)
  add_test(NAME weftforge_advance95_m9m10_tests
    COMMAND weftforge_advance95_m9m10_tests)
  add_executable(weftforge_advance95_aicl_m11_tests
    tests/test_m8_m11_advance95_aicl_m11.cpp)
  target_include_directories(weftforge_advance95_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance95_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance95_aicl_m11_tests)
  add_test(NAME weftforge_advance95_aicl_m11_tests
    COMMAND weftforge_advance95_aicl_m11_tests)
  # ninety-sixth cut C group: advance96 tests.
  add_executable(weftforge_advance96_m9m10_tests
    tests/test_m8_m11_advance96_m9m10.cpp)
  target_include_directories(weftforge_advance96_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance96_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance96_m9m10_tests)
  add_test(NAME weftforge_advance96_m9m10_tests
    COMMAND weftforge_advance96_m9m10_tests)
  add_executable(weftforge_advance96_aicl_m11_tests
    tests/test_m8_m11_advance96_aicl_m11.cpp)
  target_include_directories(weftforge_advance96_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance96_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance96_aicl_m11_tests)
  add_test(NAME weftforge_advance96_aicl_m11_tests
    COMMAND weftforge_advance96_aicl_m11_tests)
  # ninety-seventh cut C group: advance97 tests.
  add_executable(weftforge_advance97_m9m10_tests
    tests/test_m8_m11_advance97_m9m10.cpp)
  target_include_directories(weftforge_advance97_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance97_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance97_m9m10_tests)
  add_test(NAME weftforge_advance97_m9m10_tests
    COMMAND weftforge_advance97_m9m10_tests)
  add_executable(weftforge_advance97_aicl_m11_tests
    tests/test_m8_m11_advance97_aicl_m11.cpp)
  target_include_directories(weftforge_advance97_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance97_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance97_aicl_m11_tests)
  add_test(NAME weftforge_advance97_aicl_m11_tests
    COMMAND weftforge_advance97_aicl_m11_tests)
  # ninety-eighth cut C group: advance98 tests.
  add_executable(weftforge_advance98_m9m10_tests
    tests/test_m8_m11_advance98_m9m10.cpp)
  target_include_directories(weftforge_advance98_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance98_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance98_m9m10_tests)
  add_test(NAME weftforge_advance98_m9m10_tests
    COMMAND weftforge_advance98_m9m10_tests)
  add_executable(weftforge_advance98_aicl_m11_tests
    tests/test_m8_m11_advance98_aicl_m11.cpp)
  target_include_directories(weftforge_advance98_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance98_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance98_aicl_m11_tests)
  add_test(NAME weftforge_advance98_aicl_m11_tests
    COMMAND weftforge_advance98_aicl_m11_tests)
  # ninety-eighth cut B group (X4): native Metal RHI
  # first step data model tests (device/queue/command
  # buffer model, generational handles). Non-APPLE the
  # test includes the .mm skeleton directly (named
  # unavailable branch); on APPLE the .mm links in
  # with -fobjc-arc + Foundation/Metal. Mac
  # real-machine run and real GPU NOT_VERIFIED.
  add_executable(weftforge_metal_rhi98_tests
    tests/test_metal_rhi98.cpp)
  if(APPLE)
    enable_language(OBJCXX)
    target_sources(weftforge_metal_rhi98_tests PRIVATE
      src/render/metal_rhi98.mm)
    set_source_files_properties(src/render/metal_rhi98.mm
      PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
    target_link_libraries(weftforge_metal_rhi98_tests
      PRIVATE "-framework Foundation" "-framework Metal")
  endif()
  target_include_directories(weftforge_metal_rhi98_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_metal_rhi98_tests)
  add_test(NAME weftforge_metal_rhi98_tests
    COMMAND weftforge_metal_rhi98_tests)
  # ninety-ninth cut C group: advance99 tests.
  add_executable(weftforge_advance99_m9m10_tests
    tests/test_m8_m11_advance99_m9m10.cpp)
  target_include_directories(weftforge_advance99_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance99_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance99_m9m10_tests)
  add_test(NAME weftforge_advance99_m9m10_tests
    COMMAND weftforge_advance99_m9m10_tests)
  add_executable(weftforge_advance99_aicl_m11_tests
    tests/test_m8_m11_advance99_aicl_m11.cpp)
  target_include_directories(weftforge_advance99_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance99_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance99_aicl_m11_tests)
  add_test(NAME weftforge_advance99_aicl_m11_tests
    COMMAND weftforge_advance99_aicl_m11_tests)
  # hundredth cut C group: advance100 tests.
  add_executable(weftforge_advance100_m9m10_tests
    tests/test_m8_m11_advance100_m9m10.cpp)
  target_include_directories(weftforge_advance100_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance100_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance100_m9m10_tests)
  add_test(NAME weftforge_advance100_m9m10_tests
    COMMAND weftforge_advance100_m9m10_tests)
  add_executable(weftforge_advance100_aicl_m11_tests
    tests/test_m8_m11_advance100_aicl_m11.cpp)
  target_include_directories(weftforge_advance100_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance100_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance100_aicl_m11_tests)
  add_test(NAME weftforge_advance100_aicl_m11_tests
    COMMAND weftforge_advance100_aicl_m11_tests)
  # one-hundred-first cut C group: advance101 tests.
  add_executable(weftforge_advance101_m9m10_tests
    tests/test_m8_m11_advance101_m9m10.cpp)
  target_include_directories(weftforge_advance101_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance101_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance101_m9m10_tests)
  add_test(NAME weftforge_advance101_m9m10_tests
    COMMAND weftforge_advance101_m9m10_tests)
  add_executable(weftforge_advance101_aicl_m11_tests
    tests/test_m8_m11_advance101_aicl_m11.cpp)
  target_include_directories(weftforge_advance101_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance101_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance101_aicl_m11_tests)
  add_test(NAME weftforge_advance101_aicl_m11_tests
    COMMAND weftforge_advance101_aicl_m11_tests)
  # one-hundred-second cut: editor102 CJK atlas data
  # layer + advance102 tests (glyph rasterization,
  # real window and real GPU NOT_VERIFIED).
  add_executable(weftforge_editor102_tests
    tests/test_editor102.cpp)
  target_include_directories(weftforge_editor102_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor102_tests)
  add_test(NAME weftforge_editor102_tests
    COMMAND weftforge_editor102_tests)
  add_executable(weftforge_advance102_m9m10_tests
    tests/test_m8_m11_advance102_m9m10.cpp)
  target_include_directories(weftforge_advance102_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance102_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance102_m9m10_tests)
  add_test(NAME weftforge_advance102_m9m10_tests
    COMMAND weftforge_advance102_m9m10_tests)
  add_executable(weftforge_advance102_aicl_m11_tests
    tests/test_m8_m11_advance102_aicl_m11.cpp)
  target_include_directories(weftforge_advance102_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance102_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance102_aicl_m11_tests)
  add_test(NAME weftforge_advance102_aicl_m11_tests
    COMMAND weftforge_advance102_aicl_m11_tests)
  # one-hundred-third cut: editor103 real cmap read +
  # glyf raster + ImGui atlas merge plan data layer
  # + advance103 tests (CFF CJK raster, real window
  # and real GPU NOT_VERIFIED).
  add_executable(weftforge_editor103_tests
    tests/test_editor103.cpp)
  target_include_directories(weftforge_editor103_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor103_tests)
  add_test(NAME weftforge_editor103_tests
    COMMAND weftforge_editor103_tests)
  add_executable(weftforge_advance103_m9m10_tests
    tests/test_m8_m11_advance103_m9m10.cpp)
  target_include_directories(weftforge_advance103_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance103_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance103_m9m10_tests)
  add_test(NAME weftforge_advance103_m9m10_tests
    COMMAND weftforge_advance103_m9m10_tests)
  add_executable(weftforge_advance103_aicl_m11_tests
    tests/test_m8_m11_advance103_aicl_m11.cpp)
  target_include_directories(weftforge_advance103_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance103_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance103_aicl_m11_tests)
  add_test(NAME weftforge_advance103_aicl_m11_tests
    COMMAND weftforge_advance103_aicl_m11_tests)
  # one-hundred-fourth cut: editor104 CFF Type2
  # charstring CJK raster bridge + advance104 tests
  # (real window and real GPU NOT_VERIFIED).
  add_executable(weftforge_editor104_tests
    tests/test_editor104.cpp)
  target_include_directories(weftforge_editor104_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_editor104_tests)
  add_test(NAME weftforge_editor104_tests
    COMMAND weftforge_editor104_tests)
  add_executable(weftforge_advance104_m9m10_tests
    tests/test_m8_m11_advance104_m9m10.cpp)
  target_include_directories(weftforge_advance104_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance104_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance104_m9m10_tests)
  add_test(NAME weftforge_advance104_m9m10_tests
    COMMAND weftforge_advance104_m9m10_tests)
  add_executable(weftforge_advance104_aicl_m11_tests
    tests/test_m8_m11_advance104_aicl_m11.cpp)
  target_include_directories(weftforge_advance104_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance104_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance104_aicl_m11_tests)
  add_test(NAME weftforge_advance104_aicl_m11_tests
    COMMAND weftforge_advance104_aicl_m11_tests)
  # one-hundred-fifth cut: editor105 CJK raster
  # merged into ImGui atlas headless + advance105
  # tests (real window and real GPU NOT_VERIFIED).
  add_executable(weftforge_editor105_tests
    tests/test_editor105.cpp)
  target_include_directories(weftforge_editor105_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui)
  target_link_libraries(weftforge_editor105_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor105_tests)
  add_test(NAME weftforge_editor105_tests
    COMMAND weftforge_editor105_tests)
  add_executable(weftforge_advance105_m9m10_tests
    tests/test_m8_m11_advance105_m9m10.cpp)
  target_include_directories(weftforge_advance105_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance105_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance105_m9m10_tests)
  add_test(NAME weftforge_advance105_m9m10_tests
    COMMAND weftforge_advance105_m9m10_tests)
  add_executable(weftforge_advance105_aicl_m11_tests
    tests/test_m8_m11_advance105_aicl_m11.cpp)
  target_include_directories(weftforge_advance105_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance105_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance105_aicl_m11_tests)
  add_test(NAME weftforge_advance105_aicl_m11_tests
    COMMAND weftforge_advance105_aicl_m11_tests)
  # one-hundred-sixth cut: editor106 Chinese UI
  # copy layer (i18n table, language switch, cmap
  # coverage, zh menu frame headless) + advance106
  # tests (real window and real GPU NOT_VERIFIED).
  add_executable(weftforge_editor106_tests
    tests/test_editor106.cpp)
  target_include_directories(weftforge_editor106_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui)
  target_link_libraries(weftforge_editor106_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor106_tests)
  add_test(NAME weftforge_editor106_tests
    COMMAND weftforge_editor106_tests)
  add_executable(weftforge_advance106_m9m10_tests
    tests/test_m8_m11_advance106_m9m10.cpp)
  target_include_directories(weftforge_advance106_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance106_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance106_m9m10_tests)
  add_test(NAME weftforge_advance106_m9m10_tests
    COMMAND weftforge_advance106_m9m10_tests)
  add_executable(weftforge_advance106_aicl_m11_tests
    tests/test_m8_m11_advance106_aicl_m11.cpp)
  target_include_directories(weftforge_advance106_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance106_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance106_aicl_m11_tests)
  add_test(NAME weftforge_advance106_aicl_m11_tests
    COMMAND weftforge_advance106_aicl_m11_tests)
  # one-hundred-seventh cut: advance107 tests
  # (M9 seventeenth-round fresh, M10 154 stages;
  # real GPU and hardware encode NOT_VERIFIED).
  add_executable(weftforge_advance107_m9m10_tests
    tests/test_m8_m11_advance107_m9m10.cpp)
  target_include_directories(weftforge_advance107_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance107_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance107_m9m10_tests)
  add_test(NAME weftforge_advance107_m9m10_tests
    COMMAND weftforge_advance107_m9m10_tests)
  add_executable(weftforge_advance107_aicl_m11_tests
    tests/test_m8_m11_advance107_aicl_m11.cpp)
  target_include_directories(weftforge_advance107_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance107_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance107_aicl_m11_tests)
  add_test(NAME weftforge_advance107_aicl_m11_tests
    COMMAND weftforge_advance107_aicl_m11_tests)
  # one-hundred-eighth cut: editor108 theme system
  # (dark/light/high-contrast token layer, WCAG
  # contrast gates, ImGui style mapping, headless
  # frames; real window NOT_VERIFIED) + advance108
  # tests (M9 seventeenth-round closure summary,
  # M10 156 stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_editor108_tests
    tests/test_editor108.cpp)
  target_include_directories(weftforge_editor108_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui)
  target_link_libraries(weftforge_editor108_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor108_tests)
  add_test(NAME weftforge_editor108_tests
    COMMAND weftforge_editor108_tests)
  add_executable(weftforge_advance108_m9m10_tests
    tests/test_m8_m11_advance108_m9m10.cpp)
  target_include_directories(weftforge_advance108_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance108_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance108_m9m10_tests)
  add_test(NAME weftforge_advance108_m9m10_tests
    COMMAND weftforge_advance108_m9m10_tests)
  add_executable(weftforge_advance108_aicl_m11_tests
    tests/test_m8_m11_advance108_aicl_m11.cpp)
  target_include_directories(weftforge_advance108_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance108_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance108_aicl_m11_tests)
  add_test(NAME weftforge_advance108_aicl_m11_tests
    COMMAND weftforge_advance108_aicl_m11_tests)
  # one-hundred-ninth cut: editor109 theme wired
  # into EditorApp/UiContext (DPI reset theme-aware,
  # View > Theme menu, theme ini persistence,
  # headless whole-window three-theme frames; real
  # window NOT_VERIFIED) + advance109 tests (M9
  # eighteenth-round synthetic, M10 158 stages; real
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor109_tests
    tests/test_editor109.cpp
    src/editor/ui_context.cpp)
  target_include_directories(weftforge_editor109_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui)
  target_link_libraries(weftforge_editor109_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor109_tests)
  add_test(NAME weftforge_editor109_tests
    COMMAND weftforge_editor109_tests)
  # one-hundred-tenth cut B group: editor110
  # unified settings panel data layer (theme /
  # language / DPI / shortcut rebind conflicts /
  # layout visibility, settings ini persistence,
  # headless panel frames; panel not yet mounted
  # in EditorApp, real window NOT_VERIFIED).
  add_executable(weftforge_editor110_tests
    tests/test_editor110.cpp)
  target_include_directories(weftforge_editor110_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb)
  target_link_libraries(weftforge_editor110_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor110_tests)
  add_test(NAME weftforge_editor110_tests
    COMMAND weftforge_editor110_tests)
  # one-hundred-eleventh cut B group: editor111
  # settings panel mounted in EditorApp (app
  # registry 65 -> 66, settings hidden by default,
  # stubs 0) + language applied to menu/panel
  # copy, shortcut rebinds dispatched, settings
  # DPI applied to UiContext, layout visibility
  # applied to the dock; headless whole-window
  # zh/light frames, real window NOT_VERIFIED.
  add_executable(weftforge_editor111_tests
    tests/test_editor111.cpp
    src/editor/ui_context.cpp)
  target_include_directories(weftforge_editor111_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb)
  target_link_libraries(weftforge_editor111_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor111_tests)
  add_test(NAME weftforge_editor111_tests
    COMMAND weftforge_editor111_tests)
  # one-hundred-twelfth cut B group: editor112
  # CJK glyphs merged into the real UiContext
  # font atlas (112-entry app i18n table, every
  # non-ASCII zh codepoint as a real ImFont glyph,
  # system font read-only in place); headless zh
  # whole-window frame on the true atlas, real
  # window / GPU upload NOT_VERIFIED.
  add_executable(weftforge_editor112_tests
    tests/test_editor112.cpp
    src/editor/ui_context.cpp)
  target_include_directories(weftforge_editor112_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb)
  target_link_libraries(weftforge_editor112_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor112_tests)
  add_test(NAME weftforge_editor112_tests
    COMMAND weftforge_editor112_tests)
  # one-hundred-thirteenth cut B group: editor113
  # glyf outlines into the UiContext font atlas
  # (outline-kind probe routes glyf YaHei/PingFang
  # faces through cut 103 and CFF faces through
  # cut 104 into the same cut-112 merge core;
  # pipeline verified on DejaVu simple+composite,
  # CJK glyf pixels / Win+Mac zh NOT_VERIFIED).
  add_executable(weftforge_editor113_tests
    tests/test_editor113.cpp
    src/editor/ui_context.cpp)
  target_include_directories(weftforge_editor113_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb)
  target_link_libraries(weftforge_editor113_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor113_tests)
  add_test(NAME weftforge_editor113_tests
    COMMAND weftforge_editor113_tests)
  # one-hundred-fourteenth cut B group: editor114
  # command palette data layer + headless render
  # (actions54/shortcuts73 + 66 registry panels +
  # settings switches aggregated, fuzzy subsequence
  # search incl. Chinese copy, wrap-around keyboard
  # state machine, Ctrl+Shift+P primary already
  # registered / Ctrl+P alias unregistered, dispatch
  # to dispatch93/actions54/settings110 backends;
  # not mounted in EditorApp, real window / click /
  # key / GPU NOT_VERIFIED).
  add_executable(weftforge_editor114_tests
    tests/test_editor114.cpp
    src/editor/ui_context.cpp)
  target_include_directories(weftforge_editor114_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb)
  target_link_libraries(weftforge_editor114_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor114_tests)
  add_test(NAME weftforge_editor114_tests
    COMMAND weftforge_editor114_tests)
  # one-hundred-fifteenth cut B group: editor115
  # command palette mounted in EditorApp (Ctrl+P
  # alias registered in the app table 30 over the
  # historical 29, dispatch93 alias coverage,
  # centered overlay + focus/input routing, row
  # click executes, authored palette zh codepoints
  # merged into the UiContext CJK atlas; real
  # window / click / key / GPU NOT_VERIFIED).
  add_executable(weftforge_editor115_tests
    tests/test_editor115.cpp
    src/editor/ui_context.cpp)
  target_include_directories(weftforge_editor115_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb)
  target_link_libraries(weftforge_editor115_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor115_tests)
  add_test(NAME weftforge_editor115_tests
    COMMAND weftforge_editor115_tests)
  # one-hundred-sixteenth cut B group: editor116
  # undo history panel data layer + headless
  # render (entry list / cursor / undo-redo
  # counts, transactional jump-to with named
  # refusals and rollback, branch retention
  # never silently dropped, real Command
  # adapter; NOT registered as a 67th panel,
  # registry / View menu / dock seed stay 66,
  # not mounted in EditorApp, real window /
  # click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor116_tests
    tests/test_editor116.cpp
    src/editor/ui_context.cpp
    src/editor/document.cpp
    src/editor/commands.cpp
    src/editor/id.cpp
    src/core/math.cpp)
  target_include_directories(weftforge_editor116_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb)
  target_link_libraries(weftforge_editor116_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor116_tests)
  add_test(NAME weftforge_editor116_tests
    COMMAND weftforge_editor116_tests)
  # one-hundred-seventeenth cut B group: editor117
  # undo history registered as 67th panel +
  # mounted in EditorApp (app registry 66->67,
  # View menu / dock seed / settings visibility
  # / i18n 113 / command palette 112 ripples,
  # historical counts scoped unchanged, live
  # timeline is the 116 model over real
  # Command/EditorDocument; real window /
  # click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor117_tests
    tests/test_editor117.cpp
    src/editor/ui_context.cpp
    src/editor/document.cpp
    src/editor/commands.cpp
    src/editor/id.cpp
    src/core/math.cpp)
  target_include_directories(weftforge_editor117_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb)
  target_link_libraries(weftforge_editor117_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor117_tests)
  add_test(NAME weftforge_editor117_tests
    COMMAND weftforge_editor117_tests)
  # one-hundred-eighteenth cut B group: editor118
  # recent files / project browser registered as
  # 68th panel + mounted in EditorApp (app registry
  # 67->68, View menu / dock seed / settings
  # visibility / i18n 114 / command palette 113
  # ripples, historical counts scoped unchanged,
  # recent list dedup/capacity/pinned/missing/
  # serialization, project browser marker +
  # classification; real window / click / GPU
  # NOT_VERIFIED).
  add_executable(weftforge_editor118_tests
    tests/test_editor118.cpp
    src/editor/ui_context.cpp)
  target_include_directories(weftforge_editor118_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb)
  target_link_libraries(weftforge_editor118_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor118_tests)
  add_test(NAME weftforge_editor118_tests
    COMMAND weftforge_editor118_tests)
  # one-hundred-nineteenth cut B group: editor119
  # recent-list ini persistence host wiring (fifth
  # versioned sibling shuttleforge_editor_recent
  # .v1.ini under the opt-in host directory,
  # startup Disabled/SeedDefault/LoadExisting/
  # RefusedNamed, malformed file named refusal
  # preserved byte-identical, record/pin/shutdown
  # atomic write-back only on clean seed/load,
  # startup session merge; real window / click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor119_tests
    tests/test_editor119.cpp
    src/editor/ui_context.cpp
    src/core/filesystem.cpp)
  target_include_directories(weftforge_editor119_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb)
  target_link_libraries(weftforge_editor119_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor119_tests)
  add_test(NAME weftforge_editor119_tests
    COMMAND weftforge_editor119_tests)
  # one-hundred-twentieth cut B group: editor120
  # toast / notification overlay (queue levels /
  # timeout expiry / action dispatch / close /
  # capacity eviction counted / dedup merge
  # counted, bottom-right themed stack, authored
  # zh copy in the CJK atlas; overlay not a
  # registered panel, registry stays 68; real
  # window / click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor120_tests
    tests/test_editor120.cpp
    src/editor/ui_context.cpp)
  target_include_directories(weftforge_editor120_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb)
  target_link_libraries(weftforge_editor120_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor120_tests)
  add_test(NAME weftforge_editor120_tests
    COMMAND weftforge_editor120_tests)
  # one-hundred-twenty-first cut B group: editor121
  # drag-and-drop file import data layer
  # (extension + magic classification, drop queue
  # failure isolation / duplicate / capacity,
  # .wmfproj delegation to the import55 queue,
  # hover state machine + zone verdicts, hover
  # overlay, toast120 result spec, authored zh
  # copy in the CJK atlas; behaviour + overlay
  # not a registered panel, registry stays 68;
  # real window / OS drag-and-drop / import /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor121_tests
    tests/test_editor121.cpp
    src/editor/ui_context.cpp)
  target_include_directories(weftforge_editor121_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb)
  target_link_libraries(weftforge_editor121_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor121_tests)
  add_test(NAME weftforge_editor121_tests
    COMMAND weftforge_editor121_tests)
  # one-hundred-twenty-second cut B group:
  # editor122 platform drag-source wiring data
  # layer (Win32 WM_DROPFILES DragQueryFile
  # model + mock HDROP extraction, Cocoa
  # NSDragging pasteboard file-URL model, X11
  # Xdnd session/uri-list/INCR parse, adapter
  # into the 121 hover machine and drop_files121
  # entry; behaviour + overlay not a registered
  # panel, registry stays 68; real Win32/Cocoa/
  # X11 drag-and-drop on a real window
  # NOT_VERIFIED).
  add_executable(weftforge_editor122_tests
    tests/test_editor122.cpp)
  target_include_directories(weftforge_editor122_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui)
  target_link_libraries(weftforge_editor122_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor122_tests)
  add_test(NAME weftforge_editor122_tests
    COMMAND weftforge_editor122_tests)
  # one-hundred-twenty-third cut B group: editor123
  # autosave / crash-recovery data layer (interval
  # config bound refusals, dirty tracking tied to
  # the 116 save point, injected-clock due
  # judgement with refusal backoff and prompt
  # pending block, strict recovery-file
  # serialization round-trip + malformed named
  # refusals, new/old comparison, recover /
  # discard / later prompt transactions, prompt
  # overlay + toast120 specs, authored zh copy in
  # the CJK atlas; behaviour + overlay not a
  # registered panel, registry stays 68; real
  # window / click / GPU / real crash-recovery
  # flow NOT_VERIFIED).
  add_executable(weftforge_editor123_tests
    tests/test_editor123.cpp
    src/editor/ui_context.cpp)
  target_include_directories(weftforge_editor123_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb)
  target_link_libraries(weftforge_editor123_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor123_tests)
  add_test(NAME weftforge_editor123_tests
    COMMAND weftforge_editor123_tests)
  # one-hundred-twenty-fourth cut B group: editor124
  # autosave config into settings110 model + ini
  # (enabled / interval 5..3600 whole seconds /
  # payload cap 1KiB..64MiB fifth ini block, legacy
  # pre-124 file loads defaults, malformed block
  # refused named file preserved, four startup
  # states shutdown clean-only write, bridge
  # transactions model<->live scheduler together or
  # neither, bilingual Autosave panel section zh
  # copy in CJK atlas; behaviour not a registered
  # panel, registry stays 68; real window / click /
  # GPU / real crash-recovery flow NOT_VERIFIED).
  add_executable(weftforge_editor124_tests
    tests/test_editor124.cpp
    src/editor/ui_context.cpp)
  target_include_directories(weftforge_editor124_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb)
  target_link_libraries(weftforge_editor124_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor124_tests)
  add_test(NAME weftforge_editor124_tests
    COMMAND weftforge_editor124_tests)
  # one-hundred-twenty-fifth cut B group: editor125
  # multi-document tabs data layer (open focuses
  # existing path no duplicate, transactional
  # switch unique active, per-document save-point
  # dirty mirroring 116, close confirmation state
  # machine modal refusals save/discard/cancel,
  # capacity bound, title disambiguation, session
  # serialization round-trip + malformed named
  # refusals, tab bar + confirmation card zh copy
  # in CJK atlas; chrome/overlay not a registered
  # panel, registry stays 68; autosave recovery
  # single slot per project, real window / click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor125_tests
    tests/test_editor125.cpp
    src/editor/ui_context.cpp)
  target_include_directories(weftforge_editor125_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb)
  target_link_libraries(weftforge_editor125_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor125_tests)
  add_test(NAME weftforge_editor125_tests
    COMMAND weftforge_editor125_tests)
  # one-hundred-twenty-sixth cut B group: editor126
  # multi-document autosave slots + session
  # persistence (per-tab recovery slot + scheduler,
  # inactive dirty tab due judgement, prompt queue
  # recover/discard/later-rotate transactions,
  # strict session format + honest untitled
  # content references + prompt overrides, session
  # ini sixth sibling four startup states,
  # restore plan, prompt-queue card zh copy in CJK
  # atlas; behaviour + overlay not a registered
  # panel, registry stays 68; real window / click
  # / GPU / real crash flow NOT_VERIFIED).
  add_executable(weftforge_editor126_tests
    tests/test_editor126.cpp
    src/editor/ui_context.cpp)
  target_include_directories(weftforge_editor126_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb)
  target_link_libraries(weftforge_editor126_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor126_tests)
  add_test(NAME weftforge_editor126_tests
    COMMAND weftforge_editor126_tests)
  # one-hundred-twenty-seventh cut B group: editor127
  # global find and replace overlay (three-source
  # search entity names / script contents / asset
  # names, match-case + whole-word, preview list
  # source/position/context, transactional
  # replace-all all-or-nothing named refusals,
  # one History116 undo entry, Ctrl+Shift+F chord
  # check; overlay not a registered panel,
  # registry stays 68, zh copy reuses merged CJK
  # glyphs merge unchanged, EditorApp not mounted,
  # real window / click / key / GPU NOT_VERIFIED).
  add_executable(weftforge_editor127_tests
    tests/test_editor127.cpp
    src/editor/ui_context.cpp)
  target_include_directories(weftforge_editor127_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb)
  target_link_libraries(weftforge_editor127_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor127_tests)
  add_test(NAME weftforge_editor127_tests
    COMMAND weftforge_editor127_tests)
  # one-hundred-twenty-eighth cut B group: editor128
  # global find/replace overlay mounted in
  # EditorApp (Ctrl+H / Ctrl+Shift+H registered in
  # the app table 32 over the historical 29, held
  # chord named refusal other chord still
  # registers, real corpus document entities /
  # script file contents / manifest asset names,
  # transactional replace-all one History116
  # entry undo/redo whole batch stale refusals,
  # overlay frame-end focus/input routing Escape
  # close; overlay not a registered panel,
  # registry stays 68, zh copy reuses merged CJK
  # glyphs merge unchanged, real window / click /
  # key / GPU NOT_VERIFIED).
  add_executable(weftforge_editor128_tests
    tests/test_editor128.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/editor/document_io.cpp
    src/editor/asset_library.cpp
    src/core/filesystem.cpp
    src/core/sha256.cpp
    src/core/result.cpp
    src/core/math.cpp)
  target_include_directories(weftforge_editor128_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor128_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor128_tests)
  add_test(NAME weftforge_editor128_tests
    COMMAND weftforge_editor128_tests)
  # one-hundred-twenty-ninth cut B group: editor129
  # scene outline minimap navigation embedded in
  # the Hierarchy panel (top-down entity
  # distribution, world/map transform pan zoom
  # fit, click select + locate, viewport box,
  # category shape + monochrome theme tokens,
  # outline linkage both ways; a section of an
  # existing panel, not registered, registry
  # stays 68, zh copy reuses merged CJK glyphs
  # merge unchanged, Debug Minimap chunk view
  # untouched, real window / click / wheel / GPU
  # NOT_VERIFIED).
  add_executable(weftforge_editor129_tests
    tests/test_editor129.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp)
  target_include_directories(weftforge_editor129_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor129_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor129_tests)
  add_test(NAME weftforge_editor129_tests
    COMMAND weftforge_editor129_tests)
  # one-hundred-thirtieth cut B group: editor130
  # camera bookmarks embedded in the Viewport
  # panel (named wf::Camera viewpoints, save /
  # jump / rename / remove, Ctrl+digit jump and
  # Ctrl+Shift+digit save slot chords app table
  # 50 over historical 29, seventh ini sibling
  # four-state persistence; a section of an
  # existing panel, not registered, registry
  # stays 68, zh copy reuses merged CJK glyphs
  # merge unchanged, real window / click / key /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor130_tests
    tests/test_editor130.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp)
  target_include_directories(weftforge_editor130_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor130_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor130_tests)
  add_test(NAME weftforge_editor130_tests
    COMMAND weftforge_editor130_tests)
  # one-hundred-thirty-first cut B group:
  # editor131 measure tool embedded in the
  # Viewport panel (two-point distance with
  # horizontal/vertical components, three-point
  # angle, polygon 3D + projected area, cm/m/km
  # units, entity/grid snap, measurement list;
  # section + overlay of an existing panel, not
  # registered, registry stays 68, zh copy
  # reuses merged CJK glyphs merge unchanged,
  # real window / click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor131_tests
    tests/test_editor131.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp)
  target_include_directories(weftforge_editor131_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor131_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor131_tests)
  add_test(NAME weftforge_editor131_tests
    COMMAND weftforge_editor131_tests)
  # one-hundred-thirty-second cut B group:
  # editor132 measure viewport click placement
  # (screen -> ray through the live wf::Camera
  # and viewport rectangle, entity-box / ground
  # picking, 131 snap entity-over-grid, armed
  # place/cancel/finish state machine routed in
  # EditorApp viewport mouse/keyboard with
  # gizmo/orbit suppression; section + overlay
  # of an existing panel, not registered,
  # registry stays 68, zh copy reuses merged CJK
  # glyphs merge unchanged, real window / click
  # / GPU NOT_VERIFIED).
  add_executable(weftforge_editor132_tests
    tests/test_editor132.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor132_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor132_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor132_tests)
  add_test(NAME weftforge_editor132_tests
    COMMAND weftforge_editor132_tests)
  # editor134 layers/visibility groups
  # (ordered layer table + unique entity
  # assignment, hidden layer not visible/not
  # selectable, locked layer not editable,
  # strict serialization; Hierarchy panel
  # section, not registered, registry stays
  # 68, zh copy reuses merged glyphs merge
  # unchanged, EditorApp mount pending, real
  # window / click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor134_tests
    tests/test_editor134.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor134_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor134_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor134_tests)
  add_test(NAME weftforge_editor134_tests
    COMMAND weftforge_editor134_tests)
  # editor135 layers mount + ini sibling
  # (134th-cut layers section live in the
  # Hierarchy panel, hidden-layer selection
  # prune/refusal and locked-layer edit gate
  # wired, eighth ini sibling four-state
  # persistence malformed preserved
  # byte-identical shutdown clean-only
  # write-back; section not registered,
  # registry stays 68, zh copy reuses merged
  # glyphs merge unchanged, real window /
  # click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor135_tests
    tests/test_editor135.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor135_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor135_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor135_tests)
  add_test(NAME weftforge_editor135_tests
    COMMAND weftforge_editor135_tests)
  # editor136 prefab override diff/revert
  # (base-vs-override diff rows incl. named
  # dangling/redundant states, single-field /
  # node / whole-instance / batch revert
  # transactions with receipts and restore;
  # section of the existing Prefab panel, not
  # registered, registry stays 68, English copy
  # matching the panel so CJK merge unchanged,
  # real window / click / GPU / scene
  # instantiation NOT_VERIFIED).
  add_executable(weftforge_editor136_tests
    tests/test_editor136.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor136_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor136_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor136_tests)
  add_test(NAME weftforge_editor136_tests
    COMMAND weftforge_editor136_tests)
  # editor137 asset reference graph (who
  # references whom in/out queries with source
  # locations, orphans, named cycle paths,
  # dangling rows kept, transactional add/remove
  # /batch/sync, strict serialization round-trip
  # with named malformed refusals; section of
  # the existing Content Browser panel, not
  # registered, registry stays 68, English copy
  # matching the panel so CJK merge unchanged,
  # edge extraction NOT_DONE, real window /
  # click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor137_tests
    tests/test_editor137.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor137_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor137_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor137_tests)
  add_test(NAME weftforge_editor137_tests
    COMMAND weftforge_editor137_tests)
  # editor138 asset edge extractor (material /
  # prefab / scene-doc / scene-JSON text
  # reference fields parsed into the 137 asset
  # reference graph, resolution by id/path,
  # unresolved kept dangling named, malformed
  # named refusals graph byte-identical,
  # re-extraction replaces stale edges; section
  # of the existing Content Browser panel, not
  # registered, registry stays 68, English copy
  # matching the panel so CJK merge unchanged,
  # binary extraction NOT_DONE, real window /
  # click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor138_tests
    tests/test_editor138.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor138_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor138_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor138_tests)
  add_test(NAME weftforge_editor138_tests
    COMMAND weftforge_editor138_tests)
  # editor139 terrain brush falloff preview +
  # strength curve (control points over
  # normalised distance, arbitrary/monotonic
  # shape contracts, presets, transactional
  # named refusals, effective = falloff x curve,
  # profile/gradient/inner-outer preview data,
  # exact footprint prediction, gradient-ring
  # overlay on the Landscape preview, apply
  # wiring through terrain57 weighted stroke;
  # section of the existing Landscape panel
  # panels77, not registered, registry stays
  # 68, English copy matching the panel so CJK
  # merge unchanged, piecewise-linear only,
  # curve persistence NOT_DONE, real window /
  # click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor139_tests
    tests/test_editor139.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor139_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor139_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor139_tests)
  add_test(NAME weftforge_editor139_tests
    COMMAND weftforge_editor139_tests)
  # editor140 particle preview timeline (scrub
  # with deterministic re-simulation, once/loop/
  # pingpong mapping with cycle/direction/
  # finished, seed direct/strict-text/next,
  # state hash same seed + same effective time,
  # transactional named refusals; section of
  # the existing Niagara System panel panels77,
  # not registered, registry stays 68, English
  # copy matching the panel so CJK merge
  # unchanged, timeline persistence NOT_DONE,
  # real window / click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor140_tests
    tests/test_editor140.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor140_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor140_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor140_tests)
  add_test(NAME weftforge_editor140_tests
    COMMAND weftforge_editor140_tests)
  # editor141 animation curve editor upgrade
  # (keyframe in/out tangent modes linear/stepped/
  # auto/weighted bezier with handles, named easing
  # presets fitted to weighted bezier segments,
  # piecewise evaluation with bezier solve,
  # transactional named refusals, strict
  # serialization round-trip; section of the
  # existing Sequencer panel panels76, not
  # registered, registry stays 68, English copy
  # matching the panel so CJK merge unchanged,
  # curve persistence NOT_DONE, real window /
  # click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor141_tests
    tests/test_editor141.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor141_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor141_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor141_tests)
  add_test(NAME weftforge_editor141_tests
    COMMAND weftforge_editor141_tests)
  # editor142 curve channel binding upgrade
  # (clip channel references a named curve141 curve
  # from a library, playhead evaluation through
  # curve141 piecewise stepped/linear/auto/weighted
  # bezier at clip-local time, bind/unbind/rebind
  # transactional named refusals, dangling curve/
  # clip/channel references kept as named rows with
  # the value withheld, blended evaluation with
  # fade weights and muted tracks excluded; section
  # of the existing Sequencer panel panels76, not
  # registered, registry stays 68, English copy
  # matching the panel so CJK merge unchanged,
  # curve/binding persistence NOT_DONE, real window
  # / click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor142_tests
    tests/test_editor142.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor142_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor142_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor142_tests)
  add_test(NAME weftforge_editor142_tests
    COMMAND weftforge_editor142_tests)
  # editor143 skin weight painting upgrade
  # (brush add/subtract/smooth/replace over paint
  # vertices with authored positions, radius /
  # falloff / strength, at most four influences
  # pruned capped and renormalised to sum one,
  # locked bones never change, transactional named
  # refusals, load/apply against character66 skin
  # vertices with dangling bone rows named; section
  # of the existing Character Skeleton panel
  # panels80, not registered, registry stays 68,
  # English copy matching the panel so CJK merge
  # unchanged, mesh import and weight persistence
  # NOT_DONE, real window / click / GPU
  # NOT_VERIFIED).
  add_executable(weftforge_editor143_tests
    tests/test_editor143.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor143_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor143_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor143_tests)
  add_test(NAME weftforge_editor143_tests
    COMMAND weftforge_editor143_tests)
  # editor144 UV unwrap preview upgrade
  # (authored triangle faces with per-corner UVs,
  # island division by shared-edge adjacency cut by
  # authored seam marks and UV discontinuities,
  # per-face area-ratio / stretch-factor / angle
  # distortion rows with flipped and degenerate-UV
  # faces named, checker preview data, transactional
  # named refusals; section of the existing Material
  # Editor panel panels77, not registered, registry
  # stays 68, English copy matching the panel so CJK
  # merge unchanged, unwrap algorithm / mesh import /
  # persistence NOT_DONE, real window / click / GPU
  # NOT_VERIFIED).
  add_executable(weftforge_editor144_tests
    tests/test_editor144.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor144_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor144_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor144_tests)
  add_test(NAME weftforge_editor144_tests
    COMMAND weftforge_editor144_tests)
  # editor145 lightmap density / bake preview upgrade
  # (authored atlas pages and object rows with UV
  # area / world area / target density texel/m /
  # resolution tier, density rows named too-low /
  # too-high / no-UV / degenerate with withheld
  # values, simulated bake preview state machine
  # queued/baking/paused/done/failed with progress
  # percent, ETA estimate, cancel/retry,
  # simulated_preview_only, transactional named
  # refusals; section of the existing Lighting
  # panel panels78, not registered, registry stays
  # 68, English copy matching the panel so CJK
  # merge unchanged, real bake / lighting solve /
  # persistence NOT_DONE, real window / click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor145_tests
    tests/test_editor145.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor145_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor145_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor145_tests)
  add_test(NAME weftforge_editor145_tests
    COMMAND weftforge_editor145_tests)
  # editor146 navmesh bake preview upgrade
  # (authored area types with kind / traversal
  # cost, agent profiles radius / height / slope /
  # step, bake settings cell size / height, tile
  # size and bounds, region coverage rows named
  # too-steep / unreachable / withheld with
  # withheld values, simulated bake preview state
  # machine queued/baking/paused/done/failed with
  # progress percent, ETA estimate, cancel/retry,
  # simulated_preview_only, transactional named
  # refusals; section of the existing Navmesh Bake
  # panel panels84, not registered, registry stays
  # 68, English copy matching the panel so CJK
  # merge unchanged, real navmesh bake /
  # pathfinding / geometry import / persistence
  # NOT_DONE, real window / click / GPU
  # NOT_VERIFIED).
  add_executable(weftforge_editor146_tests
    tests/test_editor146.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor146_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor146_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor146_tests)
  add_test(NAME weftforge_editor146_tests
    COMMAND weftforge_editor146_tests)
  # editor147 collision matrix upgrade
  # (named layer table cap 32 with default layer
  # 0, symmetric layer-by-layer collision matrix
  # with one-way edits refused by name, entity /
  # rigid-body assignment rows with orphan and
  # unassigned rows named and withheld counts,
  # collides(a, b) queries, transactional named
  # refusals; section of the existing Physics
  # panel panels78, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, physics solve / scene
  # import / persistence NOT_DONE, real window /
  # click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor147_tests
    tests/test_editor147.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor147_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor147_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor147_tests)
  add_test(NAME weftforge_editor147_tests
    COMMAND weftforge_editor147_tests)
  # editor148 input conflict map upgrade
  # (context table with layer ordering and default
  # gameplay context, button / axis actions with
  # deadzone / sensitivity / invert, keyboard /
  # mouse / gamepad bindings with modifiers and
  # axis direction, named conflicts same-key
  # same-context / modifier-shadowed / axis
  # positive-negative same key / illegal deadzone /
  # unbound / orphan withheld, transactional named
  # refusals; section of the existing Input Mapping
  # panel panels78, not registered, registry stays
  # 68, English copy matching the panel so CJK
  # merge unchanged, real device input /
  # persistence NOT_DONE, real window / click / GPU
  # NOT_VERIFIED).
  add_executable(weftforge_editor148_tests
    tests/test_editor148.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor148_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor148_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor148_tests)
  add_test(NAME weftforge_editor148_tests
    COMMAND weftforge_editor148_tests)
  # editor149 mixer bus / ducking upgrade
  # (bus kinds master/music/sfx/voice/ambience/ui
  # hierarchy, gain dB / mute / solo, ducking rules
  # trigger->target threshold/reduction/attack/hold/
  # release with sidechain-max evaluation and
  # envelope simulation, meter peak/RMS/crest pure
  # functions, named diagnostics gain/muted-solo/
  # self/cycle/orphan, transactional named refusals;
  # section of the existing Audio panel panels78,
  # not registered, registry stays 68, English copy
  # matching the panel so CJK merge unchanged, real
  # audio output / listening / persistence NOT_DONE,
  # real window / click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor149_tests
    tests/test_editor149.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor149_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor149_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor149_tests)
  add_test(NAME weftforge_editor149_tests
    COMMAND weftforge_editor149_tests)
  # editor150 localization string-table check upgrade
  # (key -> per-locale text table, atomic locale/key
  # batch edits, {0} / {name} / printf placeholder
  # parsing, named diagnostics missing / empty /
  # extra / placeholder mismatch / order / malformed
  # / duplicate / missing base healed one at a time,
  # coverage pure function withheld by name when the
  # base table is empty, transactional named
  # refusals; section of the existing Localization
  # panel panels85, not registered, registry stays
  # 68, English copy matching the panel so CJK merge
  # unchanged, persistence NOT_DONE, translation
  # quality not judged, real window / click / GPU
  # NOT_VERIFIED).
  add_executable(weftforge_editor150_tests
    tests/test_editor150.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor150_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor150_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor150_tests)
  add_test(NAME weftforge_editor150_tests
    COMMAND weftforge_editor150_tests)
  # editor151 achievement / stat definition upgrade
  # (stat definitions int/float counter/maximum/
  # incremental with bounds, achievement definitions
  # name/description/icon placeholder/hidden/points,
  # stat threshold conditions combined AND/OR,
  # prerequisite achievements, progress evaluation
  # pure function current/target/percent/unlock with
  # prerequisite blocking and named withheld cases,
  # named diagnostics duplicate/dangling/self/cyclic
  # prerequisite/invalid threshold/empty/duplicate
  # condition-prerequisite/invalid points-bounds-
  # values healed one at a time, transactional named
  # refusals; section of the existing Achievements /
  # Profile panel panels82, not registered, registry
  # stays 68, English copy matching the panel so CJK
  # merge unchanged, platform sync NOT_DONE,
  # persistence NOT_DONE, real window / click / GPU
  # NOT_VERIFIED).
  add_executable(weftforge_editor151_tests
    tests/test_editor151.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor151_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor151_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor151_tests)
  add_test(NAME weftforge_editor151_tests
    COMMAND weftforge_editor151_tests)
  # editor152 save-slot management upgrade
  # (slot table metadata id/name/kind/timestamp from
  # an injected clock/version/declared versus actual
  # size/payload checksum/thumbnail placeholder/
  # playtime/chapter/completion, load verdict pure
  # function loadable or withheld by name, named
  # corruption diagnostics duplicate/checksum/
  # truncated/size/version too new-old/missing
  # metadata/future timestamp/invalid playtime-
  # completion/over size cap/empty-with-metadata/
  # occupied-empty-payload/capacity healed one at a
  # time with corruption quarantined, transactional
  # named refusals; section of the existing Save
  # slots panel panels85, not registered, registry
  # stays 68, English copy matching the panel so CJK
  # merge unchanged, real file IO NOT_DONE, cloud
  # save NOT_DONE, persistence NOT_DONE, real window
  # / click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor152_tests
    tests/test_editor152.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor152_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor152_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor152_tests)
  add_test(NAME weftforge_editor152_tests
    COMMAND weftforge_editor152_tests)
  # editor153 quest / objective system upgrade
  # (quest definitions id/name/description/reward
  # points with authored accepted/failed flags,
  # objective conditions count/threshold/boolean/
  # reach required or optional, prerequisite quest
  # chain with derived locked/available/active/
  # completed/failed state and chain depth, progress
  # pure function withheld by name, named diagnostics
  # duplicate/dangling/self/cyclic/duplicate
  # prerequisite/empty objectives/duplicate objective/
  # empty text/missing target/invalid threshold-
  # progress-reward/state conflict/chain depth/
  # capacity healed one at a time, transactional
  # named refusals; section of the existing Quest /
  # Dialogue panel panels79, not registered, registry
  # stays 68, English copy matching the panel so CJK
  # merge unchanged, quest execution NOT_DONE, reward
  # grant NOT_DONE, persistence NOT_DONE, real window
  # / click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor153_tests
    tests/test_editor153.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor153_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor153_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor153_tests)
  add_test(NAME weftforge_editor153_tests
    COMMAND weftforge_editor153_tests)
  # editor154 dialogue tree upgrade
  # (dialogue trees id/title/start node, nodes
  # id/speaker/text/fallthrough/terminal, choice
  # branches with named conditions always/flag
  # set/flag clear/numeric comparison/quest
  # completed/has item over an authored snapshot,
  # jump targets, reachability and trapped-cycle
  # graph functions, branch availability withheld
  # by name, named diagnostics duplicate/dangling
  # jump/trapped cycle/unreachable/empty text/
  # dead end/terminal branches/duplicate branch/
  # missing condition ref/invalid condition/
  # missing condition variable/capacity healed one
  # at a time, transactional named refusals;
  # section of the existing Quest / Dialogue panel
  # panels79, not registered, registry stays 68,
  # English copy matching the panel so CJK merge
  # unchanged, dialogue runtime NOT_DONE,
  # persistence NOT_DONE, real window / click / GPU
  # NOT_VERIFIED).
  add_executable(weftforge_editor154_tests
    tests/test_editor154.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor154_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor154_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor154_tests)
  add_test(NAME weftforge_editor154_tests
    COMMAND weftforge_editor154_tests)
  # editor155 backpack / item-definition upgrade
  # (item definitions id/name/category/rarity/stack
  # limit/unit weight grams/value coins/description,
  # backpacks id/name/slot capacity/max weight with
  # slots, stack merge/split, add filling existing
  # stacks then chunking, total weight/value pure
  # functions withheld by name, named diagnostics
  # duplicate/empty text/invalid stack limit-weight-
  # value-limits/unknown slot item/empty stack/stack
  # over limit/mergeable stacks/overweight/slot
  # capacity/capacity healed one at a time,
  # transactional named refusals; section of the
  # existing Quest / Dialogue panel panels79, not
  # registered, registry stays 68, English copy
  # matching the panel so CJK merge unchanged,
  # runtime pickup NOT_DONE, economy NOT_DONE,
  # persistence NOT_DONE, real window / click / GPU
  # NOT_VERIFIED).
  add_executable(weftforge_editor155_tests
    tests/test_editor155.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor155_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor155_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor155_tests)
  add_test(NAME weftforge_editor155_tests
    COMMAND weftforge_editor155_tests)
  # editor156 skill / ability definition upgrade
  # (skill definitions id/name/category/level cap/
  # cooldown and cast time ms/cost resource with
  # base and per-level amount/required character
  # level/prerequisite skill and level, loadouts
  # character level/slot capacity/point budget
  # with entries, point spend/cost at authored
  # levels/longest cooldown pure functions withheld
  # by name, named diagnostics duplicate/empty
  # text/invalid cap-cooldown-cast-cost-required-
  # limits/cost resource mismatch/unknown-self-
  # cyclic prerequisite/prerequisite level/unknown-
  # duplicate entry/entry level/prerequisite and
  # required level unmet/point budget/loadout
  # capacity/capacity healed one at a time,
  # transactional named refusals; section of the
  # existing Quest / Dialogue panel panels79, not
  # registered, registry stays 68, English copy
  # matching the panel so CJK merge unchanged,
  # runtime casting NOT_DONE, persistence
  # NOT_DONE, real window / click / GPU
  # NOT_VERIFIED).
  add_executable(weftforge_editor156_tests
    tests/test_editor156.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor156_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor156_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor156_tests)
  add_test(NAME weftforge_editor156_tests
    COMMAND weftforge_editor156_tests)
  # editor157 enemy / encounter definition upgrade
  # (enemy definitions id/name/role/threat, spawn
  # point definitions id/name/position mm/radius
  # mm/facing yaw millidegrees, encounters threat
  # budget/alive cap with wave tables delay ms/
  # trigger condition/groups of enemy kind/count/
  # spawn point reference, enemy/threat/delay
  # totals pure functions withheld by name, named
  # diagnostics duplicate/empty name/invalid
  # threat-radius-facing/empty encounter/empty
  # wave/unknown enemy/unknown spawn point/
  # duplicate group/invalid count-delay-trigger-
  # limits/threat budget/wave size/capacity healed
  # one at a time, transactional named refusals;
  # section of the existing Ecology / Foliage
  # panel panels79, not registered, registry stays
  # 68, English copy matching the panel so CJK
  # merge unchanged, runtime spawning NOT_DONE,
  # persistence NOT_DONE, real window / click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor157_tests
    tests/test_editor157.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor157_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor157_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor157_tests)
  add_test(NAME weftforge_editor157_tests
    COMMAND weftforge_editor157_tests)
  # editor158 shop / economy definition upgrade
  # (shop definitions id/name/currency kind/markup
  # permille/buyback permille/refresh interval
  # seconds/stock cap with stock entries item
  # reference/stock/base unit price/purchase limit
  # over the inventory155 item definitions, buy /
  # sell price and stock-value totals pure
  # functions withheld by name, named diagnostics
  # duplicate/empty name/invalid item value/empty
  # shop/invalid markup-buyback/spread inverted/
  # invalid refresh-limits/unknown item/duplicate
  # entry/invalid stock-price-limit/limit over
  # stock/stock over cap/capacity healed one at a
  # time, transactional named refusals; section of
  # the existing Quest / Dialogue panel panels79
  # below the inventory155 section, not
  # registered, registry stays 68, English copy
  # matching the panel so CJK merge unchanged,
  # runtime trading NOT_DONE, persistence
  # NOT_DONE, real window / click / GPU
  # NOT_VERIFIED).
  add_executable(weftforge_editor158_tests
    tests/test_editor158.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor158_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor158_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor158_tests)
  add_test(NAME weftforge_editor158_tests
    COMMAND weftforge_editor158_tests)
  # editor159 crafting / recipe definition upgrade
  # (recipe definitions id/name/station kind/craft
  # duration ms with material and output entries
  # item reference/quantity over the inventory155
  # item definitions, material/output units and
  # value/net-value totals pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/invalid item value/empty materials-outputs/
  # invalid duration/unknown material-output/
  # duplicate entry/invalid quantity/self-loop/
  # capacity healed one at a time, transactional
  # named refusals; section of the existing Quest /
  # Dialogue panel panels79 below the shop158
  # section, not registered, registry stays 68,
  # English copy matching the panel so CJK merge
  # unchanged, runtime crafting NOT_DONE,
  # persistence NOT_DONE, real window / click / GPU
  # NOT_VERIFIED).
  add_executable(weftforge_editor159_tests
    tests/test_editor159.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor159_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor159_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor159_tests)
  add_test(NAME weftforge_editor159_tests
    COMMAND weftforge_editor159_tests)
  # editor160 loot table definition upgrade
  # (loot table definitions id/name/rolls/pity
  # threshold and pity entry with weighted
  # entries item reference/weight/quantity
  # range/rarity tier over the inventory155 item
  # definitions, weight share and expected
  # quantity/value per open and pity expectation
  # pure functions withheld by name, named
  # diagnostics duplicate/empty name/invalid
  # item value/empty entries/invalid rolls/
  # unknown item/duplicate entry/invalid weight/
  # invalid quantity range/pity threshold-entry/
  # capacity healed one at a time, transactional
  # named refusals; section of the existing Quest /
  # Dialogue panel panels79 below the craft159
  # section, not registered, registry stays 68,
  # English copy matching the panel so CJK merge
  # unchanged, runtime loot NOT_DONE,
  # persistence NOT_DONE, real window / click / GPU
  # NOT_VERIFIED).
  add_executable(weftforge_editor160_tests
    tests/test_editor160.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor160_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor160_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor160_tests)
  add_test(NAME weftforge_editor160_tests
    COMMAND weftforge_editor160_tests)
  # editor161 status effect / buff definition
  # upgrade (buff definitions category buff/
  # debuff/neutral, duration timed/instant/
  # permanent with the legitimate zero pairing,
  # stack policy refresh/stack/independent/
  # strongest-only/replace with its limit, dispel
  # dispellable/purge-only/undispellable with its
  # purge class, attribute modifiers flat
  # milliunits and percentage basis points, tick
  # interval and per-tick amount, full-stack
  # totals and total ticks/tick amount and the
  # dispel verdict pure functions withheld by
  # name, named diagnostics duplicate/empty name/
  # invalid duration/invalid stack limit/stack
  # policy conflict/dispel class/empty modifiers/
  # unknown attribute/duplicate modifier/empty
  # modifier/invalid modifier value/invalid tick/
  # capacity healed one at a time, transactional
  # named refusals; section of the existing Quest /
  # Dialogue panel panels79 below the loot160
  # section, not registered, registry stays 68,
  # English copy matching the panel so CJK merge
  # unchanged, runtime buff NOT_DONE, persistence
  # NOT_DONE, real window / click / GPU
  # NOT_VERIFIED).
  add_executable(weftforge_editor161_tests
    tests/test_editor161.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor161_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor161_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor161_tests)
  add_test(NAME weftforge_editor161_tests
    COMMAND weftforge_editor161_tests)
  # editor162 weather preset / day-night curve
  # upgrade (weather preset definitions category
  # clear/overcast/rain/storm/snow/fog with cloud/
  # precipitation/wind/visibility/temperature/
  # humidity/fog parameters in stated legal
  # domains, 24h day-night curve keys strictly
  # increasing with linear interpolation wrapping
  # across midnight and an authored maximum gap,
  # preset transitions from/to/duration/easing
  # with eased sampling, preset/curve/transition
  # evaluation pure functions withheld by name,
  # named diagnostics duplicate/empty name/
  # parameter out of range/category conflict/
  # empty curve/curve key order/curve gap/unknown
  # preset reference/invalid transition duration/
  # same-preset transition/capacity healed one at
  # a time, transactional named refusals; section
  # of the existing Weather panel panels78 below
  # the weather64 settings, not registered,
  # registry stays 68, English copy matching the
  # panel so CJK merge unchanged, runtime weather
  # NOT_DONE, persistence NOT_DONE, real window /
  # click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor162_tests
    tests/test_editor162.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor162_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor162_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor162_tests)
  add_test(NAME weftforge_editor162_tests
    COMMAND weftforge_editor162_tests)
  # editor163 vehicle definition upgrade (vehicle
  # definitions category wheeled/tracked/boat/
  # aircraft and powertrain petrol/diesel/
  # electric/hybrid with power/torque/top speed/
  # acceleration/mass/fuel and energy consumption
  # and capacity parameters in stated legal
  # domains, category and powertrain agreement,
  # power-to-mass cap, seat table driver/
  # passenger/gunner/commander/loader roles with
  # occupant capacity and named entry/exit
  # points, exactly one driver seat, vehicle
  # evaluation pure functions withheld by name,
  # named diagnostics duplicate/empty name/
  # parameter out of range/category conflict/
  # power-to-mass/seat defects/driver-seat count/
  # capacity healed one at a time, transactional
  # named refusals; section of the existing
  # Vehicle panel panels79 below the vehicle64
  # rows, not registered, registry stays 68,
  # English copy matching the panel so CJK merge
  # unchanged, runtime vehicle NOT_DONE,
  # persistence NOT_DONE, real window / click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor163_tests
    tests/test_editor163.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor163_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor163_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor163_tests)
  add_test(NAME weftforge_editor163_tests
    COMMAND weftforge_editor163_tests)
  # editor164 building definition upgrade
  # (building definitions category residential/
  # commercial/industrial/defense/infrastructure
  # with floors/footprint/height parameters in
  # stated legal domains, category agreement,
  # part table foundation/wall/floor/roof/door/
  # window/stair/column/beam kinds with material,
  # support link, level, dimensions, load
  # capacity/dead load/durability parameters,
  # support-chain/load-ratio/integrity pure
  # functions withheld by name, named diagnostics
  # duplicate/empty name/parameter out of range/
  # category conflict/part defects/support
  # broken/load over limit/no foundation/no roof/
  # no door/capacity healed one at a time,
  # transactional named refusals; section of the
  # existing Building panel panels79 below the
  # building65 rows, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime construction
  # NOT_DONE, persistence NOT_DONE, real window /
  # click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor164_tests
    tests/test_editor164.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor164_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor164_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor164_tests)
  add_test(NAME weftforge_editor164_tests
    COMMAND weftforge_editor164_tests)
  # editor165 ecology / biome definition upgrade
  # (biome definitions category rainforest/
  # temperate_forest/grassland/desert/tundra/
  # wetland/alpine/coastal with temperature/
  # humidity/elevation/precipitation/vegetation/
  # carrying-density parameters in stated legal
  # domains, category agreement, species table
  # producer/herbivore/carnivore/omnivore/
  # detritivore diets with diurnal/nocturnal/
  # crepuscular/cathemeral/sessile activity,
  # density/tolerance/body-mass/group-size
  # parameters, species-total/mean-density/
  # diversity pure functions withheld by name,
  # named diagnostics duplicate/empty name/
  # parameter out of range/category conflict/
  # species defects/tolerance conflict/density
  # over limit/no producer/no consumer/apex
  # without prey/capacity healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology / Foliage panel panels79
  # below the ecology65 rows and encounter157, not
  # registered, registry stays 68, English copy
  # matching the panel so CJK merge unchanged,
  # runtime ecology simulation NOT_DONE,
  # persistence NOT_DONE, real window / click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor165_tests
    tests/test_editor165.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor165_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor165_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor165_tests)
  add_test(NAME weftforge_editor165_tests
    COMMAND weftforge_editor165_tests)
  # editor166 water-body / river definition upgrade
  # (water-body definitions category river/stream/
  # lake/pond/wetland/waterfall/reservoir/ocean with
  # surface-elevation/area/mean-depth/volume/
  # capacity-volume/inflow/outflow/evaporation/
  # salinity/temperature parameters in stated legal
  # domains, category agreement, exact flow
  # conservation, reach / tributary table main_stem/
  # tributary/distributary/canal/spillway kinds with
  # perennial/seasonal/ephemeral/tidal/frozen
  # regimes, flows_into confluence, length/width/
  # depth/gradient/discharge/velocity parameters,
  # continuity, reach-total/connectivity pure
  # functions withheld by name, named diagnostics
  # duplicate/empty name/parameter out of range/
  # category conflict/reach defects/continuity
  # conflict/flow imbalance/dangling confluence/
  # confluence cycle/volume over limit/capacity
  # healed one at a time, transactional named
  # refusals; section of the existing Water Bodies
  # panel panels81 below the water68 rows, not
  # registered, registry stays 68, English copy
  # matching the panel so CJK merge unchanged,
  # runtime hydrology simulation NOT_DONE,
  # persistence NOT_DONE, real window / click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor166_tests
    tests/test_editor166.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor166_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor166_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor166_tests)
  add_test(NAME weftforge_editor166_tests
    COMMAND weftforge_editor166_tests)
  # editor167 road / path network definition upgrade
  # (road-network definitions category highway/
  # arterial/collector/local/trail/railway/busway/
  # pedestrian with base-elevation/service-area/
  # design-speed/daily-demand/daily-capacity/entry/
  # exit/internal-sink/paved-share/temperature
  # parameters in stated legal domains, category
  # agreement, exact flow conservation, node table
  # junction/endpoint/bridge/tunnel/interchange/
  # station/portal/depot kinds with coordinates,
  # segment table mainline/ramp/connector/bridge/
  # tunnel/spur kinds with asphalt/concrete/gravel/
  # dirt/rail/boardwalk surfaces, from/to endpoints,
  # length/lane-count/width/speed-limit/grade/
  # demand/capacity/travel-time parameters,
  # travel-time agreement, component/connectivity
  # pure functions withheld by name, named
  # diagnostics duplicate/empty name/parameter out
  # of range/category conflict/duplicate node/
  # duplicate segment/topology conflict/travel-time
  # conflict/flow imbalance/dangling endpoint/
  # isolated node/disconnected component/capacity
  # healed one at a time, transactional named
  # refusals; section of the existing Vehicle panel
  # panels79 below the vehicle163 section, not
  # registered, registry stays 68, English copy
  # matching the panel so CJK merge unchanged,
  # runtime pathfinding NOT_DONE, traffic simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor167_tests
    tests/test_editor167.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor167_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor167_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor167_tests)
  add_test(NAME weftforge_editor167_tests
    COMMAND weftforge_editor167_tests)
  # editor168 power / resource network upgrade
  # (grid definitions category transmission/
  # distribution/microgrid/residential/islanded/
  # hvdc/commercial/emergency with nominal-voltage/
  # service-area/frequency/daily-demand/daily-
  # capacity/generation/consumption/losses/
  # renewable-share/temperature parameters in
  # stated legal domains, category agreement,
  # exact generation-consumption-losses
  # conservation, bus table junction/meter/
  # transformer/switch/substation/generator/load/
  # storage kinds with signed dispatch and storage
  # stored-energy/energy-capacity constraints,
  # line table trunk/feeder/tie/transformer_link/
  # underground/spur kinds with copper/aluminum/
  # acsr/steel/dc_cable/busbar conductors, from/to
  # buses, length/circuit-count/conductor-section/
  # voltage-rating/loss-share/load/capacity/loss
  # parameters, loss agreement, component/
  # connectivity pure functions withheld by name,
  # named diagnostics duplicate/empty name/
  # parameter out of range/category conflict/
  # duplicate bus/duplicate line/topology
  # conflict/loss conflict/power imbalance/
  # dangling bus/isolated bus/disconnected
  # component/capacity healed one at a time,
  # transactional named refusals; section of the
  # existing Building panel panels79 below the
  # building164 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime power flow
  # NOT_DONE, dispatch simulation NOT_DONE,
  # persistence NOT_DONE, real window / click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor168_tests
    tests/test_editor168.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor168_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor168_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor168_tests)
  add_test(NAME weftforge_editor168_tests
    COMMAND weftforge_editor168_tests)
  # editor170 agriculture / crop upgrade
  # (farm definitions kind irrigated/rainfed/
  # hydroponic/allotment/pasture/greenhouse/
  # orchard/paddy with irrigation-pressure/
  # cultivated-area/annual-rainfall/daily-water-
  # demand/daily-water-capacity/water-supply/
  # crop-water-use/water-losses/recycled-share/
  # temperature parameters in stated legal
  # domains, farm-kind agreement, exact
  # supply-use-losses water conservation, plot
  # table junction/flow_meter/sluice/pump/
  # distribution_hub/water_source/crop_plot/
  # reservoir kinds with soil moisture, signed
  # net flow, reservoir stored-water/water-
  # capacity constraints and authored crop
  # definitions growth-stage/water-need/light-
  # need/temperature-window, irrigation channel
  # table main_canal/lateral/connector/
  # sluice_link/buried_pipe/spur_ditch kinds with
  # concrete/geomembrane/earthen/steel_pipe/
  # drip_line/pvc_pipe linings, from/to plots,
  # length/gate-count/channel-section/pressure-
  # rating/seepage-share/flow/flow-capacity/
  # seepage parameters, seepage agreement,
  # component/connectivity/crop pure functions
  # withheld by name, named diagnostics
  # duplicate/empty name/parameter out of range/
  # farm-kind conflict/duplicate plot/duplicate
  # channel/topology conflict/seepage conflict/
  # water imbalance/dangling plot/isolated plot/
  # disconnected component/capacity/drought
  # risk/waterlogging/temperature conflict
  # healed one at a time, transactional named
  # refusals; section of the existing Ecology
  # panel panels79 below the ecology165 section,
  # not registered, registry stays 68, English
  # copy matching the panel so CJK merge
  # unchanged, runtime growth simulation
  # NOT_DONE, irrigation simulation NOT_DONE,
  # persistence NOT_DONE, real window / click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor170_tests
    tests/test_editor170.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor170_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor170_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor170_tests)
  add_test(NAME weftforge_editor170_tests
    COMMAND weftforge_editor170_tests)
  # editor171 fisheries / livestock upgrade
  # (site definitions kind freshwater_aquaculture/
  # marine_cage/hatchery/rice_fish/grazing_pasture/
  # indoor_recirculating/confined_livestock/
  # fattening with aeration-pressure/site-area/
  # annual-rainfall/daily-water-demand/
  # daily-water-capacity/feed-supply/
  # stock-feed-use/feed-losses/recycled-share/
  # temperature parameters in stated legal
  # domains, site-kind agreement, exact
  # supply-use-losses feed conservation, pond /
  # pen node table junction/flow_meter/gate/pump/
  # feed_hub/water_source/stock_unit/storage_tank
  # kinds with hydration, signed net flow,
  # storage-tank stored-water/water-capacity
  # constraints and authored species definitions
  # growth-stage/water-need/light-need/
  # temperature-window, waterway / passage link
  # table main_waterway/lateral_link/connector/
  # gate_link/buried_pipe/spur_link kinds with
  # concrete/geomembrane/earthen/steel_pipe/
  # drinker_line/pvc_pipe surfaces, from/to nodes,
  # length/gate-count/link-section/pressure-
  # rating/seepage-share/flow/flow-capacity/
  # seepage parameters, seepage agreement,
  # component/connectivity/species pure functions
  # withheld by name, named diagnostics
  # duplicate/empty name/parameter out of range/
  # site-kind conflict/duplicate node/duplicate
  # link/topology conflict/seepage conflict/
  # feed imbalance/dangling node/isolated node/
  # disconnected component/capacity/water-stress
  # risk/over-saturation/temperature conflict
  # healed one at a time, transactional named
  # refusals; section of the existing Ecology
  # panel panels79 below the agriculture170
  # section, not registered, registry stays 68,
  # English copy matching the panel so CJK merge
  # unchanged, runtime growth simulation
  # NOT_DONE, feeding / watering simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor171_tests
    tests/test_editor171.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor171_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor171_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor171_tests)
  add_test(NAME weftforge_editor171_tests
    COMMAND weftforge_editor171_tests)
  # editor172 mining / resource-point upgrade
  # (mine definitions kind underground/open_pit/
  # placer/quarry/drilling_field/deep_shaft/
  # block_cave/solution_mine with ventilation-
  # pressure/lease-area/annual-inflow/daily-ore-
  # demand/daily-hoist-capacity/ore-extracted/
  # ore-shipped/tailings-losses/backfill-share/
  # temperature parameters in stated legal
  # domains, mine-kind agreement, exact
  # extracted-shipped-tailings ore conservation,
  # vein / extraction-face node table
  # haulage_junction/weighbridge/vent_gate/
  # pump_station/crusher_hub/shaft_head/
  # extraction_face/stockpile kinds with ore
  # grade, signed net ore flow, stockpile
  # stockpiled-ore/stockpile-capacity constraints
  # and authored mineral definitions extraction-
  # stage/extraction-need/ventilation-need/
  # temperature-window, haulage-drift link table
  # main_drift/lateral_drift/connector_drift/
  # vent_link/conveyor_link/spur_drift kinds with
  # concrete/steel_arch/timber_set/rail_track/
  # conveyor_belt/vent_duct supports, from/to
  # nodes, length/door-count/drift-section/
  # support-rating/loss-share/ore-flow/haul-
  # capacity/haulage-loss parameters, haulage-
  # loss agreement, component/connectivity/
  # mineral pure functions withheld by name,
  # named diagnostics duplicate/empty name/
  # parameter out of range/mine-kind conflict/
  # duplicate node/duplicate link/topology
  # conflict/haulage-loss conflict/ore imbalance/
  # dangling node/isolated node/disconnected
  # component/capacity/low-grade risk/grade-
  # anomaly/temperature conflict healed one at a
  # time, transactional named refusals; section
  # of the existing Ecology panel panels79 below
  # the fisheries171 section, not registered,
  # registry stays 68, English copy matching the
  # panel so CJK merge unchanged, runtime
  # extraction simulation NOT_DONE, haulage
  # simulation NOT_DONE, persistence NOT_DONE,
  # real window / real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor172_tests
    tests/test_editor172.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor172_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor172_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor172_tests)
  add_test(NAME weftforge_editor172_tests
    COMMAND weftforge_editor172_tests)
  # editor173 logistics / warehouse upgrade
  # (warehouse definitions kind regional_hub/
  # cross_dock/depot/bulk_silo/hazmat/automated/
  # bonded/cold_chain with floor-pressure/
  # site-area/refrigeration-load/daily-dispatch-
  # demand/daily-throughput-capacity/goods-
  # inbound/goods-outbound/handling-losses/
  # automation-share/temperature parameters in
  # stated legal domains, warehouse-kind
  # agreement, exact inbound-outbound-losses
  # inventory conservation, node table sort_hub/
  # charge_bay/cold_room/bulk_bay/hazmat_cell/
  # dock/pick_face/storage_rack kinds with
  # shelf-life share, signed net goods flow,
  # storage_rack stored-stock/storage-capacity
  # constraints and authored cargo definitions
  # turnover-stage/turnover-need/cold-chain-need/
  # temperature-window, transport-line link
  # table trunk_line/feeder_line/connector_line/
  # cold_chain_line/bulk_transfer_line/spur_line
  # kinds with road_truck/conveyor_belt/
  # forklift_lane/rail_track/agv_lane/pipeline
  # vehicles, from/to nodes, length/checkpoint-
  # count/lane-section/surface-rating/loss-share/
  # goods-flow/line-capacity/handling-loss
  # parameters, loss agreement, component/
  # connectivity/cargo pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/warehouse-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/loss conflict/inventory
  # imbalance/dangling node/isolated node/
  # disconnected component/capacity/spoilage
  # risk/overstock risk/temperature conflict
  # healed one at a time, transactional named
  # refusals; section of the existing Ecology
  # panel panels79 below the mining172 section,
  # not registered, registry stays 68, English
  # copy matching the panel so CJK merge
  # unchanged, runtime transport simulation
  # NOT_DONE, inventory simulation NOT_DONE,
  # persistence NOT_DONE, real window / real
  # click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor173_tests
    tests/test_editor173.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor173_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor173_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor173_tests)
  add_test(NAME weftforge_editor173_tests
    COMMAND weftforge_editor173_tests)
  # editor174 port / shipping upgrade
  # (port definitions kind container_terminal/
  # inland_port/ferry_port/bulk_terminal/oil_terminal/naval_base/
  # cruise_terminal/fishing_harbor with water-depth/
  # harbor-area/firefighting-capacity/daily-cargo-
  # demand/daily-berth-capacity/cargo-
  # inbound/cargo-outbound/cargo-losses/
  # tide-window-share/temperature parameters in
  # stated legal domains, port-kind
  # agreement, exact inbound-outbound-losses
  # cargo conservation, node table crane_yard/
  # repair_dock/passenger_terminal/anchorage/fuel_dock/
  # berth/customs/storage_yard kinds with
  # laytime share, signed net cargo flow,
  # storage_yard stored-cargo/storage-capacity
  # constraints and authored cargo definitions
  # dwell-stage/handling-need/reefer-need/
  # temperature-window, shipping-route link
  # table trunk_route/feeder_route/connector/
  # ferry_route/tanker_route/channel
  # kinds with container_ship/barge/
  # tug_assist/rail_ferry/naval_vessel/pipeline
  # vessels, from/to nodes, length/waypoint-
  # count/channel-section/channel-depth-rating/loss-share/
  # cargo-flow/route-capacity/route-loss
  # parameters, route-loss agreement, component/
  # connectivity/cargo pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/port-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/route-loss conflict/cargo
  # imbalance/dangling node/isolated node/
  # disconnected component/capacity/dwell
  # risk/overstorage risk/temperature conflict
  # healed one at a time, transactional named
  # refusals; section of the existing Ecology
  # panel panels79 below the logistics173 section,
  # not registered, registry stays 68, English
  # copy matching the panel so CJK merge
  # unchanged, runtime shipping simulation
  # NOT_DONE, inventory simulation NOT_DONE,
  # persistence NOT_DONE, real window / real
  # click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor174_tests
    tests/test_editor174.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor174_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor174_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor174_tests)
  add_test(NAME weftforge_editor174_tests
    COMMAND weftforge_editor174_tests)
  # editor175 railway / track upgrade
  # (rail network definitions kind mainline/
  # branch/metro/freight_yard/industrial_spur/high_speed/
  # depot_line/mountain_line with network-length/
  # corridor-area/firefighting-capacity/daily-traffic-
  # demand/daily-line-capacity/freight-
  # inbound/freight-outbound/freight-losses/
  # service-window-share/temperature parameters in
  # stated legal domains, network-kind
  # agreement, exact inbound-outbound-losses
  # freight conservation, node table signal_box/
  # turntable/platform/siding/fuel_point/
  # station/freight_terminal/depot kinds with
  # schedule share, signed net freight flow,
  # depot stored-freight/storage-capacity
  # constraints and authored freight definitions
  # handling-stage/handling-need/reefer-need/
  # temperature-window, railway link
  # table trunk_line/feeder_line/connector/
  # passenger_line/fuel_line/running_line
  # kinds with freight_train/shunter/
  # banking_locomotive/passenger_train/express_train/works_train
  # trains, from/to nodes, length/signal-
  # count/formation-section/signalling-coverage/loss-share/
  # freight-flow/line-capacity/transit-loss
  # parameters, transit-loss agreement, component/
  # connectivity/freight pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/network-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/transit-loss conflict/freight
  # imbalance/dangling node/isolated node/
  # disconnected component/capacity/dwell
  # risk/overstock risk/temperature conflict
  # healed one at a time, transactional named
  # refusals; section of the existing Ecology
  # panel panels79 below the port174 section,
  # not registered, registry stays 68, English
  # copy matching the panel so CJK merge
  # unchanged, runtime train simulation
  # NOT_DONE, inventory simulation NOT_DONE,
  # persistence NOT_DONE, real window / real
  # click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor175_tests
    tests/test_editor175.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor175_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor175_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor175_tests)
  add_test(NAME weftforge_editor175_tests
    COMMAND weftforge_editor175_tests)
  # editor176 airport / aviation upgrade
  # (airport network definitions kind international/
  # domestic/regional/cargo_hub/military/express_hub/
  # seaplane/mountain_airfield with service-span/
  # airfield-area/firefighting-capacity/daily-payload-
  # demand/daily-runway-capacity/cargo-
  # inbound/cargo-outbound/cargo-losses/
  # operating-window-share/temperature parameters in
  # stated legal domains, airport-kind
  # agreement, exact inbound-outbound-losses
  # cargo conservation, node table tower/
  # taxiway/terminal/apron/fuel_farm/
  # runway/cargo_terminal/hangar kinds with
  # slot share, signed net cargo flow,
  # hangar stored-cargo/storage-capacity
  # constraints and authored cargo definitions
  # handling-stage/handling-need/reefer-need/
  # temperature-window, air-route link
  # table trunk_route/feeder_route/connector/
  # passenger_route/fuel_route/air_route
  # kinds with freighter/tug_aircraft/
  # tanker_aircraft/airliner/express_aircraft/utility_aircraft
  # aircraft, from/to nodes, length/checkpoint-
  # count/corridor-section/radar-coverage/loss-share/
  # cargo-flow/throughput-capacity/transfer-loss
  # parameters, transfer-loss agreement, component/
  # connectivity/cargo pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/airport-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/transfer-loss conflict/cargo
  # imbalance/dangling node/isolated node/
  # disconnected component/capacity/dwell
  # risk/overstock risk/temperature conflict
  # healed one at a time, transactional named
  # refusals; section of the existing Ecology
  # panel panels79 below the rail176 section,
  # not registered, registry stays 68, English
  # copy matching the panel so CJK merge
  # unchanged, runtime flight simulation
  # NOT_DONE, inventory simulation NOT_DONE,
  # persistence NOT_DONE, real window / real
  # click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor176_tests
    tests/test_editor176.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor176_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor176_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor176_tests)
  add_test(NAME weftforge_editor176_tests
    COMMAND weftforge_editor176_tests)
  # editor177 base station / communications
  # upgrade (base-station network definitions
  # kind macro/micro/pico/iot_gateway/emergency/
  # mesh_relay/femto/satellite_ground with
  # coverage-span/site-area/backup-power/daily-
  # traffic-demand/daily-backhaul-capacity/
  # traffic-inbound/traffic-outbound/traffic-
  # losses/uptime-share/temperature parameters
  # in stated legal domains, basestation-kind
  # agreement, exact inbound-outbound-losses
  # traffic conservation, node table
  # baseband_unit/cooling_unit/antenna_array/
  # rf_unit/power_unit/backhaul_gateway/
  # subscriber_cluster/edge_cache kinds with
  # spectrum share, signed net traffic flow,
  # edge_cache stored-content/cache-capacity
  # constraints and authored traffic-class
  # definitions service-stage/throughput-need/
  # cooling-need/temperature-window, radio link
  # table backhaul_link/feeder_link/connector/
  # access_link/power_link/radio_link kinds with
  # low_band/mid_band/high_band/mmwave_band/
  # mesh_band/iot_band carriers, from/to nodes,
  # length/hop-count/channel-width/coverage-
  # radius/packet-loss-share/traffic-flow/
  # throughput-capacity/packet-loss parameters,
  # packet-loss agreement, component/
  # connectivity/traffic pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/basestation-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/packet-loss conflict/
  # traffic imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/buffer saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # airport176 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime radio / network
  # simulation NOT_DONE, traffic simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor177_tests
    tests/test_editor177.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor177_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor177_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor177_tests)
  add_test(NAME weftforge_editor177_tests
    COMMAND weftforge_editor177_tests)
  # editor178 waterworks / supply-drainage
  # upgrade (water-facility network definitions
  # kind surface_water/groundwater/stormwater/reclaimed/emergency_supply/
  # industrial/wastewater/desalination with
  # service-span/site-area/pump-power/daily-
  # water-demand/daily-supply-capacity/
  # water-inbound/water-outbound/water-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # water conservation, node table
  # treatment/intake/reservoir/
  # pump_station/valve/supply_hub/
  # consumer_cluster/storage_tank kinds with
  # flow share, signed net water flow,
  # storage_tank stored-water/tank-capacity
  # constraints and authored water-class
  # definitions treatment-stage/flow-need/
  # pumping-need/temperature-window, pipe link
  # table raw_main/drain/connector/
  # treated_main/sewer_main/overflow kinds with
  # concrete/ductile_iron/steel/pvc/
  # hdpe/fiberglass pipe_materials, from/to nodes,
  # length/segment-count/pipe-diameter/service-
  # radius/leakage-share/water-flow/
  # flow-capacity/leakage parameters,
  # leakage agreement, component/
  # connectivity/water pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/leakage conflict/
  # water imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/tank saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # airport176 and basestation177 sections, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime water supply
  # simulation NOT_DONE, drainage simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor178_tests
    tests/test_editor178.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor178_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor178_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor178_tests)
  add_test(NAME weftforge_editor178_tests
    COMMAND weftforge_editor178_tests)
  # editor179 fire / rescue upgrade
  # (fire/rescue facility network definitions
  # kind air_rescue/rescue_base/fire_station/ambulance/marine_rescue/
  # hazmat/wildfire/mountain_rescue with
  # service-span/site-area/response-power/daily-
  # response-demand/daily-response-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # command_post/alarm_point/staging_area/
  # relay_station/checkpoint/response_hub/
  # incident_cluster/equipment_cache kinds with
  # readiness share, signed net resource flow,
  # equipment_cache stored-supplies/cache-capacity
  # constraints and authored supply-class
  # definitions readiness-stage/dispatch-need/
  # crew-need/temperature-window, route link
  # table dispatch_route/evacuation_route/connector/
  # response_route/supply_route/mutual_aid_route kinds with
  # fire_engine/ladder_truck/rescue_boat/ambulance_unit/
  # hazmat_unit/helicopter vehicle_classes, from/to nodes,
  # length/leg-count/crew-capacity/service-
  # radius/dispatch-loss-share/dispatch-flow/
  # dispatch-capacity/dispatch-loss parameters,
  # dispatch-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/dispatch-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/cache saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # basestation177 and waterworks178 sections, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime fire/rescue
  # simulation NOT_DONE, rescue dispatch simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor179_tests
    tests/test_editor179.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor179_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor179_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor179_tests)
  add_test(NAME weftforge_editor179_tests
    COMMAND weftforge_editor179_tests)
  # editor180 medical / hospital upgrade
  # (hospital facility network definitions
  # kind trauma_center/general_hospital/clinic_network/maternity/specialty/
  # field_hospital/childrens/rehab with
  # catchment-span/site-area/clinical-power/daily-
  # care-demand/daily-care-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # operating/outpatient/ward/
  # pharmacy/lab/emergency/
  # icu/bed_bank kinds with
  # readiness share, signed net resource flow,
  # bed_bank stored-beds/bed-capacity
  # constraints and authored care-class
  # definitions readiness-stage/dispatch-need/
  # crew-need/temperature-window, route link
  # table transfer_route/discharge_route/connector/
  # admission_route/supply_route/referral_route kinds with
  # ambulance/patient_shuttle/supply_van/mobile_clinic/
  # field_unit/helicopter channel_classes, from/to nodes,
  # length/leg-count/crew-capacity/service-
  # radius/dispatch-loss-share/dispatch-flow/
  # dispatch-capacity/dispatch-loss parameters,
  # dispatch-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/dispatch-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/bed saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # firerescue179 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime hospital
  # simulation NOT_DONE, bed dispatch simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor180_tests
    tests/test_editor180.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor180_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor180_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor180_tests)
  add_test(NAME weftforge_editor180_tests
    COMMAND weftforge_editor180_tests)
  # editor181 education / school upgrade
  # (school facility network definitions
  # kind university/secondary_school/primary_school/kindergarten/
  # vocational/special_education/adult_education/research_institute with
  # catchment-span/site-area/teaching-power/daily-
  # lesson-demand/daily-lesson-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # lecture_hall/classroom/dormitory/
  # library/lab/canteen/
  # gymnasium/course_bank kinds with
  # readiness share, signed net resource flow,
  # course_bank stored-seats/seat-capacity
  # constraints and authored course-class
  # definitions course-stage/dispatch-need/
  # crew-need/temperature-window, route link
  # table transfer_route/graduation_route/connector/
  # admission_route/supply_route/exchange_route kinds with
  # school_bus/student_shuttle/supply_van/mobile_classroom/
  # outreach_unit/online_channel channel_classes, from/to nodes,
  # length/leg-count/crew-capacity/service-
  # radius/dispatch-loss-share/dispatch-flow/
  # dispatch-capacity/dispatch-loss parameters,
  # dispatch-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/dispatch-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/seat saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # hospital180 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime teaching
  # simulation NOT_DONE, scheduling simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor181_tests
    tests/test_editor181.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor181_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor181_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor181_tests)
  add_test(NAME weftforge_editor181_tests
    COMMAND weftforge_editor181_tests)
  # editor182 law enforcement / police upgrade
  # (police facility network definitions
  # kind precinct/patrol_station/traffic_unit/k9_unit/
  # swat_base/community_post/dispatch_center/forensics_lab with
  # catchment-span/site-area/operational-power/daily-
  # case-demand/daily-case-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # dispatch/patrol_post/holding/
  # evidence_room/checkpoint/armory/
  # court_liaison/case_bank kinds with
  # readiness share, signed net resource flow,
  # case_bank stored-cases/case-capacity
  # constraints and authored case-class
  # definitions case-stage/dispatch-need/
  # crew-need/temperature-window, route link
  # table patrol_route/escort_route/connector/
  # response_route/supply_route/liaison_route kinds with
  # patrol_car/prisoner_transport/equipment_van/mobile_command/
  # community_unit/radio_channel channel_classes, from/to nodes,
  # length/leg-count/crew-capacity/service-
  # radius/dispatch-loss-share/dispatch-flow/
  # dispatch-capacity/dispatch-loss parameters,
  # dispatch-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/dispatch-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/case saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # school181 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime patrol
  # simulation NOT_DONE, dispatch simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor182_tests
    tests/test_editor182.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor182_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor182_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor182_tests)
  add_test(NAME weftforge_editor182_tests
    COMMAND weftforge_editor182_tests)
  # editor183 tourism / scenic attractions upgrade
  # (tourism facility network definitions
  # kind scenic_area/museum/theme_park/heritage_site/
  # nature_reserve/cultural_district/resort/visitor_center with
  # catchment-span/site-area/operational-power/daily-
  # visitor-demand/daily-reception-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # ticket_gate/viewpoint/exhibition_hall/
  # trailhead/parking_lot/shuttle_stop/
  # guide_station/ticket_bank kinds with
  # readiness share, signed net resource flow,
  # ticket_bank stored-tickets/ticket-capacity
  # constraints and authored ticket-class
  # definitions ticket-stage/scheduling-need/
  # staff-need/temperature-window, route link
  # table tour_route/shuttle_route/connector/
  # guided_route/supply_route/exchange_route kinds with
  # tour_bus/shuttle_van/supply_van/mobile_guide/
  # outreach_unit/online_channel channel_classes, from/to nodes,
  # length/leg-count/passenger-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/ticket saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # police182 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime tour
  # simulation NOT_DONE, ticketing simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor183_tests
    tests/test_editor183.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor183_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor183_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor183_tests)
  add_test(NAME weftforge_editor183_tests
    COMMAND weftforge_editor183_tests)
  # editor184 stadium / sports venues upgrade
  # (stadium facility network definitions
  # kind stadium/arena/aquatics_center/velodrome/
  # training_base/community_sports/fitness_center/winter_arena with
  # catchment-span/site-area/operational-power/daily-
  # spectator-demand/daily-reception-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # turnstile/press_box/grandstand/
  # concourse/fan_zone/athlete_entrance/
  # broadcast_booth/seat_bank kinds with
  # readiness share, signed net resource flow,
  # seat_bank stored-seats/seat-capacity
  # constraints and authored seat-class
  # definitions seat-stage/scheduling-need/
  # staff-need/temperature-window, route link
  # table match_route/shuttle_route/connector/
  # event_route/supply_route/exchange_route kinds with
  # team_bus/fan_shuttle/supply_van/mobile_crew/
  # outreach_unit/online_channel channel_classes, from/to nodes,
  # length/leg-count/passenger-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/seat saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # tourism183 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime event
  # simulation NOT_DONE, ticketing simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor184_tests
    tests/test_editor184.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor184_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor184_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor184_tests)
  add_test(NAME weftforge_editor184_tests
    COMMAND weftforge_editor184_tests)
  # editor185 retail / shopping venues upgrade
  # (retail facility network definitions
  # kind shopping_mall/department_store/supermarket/convenience_chain/
  # outlet/wholesale_market/boutique_district/warehouse_club with
  # trade-area-span/floor-area/operational-power/daily-
  # shopper-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # entrance_gate/service_desk/atrium/
  # concourse/food_court/loading_dock/
  # checkout_bank/shelf_bank kinds with
  # footfall readiness share, signed net resource flow,
  # shelf_bank stored-goodss/goods-capacity
  # constraints and authored goods-class
  # definitions goods-stage/scheduling-need/
  # staff-need/temperature-window, route link
  # table delivery_route/shuttle_route/connector/
  # promo_route/supply_route/exchange_route kinds with
  # delivery_truck/customer_shuttle/supply_van/mobile_store/
  # wholesale_stall/online_channel channel_classes, from/to nodes,
  # length/leg-count/shopper-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/goods saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # stadium184 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime event
  # simulation NOT_DONE, footfall simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor185_tests
    tests/test_editor185.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor185_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor185_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor185_tests)
  add_test(NAME weftforge_editor185_tests
    COMMAND weftforge_editor185_tests)
  # editor186 food / dining venues upgrade
  # (food facility network definitions
  # kind banquet_hall/casual_restaurant/fast_food/cafe/
  # bakery/catering/fine_dining/food_truck with
  # catchment-span/floor-area/operational-power/daily-
  # diner-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # host_stand/pass_counter/dining_hall/
  # service_aisle/kitchen_line/receiving_dock/
  # serving_bank/menu_bank kinds with
  # service readiness share, signed net resource flow,
  # menu_bank stored-dishes/menu-capacity
  # constraints and authored menu-class
  # definitions dish-stage/scheduling-need/
  # staff-need/temperature-window, route link
  # table ingredient_route/guest_route/connector/
  # tasting_route/prep_route/handover_route kinds with
  # supply_truck/guest_shuttle/prep_van/mobile_kitchen/
  # catering_station/online_ordering channel_classes, from/to nodes,
  # length/leg-count/diner-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/menu saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # retail185 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime food
  # simulation NOT_DONE, kitchen simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor186_tests
    tests/test_editor186.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor186_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor186_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor186_tests)
  add_test(NAME weftforge_editor186_tests
    COMMAND weftforge_editor186_tests)
  # editor187 hotel / lodging venues upgrade
  # (hotel facility network definitions
  # kind grand_hotel/business_hotel/hostel/guesthouse/
  # boutique_hotel/serviced_apartment/resort_lodge/motel with
  # catchment-span/floor-area/operational-power/daily-
  # guest-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # front_desk/key_counter/lobby_hall/
  # service_corridor/housekeeping_line/loading_dock/
  # service_bank/room_bank kinds with
  # service readiness share, signed net resource flow,
  # room_bank stored-rooms/room-capacity
  # constraints and authored room-class
  # definitions room-stage/scheduling-need/
  # staff-need/temperature-window, route link
  # table supply_route/guest_route/connector/
  # tour_route/housekeeping_route/checkin_route kinds with
  # linen_truck/guest_shuttle/housekeeping_van/mobile_checkin/
  # concierge_desk/online_booking channel_classes, from/to nodes,
  # length/leg-count/guest-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/room saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # food186 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime hotel
  # simulation NOT_DONE, booking simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor187_tests
    tests/test_editor187.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor187_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor187_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor187_tests)
  add_test(NAME weftforge_editor187_tests
    COMMAND weftforge_editor187_tests)
  # editor188 office / workplace venues upgrade
  # (office facility network definitions
  # kind office_tower/business_park/coworking/headquarters/
  # branch_office/office_campus/serviced_office/innovation_hub with
  # catchment-span/floor-area/operational-power/daily-
  # occupant-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # reception/security_desk/open_office/
  # service_corridor/meeting_line/loading_dock/
  # service_bank/workspace_bank kinds with
  # service readiness share, signed net resource flow,
  # workspace_bank occupied-workspaces/workspace-capacity
  # constraints and authored workspace-class
  # definitions workspace-stage/scheduling-need/
  # staff-need/temperature-window, route link
  # table supply_route/tenant_route/connector/
  # visitor_route/logistics_route/access_route kinds with
  # supply_truck/tenant_shuttle/facility_van/mobile_access/
  # concierge_desk/online_reservation channel_classes, from/to nodes,
  # length/leg-count/occupant-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/workspace saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # hotel187 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime office
  # simulation NOT_DONE, tenant simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor188_tests
    tests/test_editor188.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor188_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor188_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor188_tests)
  add_test(NAME weftforge_editor188_tests
    COMMAND weftforge_editor188_tests)
  # editor189 residential / community venues upgrade
  # (residential facility network definitions
  # kind apartment_block/villa_district/dormitory_complex/senior_living/
  # cohousing/row_house/highrise_residential/suburban_community with
  # catchment-span/floor-area/operational-power/daily-
  # resident-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # lobby/gate_desk/courtyard/
  # service_corridor/amenity_line/loading_dock/
  # service_bank/dwelling_bank kinds with
  # service readiness share, signed net resource flow,
  # dwelling_bank occupied-dwellings/dwelling-capacity
  # constraints and authored dwelling-class
  # definitions dwelling-stage/scheduling-need/
  # staff-need/temperature-window, route link
  # table supply_route/resident_route/connector/
  # guest_route/logistics_route/access_route kinds with
  # supply_truck/resident_shuttle/community_van/mobile_access/
  # concierge_desk/online_leasing channel_classes, from/to nodes,
  # length/leg-count/resident-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/dwelling saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # office188 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime residential
  # simulation NOT_DONE, resident simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor189_tests
    tests/test_editor189.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor189_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor189_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor189_tests)
  add_test(NAME weftforge_editor189_tests
    COMMAND weftforge_editor189_tests)
  # editor190 factory / manufacturing venues upgrade
  # (factory facility network definitions
  # kind assembly_plant/machining_plant/electronics_factory/chemical_plant/
  # textile_mill/cannery_plant/gigafactory/workshop_cluster with
  # catchment-span/floor-area/operational-power/daily-
  # worker-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # gatehouse/dispatch_desk/factory_yard/
  # conveyor_corridor/production_line/loading_dock/
  # service_bank/workstation_bank kinds with
  # service readiness share, signed net resource flow,
  # workstation_bank occupied-workstations/workstation-capacity
  # constraints and authored workstation-class
  # definitions workstation-stage/scheduling-need/
  # staff-need/temperature-window, route link
  # table supply_route/worker_route/connector/
  # visitor_route/logistics_route/access_route kinds with
  # supply_truck/worker_shuttle/factory_van/mobile_access/
  # control_console/remote_monitoring channel_classes, from/to nodes,
  # length/leg-count/worker-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/workstation saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # residential189 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime manufacturing
  # simulation NOT_DONE, worker simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor190_tests
    tests/test_editor190.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor190_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor190_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor190_tests)
  add_test(NAME weftforge_editor190_tests
    COMMAND weftforge_editor190_tests)
  # editor191 powerplant / energy station upgrade
  # (powerplant facility network definitions
  # kind thermal_plant/hydro_plant/nuclear_plant/wind_farm/
  # solar_farm/geothermal_plant/pumped_storage/biomass_plant with
  # catchment-span/floor-area/operational-power/daily-
  # generation-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # gatehouse/control_desk/plant_yard/
  # busbar_corridor/generation_line/fuel_dock/
  # grid_bank/generator_bank kinds with
  # service readiness share, signed net resource flow,
  # generator_bank online-generators/generator-capacity
  # constraints and authored generator-class
  # definitions generator-stage/scheduling-need/
  # fuel-need/temperature-window, route link
  # table fuel_route/crew_route/connector/
  # visitor_route/grid_route/access_route kinds with
  # fuel_tanker/crew_shuttle/plant_van/mobile_access/
  # control_console/remote_monitoring channel_classes, from/to nodes,
  # length/leg-count/crew-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/generator saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # factory190 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime generation
  # simulation NOT_DONE, fuel simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor191_tests
    tests/test_editor191.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor191_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor191_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor191_tests)
  add_test(NAME weftforge_editor191_tests
    COMMAND weftforge_editor191_tests)
  # editor192 recycling / waste sorting upgrade
  # (recycling facility network definitions
  # kind sorting_center/recycling_plant/hazardous_treatment_plant/composting_site/
  # e_waste_center/incineration_plant/transfer_station/landfill with
  # catchment-span/floor-area/operational-power/daily-
  # sorting-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # intake_gate/dispatch_desk/sorting_yard/
  # conveyor_corridor/sorting_line/intake_dock/
  # outbound_bank/waste_bank kinds with
  # service readiness share, signed net resource flow,
  # waste_bank stored-waste/storage-capacity
  # constraints and authored waste-class
  # definitions sorting-stage/scheduling-need/
  # staff-need/temperature-window, route link
  # table intake_route/crew_route/connector/
  # public_route/outbound_route/access_route kinds with
  # waste_truck/crew_shuttle/site_van/mobile_access/
  # control_console/remote_monitoring channel_classes, from/to nodes,
  # length/leg-count/crew-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/waste saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # powerplant191 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime sorting
  # simulation NOT_DONE, recycling simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor192_tests
    tests/test_editor192.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor192_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor192_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor192_tests)
  add_test(NAME weftforge_editor192_tests
    COMMAND weftforge_editor192_tests)
  # editor193 park / green space upgrade
  # (park facility network definitions
  # kind urban_park/botanical_garden/wetland_park/forest_park/
  # sports_park/community_garden/riverside_park/nature_reserve with
  # catchment-span/site-area/operational-power/daily-
  # visit-demand/daily-service-capacity/
  # water-inbound/water-outbound/water-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # water conservation, node table
  # park_gate/visitor_desk/activity_lawn/
  # path_corridor/trail_line/supply_dock/
  # service_bank/green_bank kinds with
  # service readiness share, signed net water flow,
  # green_bank stored-green/storage-capacity
  # constraints and authored green-class
  # definitions growth-stage/scheduling-need/
  # staff-need/temperature-window, route link
  # table entry_route/crew_route/connector/
  # public_route/service_route/access_route kinds with
  # service_truck/crew_shuttle/park_van/mobile_access/
  # control_console/remote_monitoring channel_classes, from/to nodes,
  # length/leg-count/crew-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/water pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # water imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/green saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # recycling192 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime visitor
  # simulation NOT_DONE, park simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor193_tests
    tests/test_editor193.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor193_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor193_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor193_tests)
  add_test(NAME weftforge_editor193_tests
    COMMAND weftforge_editor193_tests)
  # editor194 cemetery / memorial upgrade
  # (cemetery facility network definitions
  # kind public_cemetery/memorial_park/garden_cemetery/mausoleum/
  # war_memorial/memorial_hall/crematorium/columbarium with
  # catchment-span/site-area/operational-power/daily-
  # visit-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # cemetery_gate/reception_desk/memorial_lawn/
  # path_corridor/procession_line/supply_dock/
  # service_bank/plot_bank kinds with
  # service readiness share, signed net resource flow,
  # plot_bank stored-green/storage-capacity
  # constraints and authored plot-class
  # definitions growth-stage/scheduling-need/
  # staff-need/temperature-window, route link
  # table entry_route/staff_route/connector/
  # visitor_route/service_route/access_route kinds with
  # service_vehicle/staff_shuttle/memorial_van/visitor_access/
  # control_console/remote_monitoring channel_classes, from/to nodes,
  # length/leg-count/crew-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/green saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # recycling192 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime visitor
  # simulation NOT_DONE, cemetery simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor194_tests
    tests/test_editor194.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor194_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor194_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor194_tests)
  add_test(NAME weftforge_editor194_tests
    COMMAND weftforge_editor194_tests)
  # editor195 worship / prayer place upgrade
  # (worship facility network definitions
  # kind temple/monastery/shrine/church/
  # mosque/prayer_hall/religious_school/chapel with
  # catchment-span/site-area/operational-power/daily-
  # visit-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # worship_gate/reception_desk/assembly_hall/
  # aisle_corridor/queue_line/supply_dock/
  # service_bank/seat_bank kinds with
  # service readiness share, signed net resource flow,
  # seat_bank occupied-seats/seat-capacity
  # constraints and authored seat-class
  # definitions seat-stage/scheduling-need/
  # staff-need/temperature-window, route link
  # table entry_route/staff_route/connector/
  # attendee_route/service_route/access_route kinds with
  # service_vehicle/staff_shuttle/shuttle_van/attendee_access/
  # control_console/remote_monitoring channel_classes, from/to nodes,
  # length/leg-count/crew-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/seat saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # cemetery194 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime worship/seat
  # scheduling NOT_DONE, worship simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor195_tests
    tests/test_editor195.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor195_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor195_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor195_tests)
  add_test(NAME weftforge_editor195_tests
    COMMAND weftforge_editor195_tests)
  # editor196 culture / theatre upgrade
  # (theatre facility network definitions
  # kind theatre/opera_house/concert_hall/cinema/
  # playhouse/amphitheatre/dance_theatre/puppet_theatre with
  # catchment-span/site-area/operational-power/daily-
  # visit-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # lobby/box_office/auditorium/
  # aisle_corridor/queue_line/stage_dock/
  # service_bank/seat_bank kinds with
  # service readiness share, signed net resource flow,
  # seat_bank occupied-seats/seat-capacity
  # constraints and authored seat-class
  # definitions seat-stage/scheduling-need/
  # staff-need/temperature-window, route link
  # table entry_route/staff_route/connector/
  # audience_route/service_route/access_route kinds with
  # service_vehicle/staff_shuttle/shuttle_van/audience_access/
  # control_console/remote_monitoring channel_classes, from/to nodes,
  # length/leg-count/crew-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/seat saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # worship195 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime performance/seat
  # scheduling NOT_DONE, theatre simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor196_tests
    tests/test_editor196.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor196_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor196_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor196_tests)
  add_test(NAME weftforge_editor196_tests
    COMMAND weftforge_editor196_tests)
  # editor197 library / archives upgrade
  # (library facility network definitions
  # kind national_library/university_library/digital_library/community_library/
  # children_library/public_library/special_collection/archives with
  # catchment-span/site-area/operational-power/daily-
  # loan-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # entrance_hall/circulation_desk/reading_room/
  # stack_aisle/loan_queue/delivery_dock/
  # service_bank/collection_bank kinds with
  # service readiness share, signed net resource flow,
  # collection_bank on-loan-items/collection-capacity
  # constraints and authored collection-class
  # definitions collection-stage/scheduling-need/
  # staff-need/temperature-window, route link
  # table entry_route/staff_route/connector/
  # reader_route/service_route/access_route kinds with
  # service_vehicle/staff_shuttle/book_van/reader_access/
  # control_console/remote_monitoring channel_classes, from/to nodes,
  # length/leg-count/crew-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/collection saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # theatre196 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime lending/collection
  # scheduling NOT_DONE, library simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor197_tests
    tests/test_editor197.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor197_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor197_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor197_tests)
  add_test(NAME weftforge_editor197_tests
    COMMAND weftforge_editor197_tests)
  # editor198 museum / exhibition upgrade
  # (museum facility network definitions
  # kind history_museum/art_museum/science_museum/natural_history_museum/
  # children_museum/memorial_museum/exhibition_center/heritage_museum with
  # catchment-span/site-area/operational-power/daily-
  # visit-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # entrance_hall/admission_desk/exhibition_gallery/
  # exhibit_aisle/visit_queue/loading_dock/
  # service_bank/exhibit_bank kinds with
  # service readiness share, signed net resource flow,
  # exhibit_bank on-display-items/exhibit-capacity
  # constraints and authored exhibit-class
  # definitions exhibit-stage/scheduling-need/
  # staff-need/temperature-window, route link
  # table entry_route/staff_route/connector/
  # visitor_route/service_route/access_route kinds with
  # service_vehicle/staff_shuttle/exhibit_van/visitor_access/
  # control_console/remote_monitoring channel_classes, from/to nodes,
  # length/leg-count/crew-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/exhibit saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # library197 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime visit/exhibit
  # scheduling NOT_DONE, museum simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor198_tests
    tests/test_editor198.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor198_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor198_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor198_tests)
  add_test(NAME weftforge_editor198_tests
    COMMAND weftforge_editor198_tests)
  # editor199 zoo / aquarium upgrade
  # (zoo facility network definitions
  # kind zoo/aquarium/safari_park/bird_park/
  # reptile_house/marine_park/wildlife_sanctuary/petting_zoo with
  # catchment-span/site-area/operational-power/daily-
  # guest-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # entrance_hall/entry_gate/habitat_gallery/
  # enclosure_aisle/viewing_queue/loading_dock/
  # service_bank/animal_bank kinds with
  # service readiness share, signed net resource flow,
  # animal_bank housed-animals/animal-capacity
  # constraints and authored animal-class
  # definitions animal-stage/scheduling-need/
  # staff-need/temperature-window, route link
  # table entry_route/staff_route/connector/
  # guest_route/service_route/access_route kinds with
  # service_vehicle/staff_shuttle/animal_van/guest_access/
  # control_console/remote_monitoring channel_classes, from/to nodes,
  # length/leg-count/crew-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/animal saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # museum198 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime guest/animal
  # scheduling NOT_DONE, zoo simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor199_tests
    tests/test_editor199.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor199_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor199_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor199_tests)
  add_test(NAME weftforge_editor199_tests
    COMMAND weftforge_editor199_tests)
  # editor200 amusement park / theme park upgrade
  # (amusement facility network definitions
  # kind theme_park/amusement_park/water_park/fairground/
  # roller_coaster_park/kids_park/adventure_park/carnival with
  # catchment-span/site-area/operational-power/daily-
  # guest-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # entrance_hall/entry_gate/attraction_gallery/
  # queue_aisle/boarding_queue/loading_dock/
  # service_bank/ride_bank kinds with
  # service readiness share, signed net resource flow,
  # ride_bank operating-rides/ride-capacity
  # constraints and authored ride-class
  # definitions ride-stage/scheduling-need/
  # staff-need/temperature-window, route link
  # table entry_route/staff_route/connector/
  # guest_route/service_route/access_route kinds with
  # service_vehicle/staff_shuttle/ride_van/guest_access/
  # control_console/remote_monitoring channel_classes, from/to nodes,
  # length/leg-count/crew-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/ride saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # zoo199 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime ride/queue
  # scheduling NOT_DONE, amusement simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor200_tests
    tests/test_editor200.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor200_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor200_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor200_tests)
  add_test(NAME weftforge_editor200_tests
    COMMAND weftforge_editor200_tests)
  # editor201 cinema / screening upgrade
  # (cinema facility network definitions
  # kind multiplex/single_screen/drive_in/imax_hall/
  # arthouse/open_air_cinema/vr_cinema/film_archive with
  # catchment-span/site-area/operational-power/daily-
  # audience-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # lobby_hall/ticket_gate/concession_gallery/
  # auditorium_aisle/admission_queue/loading_dock/
  # screen_bank/seat_bank kinds with
  # service readiness share, signed net resource flow,
  # seat_bank operating-seats/seat-capacity
  # constraints and seat_bank/screen_bank authored seat-class
  # definitions seat-stage/scheduling-need/
  # staff-need/temperature-window, route link
  # table entry_route/staff_route/connector/
  # audience_route/service_route/access_route kinds with
  # service_vehicle/staff_shuttle/film_van/audience_access/
  # control_console/remote_monitoring channel_classes, from/to nodes,
  # length/leg-count/crew-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/seat saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # amusement200 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime seat/queue
  # scheduling NOT_DONE, cinema simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor201_tests
    tests/test_editor201.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor201_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor201_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor201_tests)
  add_test(NAME weftforge_editor201_tests
    COMMAND weftforge_editor201_tests)
  # editor202 fitness / wellness upgrade
  # (fitness facility network definitions
  # kind fitness_center/gymnasium/yoga_studio/swim_center/
  # climbing_gym/martial_arts_dojo/rehab_fitness/outdoor_fitness with
  # catchment-span/site-area/operational-power/daily-
  # member-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # reception_hall/entry_gate/locker_gallery/
  # training_aisle/class_queue/loading_dock/
  # course_bank/equipment_bank kinds with
  # service readiness share, signed net resource flow,
  # equipment_bank operating-equipment/equipment-capacity
  # constraints and equipment_bank/course_bank authored equipment-class
  # definitions equipment-stage/scheduling-need/
  # coach-need/temperature-window, route link
  # table entry_route/staff_route/connector/
  # member_route/service_route/access_route kinds with
  # service_vehicle/staff_shuttle/equipment_van/member_access/
  # control_console/remote_monitoring channel_classes, from/to nodes,
  # length/leg-count/crew-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/equipment saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # cinema201 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime fitness/course
  # scheduling NOT_DONE, fitness simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor202_tests
    tests/test_editor202.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor202_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor202_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor202_tests)
  add_test(NAME weftforge_editor202_tests
    COMMAND weftforge_editor202_tests)
  # editor203 beauty / personal-care upgrade
  # (beauty facility network definitions
  # kind beauty_salon/barbershop/nail_studio/spa_center/
  # skin_clinic/massage_center/makeup_studio/wellness_salon with
  # catchment-span/site-area/operational-power/daily-
  # client-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # welcome_lounge/checkin_gate/changing_gallery/
  # treatment_aisle/appointment_queue/supply_dock/
  # appointment_bank/station_bank kinds with
  # service readiness share, signed net resource flow,
  # station_bank operating-station/station-capacity
  # constraints and station_bank/appointment_bank authored station-class
  # definitions station-stage/scheduling-need/
  # therapist-need/temperature-window, route link
  # table entry_route/staff_route/connector/
  # client_route/service_route/access_route kinds with
  # service_vehicle/staff_shuttle/supply_van/client_access/
  # control_console/remote_monitoring channel_classes, from/to nodes,
  # length/leg-count/crew-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/station saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # fitness202 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime beauty/appointment
  # scheduling NOT_DONE, beauty simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor203_tests
    tests/test_editor203.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor203_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor203_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor203_tests)
  add_test(NAME weftforge_editor203_tests
    COMMAND weftforge_editor203_tests)
  # editor204 pet / veterinary-care upgrade
  # (pet facility network definitions
  # kind veterinary_hospital/pet_clinic/pet_boarding/pet_grooming/
  # animal_shelter/pet_daycare/breeding_center/wildlife_rehab with
  # catchment-span/site-area/operational-power/daily-
  # pet-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # owner_lounge/intake_gate/holding_gallery/
  # care_aisle/admission_queue/supply_dock/
  # care_bank/kennel_bank kinds with
  # service readiness share, signed net resource flow,
  # kennel_bank operating-kennel/kennel-capacity
  # constraints and kennel_bank/care_bank authored kennel-class
  # definitions kennel-stage/scheduling-need/
  # vet-need/temperature-window, route link
  # table entry_route/staff_route/connector/
  # pet_route/service_route/access_route kinds with
  # service_vehicle/staff_shuttle/supply_van/owner_access/
  # control_console/remote_monitoring channel_classes, from/to nodes,
  # length/leg-count/crew-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/kennel saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # beauty203 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime pet/admission
  # scheduling NOT_DONE, pet care simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor204_tests
    tests/test_editor204.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor204_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor204_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor204_tests)
  add_test(NAME weftforge_editor204_tests
    COMMAND weftforge_editor204_tests)
  # editor205 auto-repair / 4S-service upgrade
  # (auto-repair facility network definitions
  # kind dealership_4s/repair_shop/tire_center/detailing_center/
  # body_shop/quick_service/ev_service/truck_service with
  # catchment-span/site-area/operational-power/daily-
  # vehicle-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # customer_lounge/intake_gate/vehicle_gallery/
  # service_aisle/appointment_queue/parts_dock/
  # workorder_bank/bay_bank kinds with
  # service readiness share, signed net resource flow,
  # bay_bank operating-bay/bay-capacity
  # constraints and bay_bank/workorder_bank authored bay-class
  # definitions bay-stage/scheduling-need/
  # technician-need/temperature-window, route link
  # table entry_route/staff_route/connector/
  # vehicle_route/service_route/access_route kinds with
  # service_vehicle/staff_shuttle/supply_van/customer_access/
  # control_console/remote_monitoring channel_classes, from/to nodes,
  # length/leg-count/crew-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/bay saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # pet204 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime repair/workorder
  # scheduling NOT_DONE, repair simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor205_tests
    tests/test_editor205.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor205_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor205_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor205_tests)
  add_test(NAME weftforge_editor205_tests
    COMMAND weftforge_editor205_tests)
  # editor206 fuel-station / EV-charging upgrade
  # (fuel-station facility network definitions
  # kind gas_station/hydrogen_station/truck_stop/service_area_fuel/
  # fuel_depot/lpg_station/ev_charging_station/marine_fuel_station with
  # catchment-span/site-area/operational-power/daily-
  # vehicle-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # customer_lounge/intake_gate/fuel_island/
  # service_aisle/queue_lane/tanker_dock/
  # dispenser_bank/charger_bank kinds with
  # service readiness share, signed net resource flow,
  # charger_bank operating-pump/pump-capacity
  # constraints and charger_bank/dispenser_bank authored pump-class
  # definitions pump-stage/scheduling-need/
  # attendant-need/temperature-window, route link
  # table entry_route/staff_route/connector/
  # vehicle_route/service_route/access_route kinds with
  # service_vehicle/staff_shuttle/supply_van/customer_access/
  # control_console/remote_monitoring channel_classes, from/to nodes,
  # length/leg-count/crew-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/pump saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # autorepair205 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime fuel/charging
  # scheduling NOT_DONE, fueling simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor206_tests
    tests/test_editor206.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor206_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor206_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor206_tests)
  add_test(NAME weftforge_editor206_tests
    COMMAND weftforge_editor206_tests)
  # editor207 parking / garage upgrade
  # (parking facility network definitions
  # kind surface_lot/underground_garage/multi_storey_garage/mechanical_garage/
  # valet_garage/bike_parking/truck_parking/park_and_ride with
  # catchment-span/site-area/operational-power/daily-
  # vehicle-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # driver_lounge/entry_gate/parking_deck/
  # circulation_aisle/queue_lane/shuttle_dock/
  # valet_bank/space_bank kinds with
  # service readiness share, signed net resource flow,
  # space_bank operating-space/space-capacity
  # constraints and space_bank/valet_bank authored space-class
  # definitions space-stage/scheduling-need/
  # attendant-need/temperature-window, route link
  # table entry_route/staff_route/connector/
  # vehicle_route/service_route/access_route kinds with
  # service_vehicle/staff_shuttle/supply_van/customer_access/
  # control_console/remote_monitoring channel_classes, from/to nodes,
  # length/leg-count/crew-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/space saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # fuelstation206 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime parking
  # scheduling NOT_DONE, parking simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor207_tests
    tests/test_editor207.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor207_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor207_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor207_tests)
  add_test(NAME weftforge_editor207_tests
    COMMAND weftforge_editor207_tests)
  # editor209 bus / metro transit upgrade
  # (transit facility network definitions
  # kind bus_depot/metro_line/tram_network/brt_corridor/
  # trolleybus/monorail/light_rail/interchange_hub with
  # catchment-span/site-area/operational-power/daily-
  # passenger-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # control_room/fare_gate/platform/
  # concourse/transfer_passage/depot_dock/
  # vehicle_bank/station_bank kinds with
  # service readiness share, signed net resource flow,
  # station_bank operating-berth/berth-capacity
  # constraints and station_bank/vehicle_bank authored service-class
  # definitions service-stage/scheduling-need/
  # crew-need/temperature-window, route link
  # table passenger_route/crew_route/connector/
  # vehicle_route/service_route/access_route kinds with
  # scheduled_service/crew_shuttle/supply_vehicle/passenger_access/
  # control_console/remote_monitoring channel_classes, from/to nodes,
  # length/leg-count/crew-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/berth saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # parking207 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime transit
  # scheduling NOT_DONE, transit simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor209_tests
    tests/test_editor209.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor209_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor209_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor209_tests)
  add_test(NAME weftforge_editor209_tests
    COMMAND weftforge_editor209_tests)
  # editor210 taxi / ride-hailing upgrade
  # (taxi facility network definitions
  # kind taxi_company/ride_hailing_platform/fleet_depot/dispatch_center/
  # airport_taxi_stand/corporate_fleet/premium_limo/shared_mobility_hub with
  # catchment-span/site-area/operational-power/daily-
  # order-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # dispatch_room/pickup_gate/boarding_curb/
  # waiting_hall/transfer_lane/fleet_dock/
  # vehicle_bank/order_bank kinds with
  # service readiness share, signed net resource flow,
  # order_bank operating-vehicle/vehicle-capacity
  # constraints and order_bank/vehicle_bank authored ride-class
  # definitions service-stage/dispatch-need/
  # driver-need/temperature-window, route link
  # table order_route/driver_route/connector/
  # vehicle_route/dispatch_route/access_route kinds with
  # on_demand_ride/driver_shuttle/fleet_vehicle/rider_access/
  # control_console/remote_monitoring channel_classes, from/to nodes,
  # length/leg-count/driver-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/vehicle saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # transit209 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime taxi
  # dispatch NOT_DONE, order simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor210_tests
    tests/test_editor210.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor210_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor210_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor210_tests)
  add_test(NAME weftforge_editor210_tests
    COMMAND weftforge_editor210_tests)
  # editor211 courier / postal upgrade
  # (courier facility network definitions
  # kind sorting_center/postal_branch/courier_outlet/pickup_station/
  # cold_chain_warehouse/same_city_station/cross_border_warehouse/smart_locker_station with
  # catchment-span/site-area/operational-power/daily-
  # parcel-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # sorting_hall/intake_gate/loading_curb/
  # storage_hall/transfer_lane/vehicle_dock/
  # parcel_bank/route_bank kinds with
  # service readiness share, signed net resource flow,
  # route_bank assigned-courier/courier-capacity
  # constraints and route_bank/parcel_bank authored parcel-class
  # definitions service-stage/sorting-need/
  # courier-need/temperature-window, route link
  # table parcel_route/courier_route/connector/
  # trunk_route/sorting_route/access_route kinds with
  # on_demand_delivery/courier_shuttle/fleet_vehicle/customer_access/
  # control_console/remote_monitoring channel_classes, from/to nodes,
  # length/leg-count/crew-capacity/service-
  # radius/scheduling-loss-share/scheduling-flow/
  # scheduling-capacity/scheduling-loss parameters,
  # scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/courier saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # taxi210 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime sorting
  # dispatch NOT_DONE, delivery simulation
  # NOT_DONE, persistence NOT_DONE, real window /
  # real click / GPU NOT_VERIFIED).
  add_executable(weftforge_editor211_tests
    tests/test_editor211.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor211_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor211_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor211_tests)
  add_test(NAME weftforge_editor211_tests
    COMMAND weftforge_editor211_tests)
  # editor212 bank / finance upgrade (bank facility
  # network definitions kind retail_bank/private_bank/
  # corporate_bank/investment_bank/central_bank_branch/
  # credit_union/microfinance/digital_bank with
  # catchment-span/site-area/operational-power/daily-
  # service-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # banking_hall/entry_gate/cash_curb/
  # vault_hall/clearing_lane/atm_dock/
  # account_bank/service_bank kinds with
  # service readiness share, signed net resource flow,
  # service_bank assigned-advisor/advisor-capacity
  # constraints and service_bank/account_bank authored
  # business-class definitions service-stage/processing-
  # need/advisor-need/temperature-window, service link
  # table payment_route/advisory_route/connector/
  # clearing_trunk/vault_route/access_route kinds with
  # on_demand_service/advisor_shuttle/cash_vehicle/
  # customer_access/control_console/remote_monitoring
  # channel_classes, from/to nodes, length/leg-count/
  # crew-capacity/service-radius/scheduling-loss-share/
  # scheduling-flow/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/advisor saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # courier211 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime counter scheduling
  # NOT_DONE, counter service simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor212_tests
    tests/test_editor212.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor212_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor212_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor212_tests)
  add_test(NAME weftforge_editor212_tests
    COMMAND weftforge_editor212_tests)
  # editor213 civic / municipal upgrade (civic facility
  # network definitions kind service_center/permit_center/
  # district_office/social_security/city_hall/
  # community_service/civil_affairs/tax_office with
  # catchment-span/site-area/operational-power/daily-
  # service-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # service_hall/entry_gate/intake_curb/
  # archive_hall/review_lane/self_service_dock/
  # window_bank/case_bank kinds with
  # service readiness share, signed net resource flow,
  # case_bank assigned-clerk/clerk-capacity
  # constraints and case_bank/window_bank authored
  # matter-class definitions service-stage/processing-
  # need/clerk-need/temperature-window, service link
  # table case_route/guidance_route/connector/
  # review_trunk/archive_route/access_route kinds with
  # on_demand_service/clerk_shuttle/document_vehicle/
  # citizen_access/control_console/remote_monitoring
  # channel_classes, from/to nodes, length/leg-count/
  # crew-capacity/service-radius/scheduling-loss-share/
  # scheduling-flow/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/clerk saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # bank212 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime window scheduling
  # NOT_DONE, window service simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor213_tests
    tests/test_editor213.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor213_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor213_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor213_tests)
  add_test(NAME weftforge_editor213_tests
    COMMAND weftforge_editor213_tests)
  # editor214 court / judicial upgrade (court facility
  # network definitions kind supreme_court/high_court/
  # district_court/family_court/administrative_court/
  # intellectual_property_court/maritime_court/mediation_center with
  # catchment-span/site-area/operational-power/daily-
  # hearing-demand/daily-hearing-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # court_hall/security_gate/filing_curb/
  # archive_hall/hearing_lane/self_service_kiosk/
  # courtroom_bank/case_bank kinds with
  # hearing readiness share, signed net resource flow,
  # case_bank assigned-judge/judge-capacity
  # constraints and case_bank/courtroom_bank authored
  # case-class definitions hearing-stage/scheduling-
  # need/judge-need/temperature-window, case link
  # table case_route/guidance_route/connector/
  # hearing_trunk/archive_route/access_route kinds with
  # on_demand_hearing/judge_shuttle/document_vehicle/
  # litigant_access/control_console/remote_monitoring
  # channel_classes, from/to nodes, length/leg-count/
  # crew-capacity/hearing-radius/scheduling-loss-share/
  # scheduling-flow/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/judge saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # civic213 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime hearing/case scheduling
  # NOT_DONE, hearing simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor214_tests
    tests/test_editor214.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor214_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor214_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor214_tests)
  add_test(NAME weftforge_editor214_tests
    COMMAND weftforge_editor214_tests)
  # editor216 prison / correctional upgrade (prison facility
  # network definitions kind correctional_center/womens_prison/
  # detention/open_prison/prison/
  # juvenile/remand/probation_center with
  # catchment-span/site-area/operational-power/daily-
  # custody-demand/daily-custody-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # intake_hall/security_gate/visitation_curb/
  # records_hall/transfer_lane/supply_kiosk/
  # cell_bank/program_bank kinds with
  # custody readiness share, signed net resource flow,
  # program_bank assigned-officer/officer-capacity
  # constraints and program_bank/cell_bank authored
  # custody-class definitions custody-stage/scheduling-
  # need/officer-need/temperature-window, custody link
  # table custody_route/escort_route/connector/
  # transfer_trunk/records_route/access_route kinds with
  # on_demand_transfer/officer_shuttle/supply_vehicle/
  # visitor_access/control_console/remote_monitoring
  # channel_classes, from/to nodes, length/leg-count/
  # crew-capacity/custody-radius/scheduling-loss-share/
  # scheduling-flow/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/officer saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # court214 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime cellblock/correction scheduling
  # NOT_DONE, correction simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor216_tests
    tests/test_editor216.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor216_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor216_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor216_tests)
  add_test(NAME weftforge_editor216_tests
    COMMAND weftforge_editor216_tests)
  # editor217 insurance / social-security upgrade (insurance facility
  # network definitions kind insurance_branch/work_injury_center/
  # medical_insurance_center/commercial_insurer/social_security_office/
  # maternity_center/unemployment_office/pension_center with
  # catchment-span/site-area/operational-power/daily-
  # cover-demand/daily-cover-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # service_hall/verification_gate/intake_counter/
  # archive_hall/settlement_lane/premium_kiosk/
  # policy_bank/claim_bank kinds with
  # cover readiness share, signed net resource flow,
  # claim_bank assigned-adjuster/adjuster-capacity
  # constraints and claim_bank/policy_bank authored
  # cover-class definitions cover-stage/scheduling-
  # need/adjuster-need/temperature-window, policy/claim link
  # table policy_route/claim_route/connector/
  # settlement_trunk/archive_route/access_route kinds with
  # on_demand_settlement/adjuster_shuttle/document_vehicle/
  # client_access/control_console/remote_monitoring
  # channel_classes, from/to nodes, length/leg-count/
  # crew-capacity/cover-radius/scheduling-loss-share/
  # scheduling-flow/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/adjuster saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # prison216 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime insurance/claim scheduling
  # NOT_DONE, claim simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor217_tests
    tests/test_editor217.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor217_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor217_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor217_tests)
  add_test(NAME weftforge_editor217_tests
    COMMAND weftforge_editor217_tests)
  # editor218 telecom / carrier upgrade (telecom facility
  # network definitions kind service_outlet/enterprise_line_center/
  # base_station_site/data_center/carrier_headquarters/
  # channel_outlet/customer_service_center/satellite_ground_station with
  # coverage-span/site-area/operational-power/daily-
  # service-demand/daily-service-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # switch_hall/access_gate/aggregation_point/
  # records_hall/billing_lane/recharge_kiosk/
  # plan_bank/service_bank kinds with
  # service readiness share, signed net resource flow,
  # service_bank assigned-engineer/engineer-capacity
  # constraints and service_bank/plan_bank authored
  # plan-class definitions plan-stage/scheduling-
  # need/engineer-need/temperature-window, service/repair link
  # table service_route/repair_route/connector/
  # backbone_trunk/records_route/access_route kinds with
  # on_demand_provisioning/engineer_shuttle/equipment_vehicle/
  # subscriber_access/control_console/remote_monitoring
  # channel_classes, from/to nodes, length/leg-count/
  # crew-capacity/signal-radius/scheduling-loss-share/
  # scheduling-flow/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/engineer saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # insurance217 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime telecom/base-station scheduling
  # NOT_DONE, plan/service simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor218_tests
    tests/test_editor218.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor218_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor218_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor218_tests)
  add_test(NAME weftforge_editor218_tests
    COMMAND weftforge_editor218_tests)
  # editor219 media / broadcast data layer (media facility
  # network definitions kind studio/production_center/
  # transmission_tower/streaming_center/broadcast_center/
  # radio_station/news_center/tv_station with
  # coverage-span/site-area/operational-power/daily-
  # broadcast-demand/daily-broadcast-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # control_room/ingest_gate/playout_point/
  # archive_hall/scheduling_lane/audience_kiosk/
  # program_bank/channel_bank kinds with
  # broadcast readiness share, signed net resource flow,
  # channel_bank assigned-presenter/presenter-capacity
  # constraints and channel_bank/program_bank authored
  # program-category definitions program-stage/scheduling-
  # need/presenter-need/temperature-window, broadcast/production link
  # table broadcast_route/production_route/connector/
  # distribution_trunk/archive_route/audience_route kinds with
  # on_demand_streaming/crew_shuttle/equipment_vehicle/
  # viewer_access/control_console/remote_monitoring
  # channel_classes, from/to nodes, length/leg-count/
  # crew-capacity/signal-radius/scheduling-loss-share/
  # scheduling-flow/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/presenter saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # telecom218 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime broadcast/program scheduling
  # NOT_DONE, program/channel simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor219_tests
    tests/test_editor219.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor219_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor219_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor219_tests)
  add_test(NAME weftforge_editor219_tests
    COMMAND weftforge_editor219_tests)
  # editor220 internet / datacenter data layer (datacenter facility
  # network definitions kind server_room/cloud_node/
  # exchange_center/edge_node/data_center/
  # rack_hall/compute_center/disaster_recovery_center with
  # service-span/site-area/operational-power/daily-
  # compute-demand/daily-compute-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # operations_room/ingress_gate/distribution_point/
  # backup_hall/fabric_lane/client_kiosk/
  # rack_bank/compute_bank kinds with
  # compute readiness share, signed net resource flow,
  # compute_bank assigned-operator/operator-capacity
  # constraints and compute_bank/rack_bank authored
  # compute-category definitions compute-stage/scheduling-
  # need/operator-need/temperature-window, data/fabric link
  # table data_route/fabric_route/connector/
  # distribution_trunk/backup_route/client_route kinds with
  # on_demand_compute/technician_shuttle/equipment_vehicle/
  # client_access/control_console/remote_monitoring
  # channel_classes, from/to nodes, length/leg-count/
  # technician-capacity/service-radius/scheduling-loss-share/
  # scheduling-flow/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/operator saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # media219 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime datacenter/compute scheduling
  # NOT_DONE, compute workload simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor220_tests
    tests/test_editor220.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor220_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor220_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor220_tests)
  add_test(NAME weftforge_editor220_tests
    COMMAND weftforge_editor220_tests)
  # editor221 ecommerce / warehouse-distribution data layer (ecommerce facility
  # network definitions kind sorting_center/returns_center/
  # cross_border_warehouse/pickup_point/regional_warehouse/
  # front_warehouse/delivery_station/cold_chain_warehouse with
  # service-span/site-area/handling-power/daily-
  # order-demand/daily-order-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # dispatch_room/inbound_gate/distribution_point/
  # overflow_hall/conveyor_lane/customer_kiosk/
  # shelf_bank/packing_bank kinds with
  # order readiness share, signed net resource flow,
  # packing_bank assigned-operator/operator-capacity
  # constraints and packing_bank/shelf_bank authored
  # order-category definitions fulfillment-stage/scheduling-
  # need/operator-need/temperature-window, parcel/conveyor link
  # table parcel_route/conveyor_route/connector/
  # linehaul_trunk/backup_route/customer_route kinds with
  # instant_delivery/courier_shuttle/freight_vehicle/
  # customer_access/dispatch_console/remote_tracking
  # channel_classes, from/to nodes, length/leg-count/
  # courier-capacity/service-radius/scheduling-loss-share/
  # scheduling-flow/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/operator saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # datacenter220 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime warehouse/sorting scheduling
  # NOT_DONE, order simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor221_tests
    tests/test_editor221.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor221_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor221_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor221_tests)
  add_test(NAME weftforge_editor221_tests
    COMMAND weftforge_editor221_tests)
  # editor222 freight / cargo-transfer data layer (freight facility
  # network definitions kind freight_terminal/bulk_cargo_yard/
  # container_yard/rail_freight_station/cargo_hub/
  # transfer_station/express_freight_station/cold_chain_terminal with
  # service-span/site-area/handling-power/daily-
  # freight-demand/daily-freight-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # dispatch_office/inbound_gate/consolidation_point/
  # overflow_yard/transfer_lane/shipper_kiosk/
  # storage_bank/loading_bank kinds with
  # freight readiness share, signed net resource flow,
  # loading_bank assigned-operator/operator-capacity
  # constraints and loading_bank/storage_bank authored
  # waybill-category definitions handling-stage/scheduling-
  # need/operator-need/temperature-window, freight/shunt link
  # table freight_route/shunt_route/connector/
  # linehaul_trunk/backup_route/shipper_route kinds with
  # road_haul/shuttle_truck/container_chassis/
  # shipper_access/rail_dispatch/remote_tracking
  # channel_classes, from/to nodes, length/leg-count/
  # crew-capacity/service-radius/scheduling-loss-share/
  # scheduling-flow/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/operator saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # ecommerce221 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime freight scheduling
  # NOT_DONE, waybill simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor222_tests
    tests/test_editor222.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor222_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor222_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor222_tests)
  add_test(NAME weftforge_editor222_tests
    COMMAND weftforge_editor222_tests)
  # editor223 coldchain / fresh-goods data layer (coldchain facility
  # network definitions kind cold_storage/central_kitchen_coldchain/
  # refrigerated_warehouse/pharma_coldchain_warehouse/fresh_distribution_center/
  # coldchain_transfer_station/front_cold_warehouse/frozen_warehouse with
  # service-span/site-area/refrigeration-power/daily-
  # coldchain-demand/daily-coldchain-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # dispatch_office/inbound_gate/precool_point/
  # overflow_cold_yard/transfer_lane/supplier_kiosk/
  # cold_bank/fresh_bank kinds with
  # cold readiness share, signed net resource flow,
  # fresh_bank assigned-operator/operator-capacity
  # constraints and fresh_bank/cold_bank authored
  # fresh-category definitions fresh-handling-stage/scheduling-
  # need/operator-need/temperature-window, coldchain/transfer link
  # table coldchain_route/transfer_route/connector/
  # trunk_route/backup_route/supplier_route kinds with
  # refrigerated_truck/insulated_shuttle/reefer_container/
  # supplier_access/pharma_dispatch/temperature_telemetry
  # channel_classes, from/to nodes, length/leg-count/
  # crew-capacity/service-radius/scheduling-loss-share/
  # scheduling-flow/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/operator saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # freight222 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime coldchain scheduling
  # NOT_DONE, temperature-control simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor223_tests
    tests/test_editor223.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor223_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor223_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor223_tests)
  add_test(NAME weftforge_editor223_tests
    COMMAND weftforge_editor223_tests)
  # editor224 customs / port data layer (customs facility
  # network definitions kind port_customs/seaport_customs/
  # bonded_zone_customs/railway_port/customs_headquarters_station/
  # inspection_center/airport_customs/border_port with
  # service-span/site-area/inspection-power/daily-
  # declaration-demand/daily-declaration-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # duty_office/entry_gate/screening_point/
  # overflow_inspection_yard/bonded_transfer_lane/broker_kiosk/
  # inspection_bank/declaration_bank kinds with
  # inspection readiness share, signed net resource flow,
  # declaration_bank assigned-operator/operator-capacity
  # constraints and declaration_bank/inspection_bank authored
  # declaration-category definitions declaration-stage/scheduling-
  # need/operator-need/temperature-window, customs/inspection link
  # table customs_route/inspection_route/connector/
  # trunk_route/backup_route/broker_route kinds with
  # sealed_truck/bonded_shuttle/sealed_container/
  # broker_access/railway_dispatch/inspection_telemetry
  # channel_classes, from/to nodes, length/leg-count/
  # crew-capacity/service-radius/scheduling-loss-share/
  # scheduling-flow/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/operator saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # coldchain223 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime inspection scheduling
  # NOT_DONE, runtime declaration scheduling NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor224_tests
    tests/test_editor224.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor224_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor224_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor224_tests)
  add_test(NAME weftforge_editor224_tests
    COMMAND weftforge_editor224_tests)
  # editor225 quality / testing data layer (quality facility
  # network definitions kind testing_laboratory/environmental_monitoring_station/
  # certification_center/special_equipment_inspection_institute/quality_center/
  # metrology_center/food_safety_testing_station/drug_inspection_institute with
  # service-span/site-area/testing-power/daily-
  # sample-demand/daily-sample-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # reception_office/sample_gate/screening_bench/
  # overflow_sample_yard/sealed_transfer_lane/client_kiosk/
  # sample_bank/report_bank kinds with
  # testing readiness share, signed net resource flow,
  # report_bank assigned-analyst/analyst-capacity
  # constraints and report_bank/sample_bank authored
  # sample-category definitions sample-stage/scheduling-
  # need/analyst-need/temperature-window, quality/testing link
  # table quality_route/testing_route/connector/
  # trunk_route/backup_route/client_route kinds with
  # sealed_sample_van/sealed_shuttle/sealed_container/
  # client_access/heavy_equipment_dispatch/testing_telemetry
  # channel_classes, from/to nodes, length/leg-count/
  # crew-capacity/service-radius/scheduling-loss-share/
  # scheduling-flow/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/analyst saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # customs224 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime testing scheduling
  # NOT_DONE, runtime sample simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor225_tests
    tests/test_editor225.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor225_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor225_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor225_tests)
  add_test(NAME weftforge_editor225_tests
    COMMAND weftforge_editor225_tests)
  # editor226 meteorology / monitoring data layer (meteorology facility
  # network definitions kind weather_station/marine_observation_station/
  # radar_station/aviation_weather_station/forecast_center/
  # climate_data_center/agrometeorological_station/upper_air_station with
  # service-span/site-area/sensing-power/daily-
  # observation-demand/daily-observation-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # duty_office/sensor_gate/analysis_bench/
  # overflow_observation_yard/sealed_data_lane/subscriber_kiosk/
  # observation_bank/forecast_bank kinds with
  # observation readiness share, signed net resource flow,
  # forecast_bank assigned-forecaster/forecaster-capacity
  # constraints and forecast_bank/observation_bank authored
  # observation-category definitions observation-stage/scheduling-
  # need/forecaster-need/temperature-window, meteorology/monitoring link
  # table meteorology_route/observation_route/connector/
  # trunk_route/backup_route/subscriber_route kinds with
  # instrument_van/data_shuttle/instrument_container/
  # subscriber_access/heavy_equipment_dispatch/observation_telemetry
  # channel_classes, from/to nodes, length/leg-count/
  # crew-capacity/service-radius/scheduling-loss-share/
  # scheduling-flow/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/forecaster saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # quality225 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime forecast scheduling
  # NOT_DONE, runtime observation simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor226_tests
    tests/test_editor226.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor226_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor226_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor226_tests)
  add_test(NAME weftforge_editor226_tests
    COMMAND weftforge_editor226_tests)
  # editor227 seismic / geological data layer (seismic facility
  # network definitions kind earthquake_station/geodetic_station/
  # seismic_array_station/volcano_monitoring_station/seismic_center/
  # geological_survey_center/strong_motion_station/tsunami_warning_station with
  # service-span/site-area/sensing-power/daily-
  # monitoring-demand/daily-monitoring-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # duty_office/sensor_gate/analysis_bench/
  # overflow_monitoring_yard/sealed_data_lane/subscriber_kiosk/
  # monitoring_bank/warning_bank kinds with
  # monitoring readiness share, signed net resource flow,
  # warning_bank assigned-seismologist/seismologist-capacity
  # constraints and warning_bank/monitoring_bank authored
  # monitoring-category definitions monitoring-stage/scheduling-
  # need/seismologist-need/temperature-window, seismic/geological link
  # table seismic_route/monitoring_route/connector/
  # trunk_route/backup_route/subscriber_route kinds with
  # instrument_van/data_shuttle/instrument_container/
  # subscriber_access/heavy_equipment_dispatch/monitoring_telemetry
  # channel_classes, from/to nodes, length/leg-count/
  # crew-capacity/service-radius/scheduling-loss-share/
  # scheduling-flow/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/seismologist saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # meteorology226 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime warning scheduling
  # NOT_DONE, runtime monitoring simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor227_tests
    tests/test_editor227.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor227_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor227_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor227_tests)
  add_test(NAME weftforge_editor227_tests
    COMMAND weftforge_editor227_tests)
  # editor228 hydrology / flood-control data layer (hydrology facility
  # network definitions kind hydrology_station/flood_control_command_center/
  # flow_station/reservoir_dispatch_center/hydrology_center/
  # water_level_station/rainfall_station/mountain_flood_warning_station with
  # service-span/site-area/gauging-power/daily-
  # gauging-demand/daily-gauging-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # duty_office/gauge_gate/analysis_bench/
  # overflow_gauging_yard/sealed_data_lane/subscriber_kiosk/
  # flow_bank/flood_bank kinds with
  # gauging readiness share, signed net resource flow,
  # flood_bank assigned-hydrologist/hydrologist-capacity
  # constraints and flood_bank/flow_bank authored
  # hydrology-category definitions gauging-stage/scheduling-
  # need/hydrologist-need/temperature-window, hydrology/flood-control link
  # table hydrology_route/gauging_route/connector/
  # trunk_route/backup_route/subscriber_route kinds with
  # gauge_van/data_shuttle/gauge_container/
  # subscriber_access/heavy_equipment_dispatch/hydrology_telemetry
  # channel_classes, from/to nodes, length/leg-count/
  # crew-capacity/service-radius/scheduling-loss-share/
  # scheduling-flow/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/hydrologist saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # seismic227 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime flood-control scheduling
  # NOT_DONE, runtime flow simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor228_tests
    tests/test_editor228.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor228_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor228_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor228_tests)
  add_test(NAME weftforge_editor228_tests
    COMMAND weftforge_editor228_tests)
  # editor229 forestry / forest-fire data layer (forestry facility
  # network definitions kind forestry_center/forest_ranger_station/
  # nursery/forest_farm/fire_lookout_station/
  # forest_fire_command_center/timber_reserve_base/
  # forest_pest_control_station with
  # service-span/site-area/patrol-power/daily-
  # patrol-demand/daily-patrol-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # ranger_office/forest_gate/dispatch_bench/
  # surplus_staging_yard/sealed_equipment_lane/visitor_kiosk/
  # patrol_bank/fire_bank kinds with
  # patrol readiness share, signed net resource transfer,
  # fire_bank assigned-forester/forester-capacity
  # constraints and fire_bank/patrol_bank authored
  # forestry-category definitions patrol-stage/scheduling-
  # need/forester-need/temperature-window, forestry/forest-fire link
  # table forestry_route/patrol_route/forest_connector/forest_road/
  # backup_patrol_route/visitor_route kinds with
  # patrol_vehicle/crew_shuttle/equipment_container/
  # visitor_access/heavy_forestry_dispatch/forest_telemetry
  # channel_classes, from/to nodes, length/leg-count/
  # crew-capacity/service-radius/scheduling-loss-share/
  # scheduling-transfer/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/forester saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # hydrology228 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime forest-fire-prevention scheduling
  # NOT_DONE, runtime patrol simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor229_tests
    tests/test_editor229.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor229_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor229_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor229_tests)
  add_test(NAME weftforge_editor229_tests
    COMMAND weftforge_editor229_tests)
  # editor230 ocean / fishery-administration data layer (ocean facility
  # network definitions kind ocean_center/sea_surveillance_station/
  # island_station/fishing_port_supervision_station/ocean_observation_station/
  # search_rescue_coordination_station/marine_reserve_station/
  # fishery_administration_station with
  # service-span/site-area/patrol-power/daily-
  # patrol-demand/daily-patrol-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # duty_office/harbour_gate/command_bench/
  # reserve_staging_yard/sealed_gear_lane/supply_kiosk/
  # patrol_bank/sea_bank kinds with
  # patrol readiness share, signed net resource transfer,
  # sea_bank assigned-officer/officer-capacity
  # constraints and sea_bank/patrol_bank authored
  # sea-category definitions patrol-stage/scheduling-
  # need/officer-need/temperature-window, ocean/fishery-administration link
  # table ocean_route/patrol_route/sea_connector/harbour_road/
  # backup_patrol_route/supply_route kinds with
  # patrol_vessel/crew_boat/gear_container/
  # supply_access/heavy_ocean_dispatch/sea_telemetry
  # channel_classes, from/to nodes, length/leg-count/
  # crew-capacity/service-radius/scheduling-loss-share/
  # scheduling-transfer/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/officer saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # forestry229 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime marine-surveillance/fishery scheduling
  # NOT_DONE, runtime sea-area simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor230_tests
    tests/test_editor230.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor230_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor230_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor230_tests)
  add_test(NAME weftforge_editor230_tests
    COMMAND weftforge_editor230_tests)
  # editor231 natural-resource / mining-administration data layer (natural-resource facility
  # network definitions kind natural_resource_center/mining_administration_station/
  # mine_supervision_station/reserve_appraisal_center/mining_area_inspection_station/
  # geological_exploration_station/ecological_restoration_supervision_station/
  # mining_rights_registry_station with
  # service-span/site-area/inspection-power/daily-
  # inspection-demand/daily-inspection-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # admin_office/mine_gate/review_bench/
  # sample_staging_yard/sealed_sample_lane/equipment_kiosk/
  # inspection_bank/reserve_bank kinds with
  # inspection readiness share, signed net resource transfer,
  # reserve_bank assigned-inspector/inspector-capacity
  # constraints and reserve_bank/inspection_bank authored
  # mineral-category definitions inspection-stage/scheduling-
  # need/inspector-need/temperature-window, natural-resource/mining-administration link
  # table mining_admin_route/inspection_route/reserve_connector/mine_road/
  # backup_inspection_route/supply_route kinds with
  # inspection_vehicle/crew_shuttle/sample_container/
  # supply_access/heavy_mining_dispatch/mining_telemetry
  # channel_classes, from/to nodes, length/leg-count/
  # crew-capacity/service-radius/scheduling-loss-share/
  # scheduling-transfer/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/inspector saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # ocean230 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime mining-area supervision scheduling
  # NOT_DONE, runtime reserve simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor231_tests
    tests/test_editor231.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor231_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor231_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor231_tests)
  add_test(NAME weftforge_editor231_tests
    COMMAND weftforge_editor231_tests)
  # editor232 eco-inspection / emission-supervision data layer (eco-inspection facility
  # network definitions kind eco_inspection_center/emission_supervision_station/
  # pollution_source_inspection_station/emission_appraisal_center/discharge_monitoring_station/
  # air_quality_monitoring_station/eco_restoration_inspection_station/
  # emission_permit_registry_station with
  # service-span/site-area/inspection-power/daily-
  # inspection-demand/daily-inspection-capacity/
  # emission-inbound/emission-outbound/emission-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # emission conservation, node table
  # inspection_office/plant_gate/sampling_bench/
  # effluent_staging_yard/sealed_sample_lane/reagent_kiosk/
  # emission_bank/quota_bank kinds with
  # inspection readiness share, signed net emission transfer,
  # quota_bank assigned-inspector/inspector-capacity
  # constraints and quota_bank/emission_bank authored
  # emission-category definitions inspection-stage/scheduling-
  # need/inspector-need/temperature-window, eco-inspection/emission-supervision link
  # table eco_inspection_route/supervision_route/quota_connector/plant_road/
  # backup_supervision_route/monitoring_supply_route kinds with
  # patrol_vehicle/crew_shuttle/sample_container/
  # supply_access/heavy_emission_dispatch/emission_telemetry
  # channel_classes, from/to nodes, length/leg-count/
  # crew-capacity/service-radius/scheduling-loss-share/
  # scheduling-transfer/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/emission pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # emission imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/inspector saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # miningadmin231 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime emission supervision scheduling
  # NOT_DONE, runtime quota simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor232_tests
    tests/test_editor232.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor232_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor232_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor232_tests)
  add_test(NAME weftforge_editor232_tests
    COMMAND weftforge_editor232_tests)
  # editor233 emergency-management / rescue data layer (emergency-management facility
  # network definitions kind emergency_command_center/fire_rescue_station/
  # flood_control_rescue_station/earthquake_rescue_team/mine_rescue_station/
  # water_rescue_station/aviation_rescue_station/
  # supply_reserve_depot with
  # service-span/site-area/rescue-power/daily-
  # rescue-demand/daily-rescue-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # command_office/dispatch_gate/rescue_bench/
  # equipment_staging_yard/sealed_supply_lane/supply_kiosk/
  # rescue_bank/supply_bank kinds with
  # rescue readiness share, signed net resource transfer,
  # supply_bank assigned-rescuer/rescuer-capacity
  # constraints and supply_bank/rescue_bank authored
  # rescue-category definitions rescue-stage/scheduling-
  # need/rescuer-need/temperature-window, emergency-management/rescue link
  # table emergency_dispatch_route/rescue_route/supply_connector/station_road/
  # backup_rescue_route/relief_supply_route kinds with
  # rescue_vehicle/crew_shuttle/supply_container/
  # supply_access/heavy_rescue_dispatch/rescue_telemetry
  # channel_classes, from/to nodes, length/leg-count/
  # crew-capacity/service-radius/scheduling-loss-share/
  # scheduling-transfer/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/rescuer saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # ecoadmin232 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime emergency dispatch scheduling
  # NOT_DONE, runtime rescue simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor233_tests
    tests/test_editor233.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor233_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor233_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor233_tests)
  add_test(NAME weftforge_editor233_tests
    COMMAND weftforge_editor233_tests)
  # editor234 workplace-safety / safety-supervision data layer (workplace-safety facility
  # network definitions kind safety_command_center/fire_safety_inspection_station/
  # safety_inspection_station/hazard_monitoring_station/mine_safety_station/
  # construction_safety_station/chemical_safety_center/
  # safety_training_center with
  # service-span/site-area/inspection-power/daily-
  # inspection-demand/daily-inspection-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # safety_office/inspection_gate/inspection_bench/
  # equipment_staging_yard/sealed_hazard_lane/safety_kiosk/
  # hazard_bank/inspection_bank kinds with
  # safety readiness share, signed net resource transfer,
  # inspection_bank assigned-inspector/inspector-capacity
  # constraints and inspection_bank/hazard_bank authored
  # hazard-category definitions hazard-stage/scheduling-
  # need/inspector-need/temperature-window, workplace-safety/safety-supervision link
  # table safety_dispatch_route/inspection_route/hazard_connector/safety_station_road/
  # backup_inspection_route/corrective_action_route kinds with
  # inspection_vehicle/inspector_shuttle/hazard_container/
  # inspection_access/heavy_hazard_dispatch/safety_telemetry
  # channel_classes, from/to nodes, length/leg-count/
  # inspector-capacity/service-radius/scheduling-loss-share/
  # scheduling-transfer/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/inspector saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # emergency233 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime safety inspection scheduling
  # NOT_DONE, runtime hazard simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor234_tests
    tests/test_editor234.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor234_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor234_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor234_tests)
  add_test(NAME weftforge_editor234_tests
    COMMAND weftforge_editor234_tests)
  # editor235 market-regulation / market-supervision data layer (market-regulation facility
  # network definitions kind market_regulation_bureau/enforcement_inspection_station/
  # license_registration_center/food_safety_supervision_station/drug_supervision_station/
  # price_supervision_center/special_equipment_supervision_station/
  # consumer_rights_center with
  # service-span/site-area/enforcement-power/daily-
  # enforcement-demand/daily-enforcement-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # market_office/enforcement_gate/case_review_bench/
  # evidence_staging_yard/sealed_sample_lane/service_kiosk/
  # license_bank/enforcement_bank kinds with
  # market readiness share, signed net resource transfer,
  # enforcement_bank assigned-officer/officer-capacity
  # constraints and enforcement_bank/license_bank authored
  # license-category definitions license-stage/scheduling-
  # need/officer-need/temperature-window, market-regulation/market-supervision link
  # table market_dispatch_route/enforcement_route/license_connector/market_station_road/
  # backup_enforcement_route/corrective_action_route kinds with
  # enforcement_vehicle/officer_shuttle/sample_container/
  # enforcement_access/heavy_equipment_dispatch/market_telemetry
  # channel_classes, from/to nodes, length/leg-count/
  # officer-capacity/service-radius/scheduling-loss-share/
  # scheduling-transfer/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/officer saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # safety234 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime market enforcement scheduling
  # NOT_DONE, runtime license simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor235_tests
    tests/test_editor235.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor235_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor235_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor235_tests)
  add_test(NAME weftforge_editor235_tests
    COMMAND weftforge_editor235_tests)
  # editor236 traffic-enforcement / traffic-police data layer (traffic-enforcement facility
  # network definitions kind traffic_police_detachment/traffic_police_post/
  # vehicle_management_office/accident_handling_center/violation_handling_center/
  # traffic_command_center/vehicle_inspection_station/
  # expressway_traffic_police_station with
  # service-span/site-area/enforcement-power/daily-
  # enforcement-demand/daily-enforcement-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # traffic_office/checkpoint_gate/violation_review_bench/
  # accident_evidence_yard/detained_vehicle_lane/service_kiosk/
  # license_bank/violation_bank kinds with
  # traffic readiness share, signed net resource transfer,
  # violation_bank assigned-officer/officer-capacity
  # constraints and violation_bank/license_bank authored
  # violation-category definitions violation-stage/scheduling-
  # need/officer-need/temperature-window, traffic-enforcement/traffic-police link
  # table traffic_dispatch_route/patrol_route/violation_connector/traffic_station_road/
  # backup_patrol_route/rectification_route kinds with
  # patrol_vehicle/officer_shuttle/evidence_container/
  # checkpoint_access/tow_truck_dispatch/traffic_telemetry
  # channel_classes, from/to nodes, length/leg-count/
  # officer-capacity/service-radius/scheduling-loss-share/
  # scheduling-transfer/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/officer saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # traffic236 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime traffic enforcement scheduling
  # NOT_DONE, runtime violation simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor236_tests
    tests/test_editor236.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor236_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor236_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor236_tests)
  add_test(NAME weftforge_editor236_tests
    COMMAND weftforge_editor236_tests)
  # editor237 urban-enforcement / city-appearance data layer (urban-enforcement facility
  # network definitions kind urban_enforcement_detachment/urban_enforcement_squadron/
  # city_appearance_office/illegal_construction_center/street_order_center/
  # urban_command_center/sanitation_inspection_station/
  # market_order_station with
  # service-span/site-area/enforcement-power/daily-
  # enforcement-demand/daily-enforcement-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # enforcement_office/inspection_gate/case_review_bench/
  # seized_goods_yard/impounded_goods_lane/service_kiosk/
  # permit_bank/case_bank kinds with
  # urban readiness share, signed net resource transfer,
  # case_bank assigned-officer/officer-capacity
  # constraints and case_bank/permit_bank authored
  # case-category definitions case-stage/scheduling-
  # need/officer-need/temperature-window, urban-enforcement/city-appearance link
  # table enforcement_dispatch_route/patrol_route/case_connector/urban_station_road/
  # backup_patrol_route/rectification_route kinds with
  # patrol_vehicle/officer_shuttle/evidence_container/
  # inspection_access/removal_truck_dispatch/enforcement_telemetry
  # channel_classes, from/to nodes, length/leg-count/
  # officer-capacity/service-radius/scheduling-loss-share/
  # scheduling-transfer/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/officer saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # traffic236 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime urban enforcement scheduling
  # NOT_DONE, runtime case simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor237_tests
    tests/test_editor237.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor237_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor237_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor237_tests)
  add_test(NAME weftforge_editor237_tests
    COMMAND weftforge_editor237_tests)
  # editor238 public-health / disease-control data layer (disease-control facility
  # network definitions kind disease_control_center/epidemiology_station/
  # lab_testing_center/vaccination_station/health_supervision_station/
  # quarantine_station/emergency_health_center/
  # community_health_station with
  # service-span/site-area/response-power/daily-
  # investigation-demand/daily-investigation-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # investigation_office/screening_gate/sample_review_bench/
  # specimen_yard/isolation_lane/vaccination_kiosk/
  # survey_bank/case_bank kinds with
  # public-health readiness share, signed net resource transfer,
  # case_bank assigned-investigator/investigator-capacity
  # constraints and case_bank/survey_bank authored
  # case-category definitions case-stage/scheduling-
  # need/investigator-need/temperature-window, public-health/disease-control link
  # table investigation_dispatch_route/sampling_route/case_connector/health_station_road/
  # backup_sampling_route/disinfection_route kinds with
  # sampling_vehicle/investigator_shuttle/specimen_container/
  # screening_access/ambulance_dispatch/health_telemetry
  # channel_classes, from/to nodes, length/leg-count/
  # investigator-capacity/service-radius/scheduling-loss-share/
  # scheduling-transfer/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/investigator saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # urban237 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime disease-control scheduling
  # NOT_DONE, runtime epidemiological-investigation simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor238_tests
    tests/test_editor238.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor238_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor238_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor238_tests)
  add_test(NAME weftforge_editor238_tests
    COMMAND weftforge_editor238_tests)
  # editor239 education supervision / teaching-research data layer (education-supervision facility
  # network definitions kind teaching_research_center/inspection_guidance_station/
  # curriculum_lab_center/teacher_training_station/education_supervision_station/
  # assessment_review_station/emergency_education_center/
  # community_education_station with
  # service-span/site-area/response-power/daily-
  # supervision-demand/daily-supervision-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # supervision_office/review_gate/lesson_review_bench/
  # teaching_archive_yard/remediation_lane/training_kiosk/
  # research_bank/supervision_bank kinds with
  # education-supervision readiness share, signed net resource transfer,
  # supervision_bank assigned-supervisor/supervisor-capacity
  # constraints and supervision_bank/research_bank authored
  # supervision-category definitions supervision-stage/scheduling-
  # need/supervisor-need/temperature-window, education-supervision/teaching-research link
  # table supervision_dispatch_route/inspection_route/supervision_connector/education_station_road/
  # backup_inspection_route/remediation_route kinds with
  # inspection_vehicle/supervisor_shuttle/archive_container/
  # review_access/emergency_dispatch/education_telemetry
  # channel_classes, from/to nodes, length/leg-count/
  # supervisor-capacity/service-radius/scheduling-loss-share/
  # scheduling-transfer/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/supervisor saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # health238 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime education-supervision scheduling
  # NOT_DONE, runtime teaching-research simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor239_tests
    tests/test_editor239.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor239_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor239_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor239_tests)
  add_test(NAME weftforge_editor239_tests
    COMMAND weftforge_editor239_tests)
  # editor240 civil affairs / relief data layer (civil-affairs facility
  # network definitions kind civil_affairs_bureau/relief_station/
  # marriage_registry_station/funeral_service_station/community_service_station/
  # welfare_home/disaster_relief_supply_station/
  # subsistence_review_station with
  # service-span/site-area/response-power/daily-
  # relief-demand/daily-relief-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # relief_office/registry_gate/case_review_bench/
  # relief_archive_yard/assistance_lane/service_kiosk/
  # registry_bank/relief_bank kinds with
  # civil-affairs readiness share, signed net resource transfer,
  # relief_bank assigned-caseworker/caseworker-capacity
  # constraints and relief_bank/registry_bank authored
  # relief-category definitions relief-stage/scheduling-
  # need/caseworker-need/temperature-window, civil-affairs/relief link
  # table relief_dispatch_route/registry_route/relief_connector/civil_station_road/
  # backup_registry_route/assistance_route kinds with
  # relief_vehicle/caseworker_shuttle/records_container/
  # registry_access/emergency_relief_dispatch/civil_telemetry
  # channel_classes, from/to nodes, length/leg-count/
  # caseworker-capacity/service-radius/scheduling-loss-share/
  # scheduling-transfer/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/caseworker saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # education_admin239 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime civil-affairs scheduling
  # NOT_DONE, runtime relief simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor240_tests
    tests/test_editor240.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor240_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor240_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor240_tests)
  add_test(NAME weftforge_editor240_tests
    COMMAND weftforge_editor240_tests)
  # editor241 human resources / employment data layer (human-resources facility
  # network definitions kind human_resources_bureau/employment_service_center/
  # social_security_station/labor_inspection_station/vocational_training_station/
  # talent_market/arbitration_station/
  # community_employment_station with
  # service-span/site-area/response-power/daily-
  # employment-demand/daily-employment-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # employment_office/social_gate/inspection_review_bench/
  # employment_archive_yard/assistance_lane/service_kiosk/
  # social_bank/employment_bank kinds with
  # human-resources readiness share, signed net resource transfer,
  # employment_bank assigned-counselor/counselor-capacity
  # constraints and employment_bank/social_bank authored
  # employment-category definitions employment-stage/scheduling-
  # need/counselor-need/temperature-window, human-resources/employment link
  # table employment_dispatch_route/social_security_route/employment_connector/human_resources_station_road/
  # backup_social_route/assistance_route kinds with
  # employment_vehicle/counselor_shuttle/records_container/
  # social_access/emergency_employment_dispatch/human_resources_telemetry
  # channel_classes, from/to nodes, length/leg-count/
  # counselor-capacity/service-radius/scheduling-loss-share/
  # scheduling-transfer/scheduling-capacity/scheduling-loss
  # parameters, scheduling-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/scheduling-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/counselor saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # civil_affairs240 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime human-resources scheduling
  # NOT_DONE, runtime employment simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor241_tests
    tests/test_editor241.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor241_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor241_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor241_tests)
  add_test(NAME weftforge_editor241_tests
    COMMAND weftforge_editor241_tests)
  # editor242 medical insurance / settlement data layer (medical-insurance facility
  # network definitions kind medical_insurance_bureau/settlement_center/
  # insurance_review_station/fund_audit_station/drug_catalog_station/
  # remote_settlement_station/emergency_medical_fund_center/
  # community_medical_station with
  # service-span/site-area/response-power/daily-
  # settlement-demand/daily-settlement-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # settlement_office/review_gate/audit_review_bench/
  # claim_archive_yard/reimbursement_lane/settlement_kiosk/
  # review_bank/settlement_bank kinds with
  # medical-insurance readiness share, signed net resource transfer,
  # settlement_bank assigned-reviewer/reviewer-capacity
  # constraints and settlement_bank/review_bank authored
  # insurance-category definitions settlement-stage/adjudication-
  # need/reviewer-need/temperature-window, medical-insurance/settlement link
  # table settlement_dispatch_route/insurance_review_route/settlement_connector/medical_insurance_station_road/
  # backup_review_route/reimbursement_route kinds with
  # settlement_vehicle/reviewer_shuttle/records_container/
  # review_access/emergency_settlement_dispatch/medical_insurance_telemetry
  # channel_classes, from/to nodes, length/leg-count/
  # reviewer-capacity/service-radius/adjudication-loss-share/
  # adjudication-transfer/adjudication-capacity/adjudication-loss
  # parameters, adjudication-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/adjudication-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/reviewer saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # human_resources241 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime medical-insurance scheduling
  # NOT_DONE, runtime settlement simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor242_tests
    tests/test_editor242.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor242_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor242_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor242_tests)
  add_test(NAME weftforge_editor242_tests
    COMMAND weftforge_editor242_tests)
  # editor243 housing construction / urban construction data layer (housing-construction facility
  # network definitions kind housing_construction_bureau/quality_inspection_station/
  # construction_permit_station/property_management_station/urban_renewal_station/
  # housing_fund_station/emergency_construction_center/
  # community_housing_station with
  # service-span/site-area/response-power/daily-
  # construction-demand/daily-construction-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # housing_office/inspection_gate/quality_inspection_bench/
  # permit_archive_yard/property_service_lane/housing_kiosk/
  # inspection_bank/construction_bank kinds with
  # housing-construction readiness share, signed net resource transfer,
  # construction_bank assigned-inspector/inspector-capacity
  # constraints and construction_bank/inspection_bank authored
  # construction-category definitions construction-stage/inspection-
  # need/inspector-need/temperature-window, housing-construction/urban-construction link
  # table construction_dispatch_route/quality_inspection_route/housing_connector/housing_construction_station_road/
  # backup_inspection_route/property_service_route kinds with
  # construction_vehicle/inspector_shuttle/permit_container/
  # inspection_access/emergency_construction_dispatch/housing_construction_telemetry
  # channel_classes, from/to nodes, length/leg-count/
  # inspector-capacity/service-radius/inspection-loss-share/
  # inspection-transfer/inspection-capacity/inspection-loss
  # parameters, inspection-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/inspection-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/inspector saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # medical_insurance242 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime housing-construction scheduling
  # NOT_DONE, runtime urban-construction simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor243_tests
    tests/test_editor243.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor243_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor243_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor243_tests)
  add_test(NAME weftforge_editor243_tests
    COMMAND weftforge_editor243_tests)
  # editor244 natural resources planning / territorial planning data layer (natural-resources-planning facility
  # network definitions kind natural_resources_bureau/planning_station/
  # surveying_station/real_estate_registration_station/land_reserve_station/
  # mineral_management_station/emergency_planning_center/
  # community_planning_station with
  # service-span/site-area/response-power/daily-
  # planning-demand/daily-planning-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # planning_office/survey_gate/planning_review_bench/
  # cadastral_archive_yard/registration_service_lane/planning_kiosk/
  # survey_bank/planning_bank kinds with
  # natural-resources-planning readiness share, signed net resource transfer,
  # planning_bank assigned-surveyor/surveyor-capacity
  # constraints and planning_bank/survey_bank authored
  # planning-category definitions planning-stage/survey-
  # need/surveyor-need/temperature-window, natural-resources-planning/territorial-planning link
  # table planning_dispatch_route/survey_review_route/planning_connector/natural_resources_station_road/
  # backup_survey_route/registration_service_route kinds with
  # planning_vehicle/surveyor_shuttle/cadastral_container/
  # survey_access/emergency_planning_dispatch/natural_resources_telemetry
  # channel_classes, from/to nodes, length/leg-count/
  # surveyor-capacity/service-radius/survey-loss-share/
  # survey-transfer/survey-capacity/survey-loss
  # parameters, survey-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/survey-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/surveyor saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # housing_construction243 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime natural-resources-planning scheduling
  # NOT_DONE, runtime territorial-planning simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor244_tests
    tests/test_editor244.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor244_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor244_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor244_tests)
  add_test(NAME weftforge_editor244_tests
    COMMAND weftforge_editor244_tests)
  # editor245 transport operations / transport management data layer (transport-operations facility
  # network definitions kind transport_bureau/transport_management_office/
  # passenger_station_management/freight_supervision_station/bus_operations_station/
  # taxi_rideshare_supervision_station/highway_maintenance_station/
  # community_transport_station with
  # service-span/site-area/response-power/daily-
  # transport-demand/daily-transport-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # transport_office/dispatch_gate/operations_review_bench/
  # vehicle_archive_yard/licensing_service_lane/transport_kiosk/
  # vehicle_bank/operations_bank kinds with
  # transport-operations readiness share, signed net resource transfer,
  # operations_bank assigned-operator/operator-capacity
  # constraints and operations_bank/vehicle_bank authored
  # transport-category definitions transport-stage/operations-
  # need/operator-need/temperature-window, transport-operations/transport-management link
  # table transport_dispatch_route/operations_review_route/transport_connector/transport_station_road/
  # backup_operations_route/licensing_service_route kinds with
  # dispatch_vehicle/operator_shuttle/freight_container/
  # operations_access/emergency_transport_dispatch/transport_telemetry
  # channel_classes, from/to nodes, length/leg-count/
  # operator-capacity/service-radius/operations-loss-share/
  # operations-transfer/operations-capacity/operations-loss
  # parameters, operations-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/operations-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/operator saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # housing_construction243 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime transport-operations scheduling
  # NOT_DONE, runtime transport-management simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor245_tests
    tests/test_editor245.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor245_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor245_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor245_tests)
  add_test(NAME weftforge_editor245_tests
    COMMAND weftforge_editor245_tests)
  # editor246 water affairs / hydrology data layer (water-affairs facility
  # network definitions kind water_bureau/hydrology_station/
  # reservoir_management_station/flood_control_station/irrigation_station/
  # water_supply_station/emergency_water_center/
  # community_water_station with
  # service-span/site-area/response-power/daily-
  # water-demand/daily-water-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # water_office/sluice_gate/hydrology_review_bench/
  # reservoir_archive_yard/water_permit_lane/water_kiosk/
  # reservoir_bank/hydrology_bank kinds with
  # water-affairs readiness share, signed net resource transfer,
  # hydrology_bank assigned-keeper/keeper-capacity
  # constraints and hydrology_bank/reservoir_bank authored
  # water-category definitions water-stage/hydrology-
  # need/keeper-need/temperature-window, water-affairs/hydrology link
  # table water_sluice_route/hydrology_review_route/water_connector/water_station_channel/
  # backup_hydrology_route/water_permit_route kinds with
  # sluice_boat/keeper_shuttle/supply_container/
  # hydrology_access/emergency_water_sluice/water_telemetry
  # channel_classes, from/to nodes, length/leg-count/
  # keeper-capacity/service-radius/hydrology-loss-share/
  # hydrology-transfer/hydrology-capacity/hydrology-loss
  # parameters, hydrology-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/hydrology-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/keeper saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # transport_operations245 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime water-affairs scheduling
  # NOT_DONE, runtime hydrology simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor246_tests
    tests/test_editor246.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor246_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor246_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor246_tests)
  add_test(NAME weftforge_editor246_tests
    COMMAND weftforge_editor246_tests)
  # editor247 agriculture rural affairs / agricultural technology data layer (agriculture-rural facility
  # network definitions kind agriculture_rural_bureau/agricultural_technology_station/
  # livestock_veterinary_station/plant_protection_station/agricultural_machinery_station/
  # seed_station/emergency_agriculture_center/
  # community_agriculture_station with
  # service-span/site-area/response-power/daily-
  # agriculture-demand/daily-agriculture-capacity/
  # resource-inbound/resource-outbound/resource-
  # losses/availability-share/temperature parameters
  # in stated legal domains, facility-kind
  # agreement, exact inbound-outbound-losses
  # resource conservation, node table
  # agriculture_office/field_gate/agritech_review_bench/
  # seed_archive_yard/agriculture_permit_lane/agriculture_kiosk/
  # seed_bank/agritech_bank kinds with
  # agriculture-rural readiness share, signed net resource transfer,
  # agritech_bank assigned-keeper/keeper-capacity
  # constraints and agritech_bank/seed_bank authored
  # agriculture-category definitions agriculture-stage/agritech-
  # need/keeper-need/temperature-window, agriculture-rural/agritech link
  # table field_access_route/agritech_review_route/agriculture_connector/agriculture_station_channel/
  # backup_agritech_route/agriculture_permit_route kinds with
  # field_vehicle/keeper_shuttle/supply_container/
  # agritech_access/emergency_agriculture_vehicle/agriculture_telemetry
  # channel_classes, from/to nodes, length/leg-count/
  # keeper-capacity/service-radius/agritech-loss-share/
  # agritech-transfer/agritech-capacity/agritech-loss
  # parameters, agritech-loss agreement, component/
  # connectivity/resource pure functions withheld
  # by name, named diagnostics duplicate/empty
  # name/parameter out of range/facility-kind
  # conflict/duplicate node/duplicate link/
  # topology conflict/agritech-loss conflict/
  # resource imbalance/dangling node/isolated
  # node/disconnected component/capacity/
  # congestion risk/keeper saturation risk/
  # temperature conflict healed one at a time,
  # transactional named refusals; section of the
  # existing Ecology panel panels79 below the
  # water246 section, not registered, registry
  # stays 68, English copy matching the panel so
  # CJK merge unchanged, runtime agriculture-rural scheduling
  # NOT_DONE, runtime agritech simulation NOT_DONE,
  # persistence NOT_DONE, real window / real click /
  # GPU NOT_VERIFIED).
  add_executable(weftforge_editor247_tests
    tests/test_editor247.cpp
    src/editor/ui_context.cpp
    src/editor/id.cpp
    src/editor/document.cpp
    src/core/result.cpp
    src/core/math.cpp
    src/scene/scene.cpp)
  target_include_directories(weftforge_editor247_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/stb
    ${CMAKE_SOURCE_DIR}/third_party)
  target_link_libraries(weftforge_editor247_tests
    PRIVATE weftforge_imgui)
  wf_apply_warnings(weftforge_editor247_tests)
  add_test(NAME weftforge_editor247_tests
    COMMAND weftforge_editor247_tests)
  add_executable(weftforge_advance109_m9m10_tests
    tests/test_m8_m11_advance109_m9m10.cpp)
  target_include_directories(weftforge_advance109_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance109_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance109_m9m10_tests)
  add_test(NAME weftforge_advance109_m9m10_tests
    COMMAND weftforge_advance109_m9m10_tests)
  add_executable(weftforge_advance109_aicl_m11_tests
    tests/test_m8_m11_advance109_aicl_m11.cpp)
  target_include_directories(weftforge_advance109_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance109_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance109_aicl_m11_tests)
  add_test(NAME weftforge_advance109_aicl_m11_tests
    COMMAND weftforge_advance109_aicl_m11_tests)
  # one-hundred-tenth cut C group: advance110
  # tests (M9 eighteenth-round camera rotation69,
  # M10 160 stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance110_m9m10_tests
    tests/test_m8_m11_advance110_m9m10.cpp)
  target_include_directories(weftforge_advance110_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance110_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance110_m9m10_tests)
  add_test(NAME weftforge_advance110_m9m10_tests
    COMMAND weftforge_advance110_m9m10_tests)
  add_executable(weftforge_advance110_aicl_m11_tests
    tests/test_m8_m11_advance110_aicl_m11.cpp)
  target_include_directories(weftforge_advance110_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance110_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance110_aicl_m11_tests)
  add_test(NAME weftforge_advance110_aicl_m11_tests
    COMMAND weftforge_advance110_aicl_m11_tests)
  # one-hundred-eleventh cut C group: advance111
  # tests (M9 eighteenth-round beach rotation70,
  # M10 162 stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance111_m9m10_tests
    tests/test_m8_m11_advance111_m9m10.cpp)
  target_include_directories(weftforge_advance111_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance111_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance111_m9m10_tests)
  add_test(NAME weftforge_advance111_m9m10_tests
    COMMAND weftforge_advance111_m9m10_tests)
  add_executable(weftforge_advance111_aicl_m11_tests
    tests/test_m8_m11_advance111_aicl_m11.cpp)
  target_include_directories(weftforge_advance111_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance111_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance111_aicl_m11_tests)
  add_test(NAME weftforge_advance111_aicl_m11_tests
    COMMAND weftforge_advance111_aicl_m11_tests)
  # one-hundred-twelfth cut C group: advance112
  # tests (M9 eighteenth-round fresh rotation71,
  # M10 164 stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance112_m9m10_tests
    tests/test_m8_m11_advance112_m9m10.cpp)
  target_include_directories(weftforge_advance112_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance112_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance112_m9m10_tests)
  add_test(NAME weftforge_advance112_m9m10_tests
    COMMAND weftforge_advance112_m9m10_tests)
  add_executable(weftforge_advance112_aicl_m11_tests
    tests/test_m8_m11_advance112_aicl_m11.cpp)
  target_include_directories(weftforge_advance112_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance112_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance112_aicl_m11_tests)
  add_test(NAME weftforge_advance112_aicl_m11_tests
    COMMAND weftforge_advance112_aicl_m11_tests)
  # one-hundred-thirteenth cut C group: advance113
  # tests (M9 eighteenth-round closure summary
  # rotation68-71 summary-only no encode,
  # M10 166 stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance113_m9m10_tests
    tests/test_m8_m11_advance113_m9m10.cpp)
  target_include_directories(weftforge_advance113_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance113_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance113_m9m10_tests)
  add_test(NAME weftforge_advance113_m9m10_tests
    COMMAND weftforge_advance113_m9m10_tests)
  add_executable(weftforge_advance113_aicl_m11_tests
    tests/test_m8_m11_advance113_aicl_m11.cpp)
  target_include_directories(weftforge_advance113_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance113_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance113_aicl_m11_tests)
  add_test(NAME weftforge_advance113_aicl_m11_tests
    COMMAND weftforge_advance113_aicl_m11_tests)
  # one-hundred-fourteenth cut C group: advance114
  # tests (M9 nineteenth-round synthetic rotation72
  # real ffmpeg strict-VBV encode replayed,
  # M10 168 stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance114_m9m10_tests
    tests/test_m8_m11_advance114_m9m10.cpp)
  target_include_directories(weftforge_advance114_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance114_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance114_m9m10_tests)
  add_test(NAME weftforge_advance114_m9m10_tests
    COMMAND weftforge_advance114_m9m10_tests)
  add_executable(weftforge_advance114_aicl_m11_tests
    tests/test_m8_m11_advance114_aicl_m11.cpp)
  target_include_directories(weftforge_advance114_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance114_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance114_aicl_m11_tests)
  add_test(NAME weftforge_advance114_aicl_m11_tests
    COMMAND weftforge_advance114_aicl_m11_tests)
  # one-hundred-fifteenth cut C group: advance115
  # tests (M9 nineteenth-round camera rotation73
  # real ffmpeg strict-VBV encode replayed,
  # M10 170 stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance115_m9m10_tests
    tests/test_m8_m11_advance115_m9m10.cpp)
  target_include_directories(weftforge_advance115_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance115_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance115_m9m10_tests)
  add_test(NAME weftforge_advance115_m9m10_tests
    COMMAND weftforge_advance115_m9m10_tests)
  add_executable(weftforge_advance115_aicl_m11_tests
    tests/test_m8_m11_advance115_aicl_m11.cpp)
  target_include_directories(weftforge_advance115_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance115_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance115_aicl_m11_tests)
  add_test(NAME weftforge_advance115_aicl_m11_tests
    COMMAND weftforge_advance115_aicl_m11_tests)
  # one-hundred-sixteenth cut C group: advance116
  # tests (M9 nineteenth-round beach rotation74
  # real ffmpeg strict-VBV encode replayed,
  # M10 172 stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance116_m9m10_tests
    tests/test_m8_m11_advance116_m9m10.cpp)
  target_include_directories(weftforge_advance116_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance116_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance116_m9m10_tests)
  add_test(NAME weftforge_advance116_m9m10_tests
    COMMAND weftforge_advance116_m9m10_tests)
  add_executable(weftforge_advance116_aicl_m11_tests
    tests/test_m8_m11_advance116_aicl_m11.cpp)
  target_include_directories(weftforge_advance116_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance116_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance116_aicl_m11_tests)
  add_test(NAME weftforge_advance116_aicl_m11_tests
    COMMAND weftforge_advance116_aicl_m11_tests)
  # one-hundred-seventeenth cut C group: advance117
  # tests (M9 nineteenth-round fresh rotation75
  # real ffmpeg strict-VBV encode replayed,
  # M10 174 stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance117_m9m10_tests
    tests/test_m8_m11_advance117_m9m10.cpp)
  target_include_directories(weftforge_advance117_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance117_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance117_m9m10_tests)
  add_test(NAME weftforge_advance117_m9m10_tests
    COMMAND weftforge_advance117_m9m10_tests)
  add_executable(weftforge_advance117_aicl_m11_tests
    tests/test_m8_m11_advance117_aicl_m11.cpp)
  target_include_directories(weftforge_advance117_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance117_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance117_aicl_m11_tests)
  add_test(NAME weftforge_advance117_aicl_m11_tests
    COMMAND weftforge_advance117_aicl_m11_tests)
  # one-hundred-eighteenth cut C group: advance118
  # tests (M9 nineteenth-round closure summary
  # rotation72-75, no encode this cut, M10 176
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance118_m9m10_tests
    tests/test_m8_m11_advance118_m9m10.cpp)
  target_include_directories(weftforge_advance118_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance118_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance118_m9m10_tests)
  add_test(NAME weftforge_advance118_m9m10_tests
    COMMAND weftforge_advance118_m9m10_tests)
  add_executable(weftforge_advance118_aicl_m11_tests
    tests/test_m8_m11_advance118_aicl_m11.cpp)
  target_include_directories(weftforge_advance118_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance118_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance118_aicl_m11_tests)
  add_test(NAME weftforge_advance118_aicl_m11_tests
    COMMAND weftforge_advance118_aicl_m11_tests)
  # one-hundred-nineteenth cut C group: advance119
  # tests (M9 twentieth-round synthetic rotation76
  # real ffmpeg strict-VBV encode replayed,
  # M10 178 stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance119_m9m10_tests
    tests/test_m8_m11_advance119_m9m10.cpp)
  target_include_directories(weftforge_advance119_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance119_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance119_m9m10_tests)
  add_test(NAME weftforge_advance119_m9m10_tests
    COMMAND weftforge_advance119_m9m10_tests)
  add_executable(weftforge_advance119_aicl_m11_tests
    tests/test_m8_m11_advance119_aicl_m11.cpp)
  target_include_directories(weftforge_advance119_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance119_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance119_aicl_m11_tests)
  add_test(NAME weftforge_advance119_aicl_m11_tests
    COMMAND weftforge_advance119_aicl_m11_tests)
  # one-hundred-twentieth cut C group: advance120
  # tests (M9 twentieth-round camera rotation77
  # real ffmpeg strict-VBV encode replayed,
  # M10 180 stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance120_m9m10_tests
    tests/test_m8_m11_advance120_m9m10.cpp)
  target_include_directories(weftforge_advance120_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance120_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance120_m9m10_tests)
  add_test(NAME weftforge_advance120_m9m10_tests
    COMMAND weftforge_advance120_m9m10_tests)
  add_executable(weftforge_advance120_aicl_m11_tests
    tests/test_m8_m11_advance120_aicl_m11.cpp)
  target_include_directories(weftforge_advance120_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance120_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance120_aicl_m11_tests)
  add_test(NAME weftforge_advance120_aicl_m11_tests
    COMMAND weftforge_advance120_aicl_m11_tests)
  # one-hundred-twenty-first cut C group: advance121
  # tests (M9 twentieth-round beach rotation78
  # real ffmpeg strict-VBV encode replayed,
  # M10 182 stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance121_m9m10_tests
    tests/test_m8_m11_advance121_m9m10.cpp)
  target_include_directories(weftforge_advance121_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance121_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance121_m9m10_tests)
  add_test(NAME weftforge_advance121_m9m10_tests
    COMMAND weftforge_advance121_m9m10_tests)
  add_executable(weftforge_advance121_aicl_m11_tests
    tests/test_m8_m11_advance121_aicl_m11.cpp)
  target_include_directories(weftforge_advance121_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance121_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance121_aicl_m11_tests)
  add_test(NAME weftforge_advance121_aicl_m11_tests
    COMMAND weftforge_advance121_aicl_m11_tests)
  # one-hundred-twenty-second cut C group: advance122
  # tests (M9 twentieth-round fresh rotation79
  # real ffmpeg strict-VBV encode replayed,
  # M10 184 stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance122_m9m10_tests
    tests/test_m8_m11_advance122_m9m10.cpp)
  target_include_directories(weftforge_advance122_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance122_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance122_m9m10_tests)
  add_test(NAME weftforge_advance122_m9m10_tests
    COMMAND weftforge_advance122_m9m10_tests)
  add_executable(weftforge_advance122_aicl_m11_tests
    tests/test_m8_m11_advance122_aicl_m11.cpp)
  target_include_directories(weftforge_advance122_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance122_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance122_aicl_m11_tests)
  add_test(NAME weftforge_advance122_aicl_m11_tests
    COMMAND weftforge_advance122_aicl_m11_tests)
  # one-hundred-twenty-third cut C group: advance123
  # tests (M9 twentieth-round closure summary
  # rotation76-79, no encode this cut, M10 186
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance123_m9m10_tests
    tests/test_m8_m11_advance123_m9m10.cpp)
  target_include_directories(weftforge_advance123_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance123_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance123_m9m10_tests)
  add_test(NAME weftforge_advance123_m9m10_tests
    COMMAND weftforge_advance123_m9m10_tests)
  add_executable(weftforge_advance123_aicl_m11_tests
    tests/test_m8_m11_advance123_aicl_m11.cpp)
  target_include_directories(weftforge_advance123_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance123_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance123_aicl_m11_tests)
  add_test(NAME weftforge_advance123_aicl_m11_tests
    COMMAND weftforge_advance123_aicl_m11_tests)
  # one-hundred-twenty-fourth cut C group: advance124
  # tests (M9 twenty-first-round synthetic rotation80
  # real ffmpeg strict-VBV encode replayed, M10 188
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance124_m9m10_tests
    tests/test_m8_m11_advance124_m9m10.cpp)
  target_include_directories(weftforge_advance124_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance124_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance124_m9m10_tests)
  add_test(NAME weftforge_advance124_m9m10_tests
    COMMAND weftforge_advance124_m9m10_tests)
  add_executable(weftforge_advance124_aicl_m11_tests
    tests/test_m8_m11_advance124_aicl_m11.cpp)
  target_include_directories(weftforge_advance124_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance124_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance124_aicl_m11_tests)
  add_test(NAME weftforge_advance124_aicl_m11_tests
    COMMAND weftforge_advance124_aicl_m11_tests)
  # one-hundred-twenty-fifth cut C group: advance125
  # tests (M9 twenty-first-round camera rotation81
  # real ffmpeg strict-VBV encode replayed, M10 190
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance125_m9m10_tests
    tests/test_m8_m11_advance125_m9m10.cpp)
  target_include_directories(weftforge_advance125_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance125_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance125_m9m10_tests)
  add_test(NAME weftforge_advance125_m9m10_tests
    COMMAND weftforge_advance125_m9m10_tests)
  add_executable(weftforge_advance125_aicl_m11_tests
    tests/test_m8_m11_advance125_aicl_m11.cpp)
  target_include_directories(weftforge_advance125_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance125_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance125_aicl_m11_tests)
  add_test(NAME weftforge_advance125_aicl_m11_tests
    COMMAND weftforge_advance125_aicl_m11_tests)
  # one-hundred-twenty-sixth cut C group: advance126
  # tests (M9 twenty-first-round beach rotation82
  # real ffmpeg strict-VBV encode replayed, M10 192
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance126_m9m10_tests
    tests/test_m8_m11_advance126_m9m10.cpp)
  target_include_directories(weftforge_advance126_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance126_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance126_m9m10_tests)
  add_test(NAME weftforge_advance126_m9m10_tests
    COMMAND weftforge_advance126_m9m10_tests)
  add_executable(weftforge_advance126_aicl_m11_tests
    tests/test_m8_m11_advance126_aicl_m11.cpp)
  target_include_directories(weftforge_advance126_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance126_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance126_aicl_m11_tests)
  add_test(NAME weftforge_advance126_aicl_m11_tests
    COMMAND weftforge_advance126_aicl_m11_tests)
  # one-hundred-twenty-seventh cut C group: advance127
  # tests (M9 twenty-first-round fresh rotation83
  # real ffmpeg strict-VBV encode replayed, M10 194
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance127_m9m10_tests
    tests/test_m8_m11_advance127_m9m10.cpp)
  target_include_directories(weftforge_advance127_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance127_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance127_m9m10_tests)
  add_test(NAME weftforge_advance127_m9m10_tests
    COMMAND weftforge_advance127_m9m10_tests)
  add_executable(weftforge_advance127_aicl_m11_tests
    tests/test_m8_m11_advance127_aicl_m11.cpp)
  target_include_directories(weftforge_advance127_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance127_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance127_aicl_m11_tests)
  add_test(NAME weftforge_advance127_aicl_m11_tests
    COMMAND weftforge_advance127_aicl_m11_tests)
  # one-hundred-twenty-eighth cut C group: advance128
  # tests (M9 twenty-first-round closure summary
  # rotation80-83, no encode this cut, M10 196
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance128_m9m10_tests
    tests/test_m8_m11_advance128_m9m10.cpp)
  target_include_directories(weftforge_advance128_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance128_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance128_m9m10_tests)
  add_test(NAME weftforge_advance128_m9m10_tests
    COMMAND weftforge_advance128_m9m10_tests)
  add_executable(weftforge_advance128_aicl_m11_tests
    tests/test_m8_m11_advance128_aicl_m11.cpp)
  target_include_directories(weftforge_advance128_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance128_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance128_aicl_m11_tests)
  add_test(NAME weftforge_advance128_aicl_m11_tests
    COMMAND weftforge_advance128_aicl_m11_tests)
  # one-hundred-twenty-ninth cut C group: advance129
  # tests (M9 twenty-second-round synthetic_static
  # rotation84 default_2m, M10 198 stages; real GPU
  # NOT_VERIFIED).
  add_executable(weftforge_advance129_m9m10_tests
    tests/test_m8_m11_advance129_m9m10.cpp)
  target_include_directories(weftforge_advance129_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance129_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance129_m9m10_tests)
  add_test(NAME weftforge_advance129_m9m10_tests
    COMMAND weftforge_advance129_m9m10_tests)
  add_executable(weftforge_advance129_aicl_m11_tests
    tests/test_m8_m11_advance129_aicl_m11.cpp)
  target_include_directories(weftforge_advance129_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance129_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance129_aicl_m11_tests)
  add_test(NAME weftforge_advance129_aicl_m11_tests
    COMMAND weftforge_advance129_aicl_m11_tests)
  # one-hundred-thirtieth cut C group: advance130
  # tests (M9 twenty-second-round camera_motion
  # rotation85 tight_2p5m, M10 200 stages; real GPU
  # NOT_VERIFIED).
  add_executable(weftforge_advance130_m9m10_tests
    tests/test_m8_m11_advance130_m9m10.cpp)
  target_include_directories(weftforge_advance130_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance130_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance130_m9m10_tests)
  add_test(NAME weftforge_advance130_m9m10_tests
    COMMAND weftforge_advance130_m9m10_tests)
  add_executable(weftforge_advance130_aicl_m11_tests
    tests/test_m8_m11_advance130_aicl_m11.cpp)
  target_include_directories(weftforge_advance130_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance130_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance130_aicl_m11_tests)
  add_test(NAME weftforge_advance130_aicl_m11_tests
    COMMAND weftforge_advance130_aicl_m11_tests)
  # one-hundred-thirty-first cut C group: advance131
  # tests (M9 twenty-second-round beach_v17
  # rotation86 default_2m, M10 202 stages; real GPU
  # NOT_VERIFIED).
  add_executable(weftforge_advance131_m9m10_tests
    tests/test_m8_m11_advance131_m9m10.cpp)
  target_include_directories(weftforge_advance131_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance131_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance131_m9m10_tests)
  add_test(NAME weftforge_advance131_m9m10_tests
    COMMAND weftforge_advance131_m9m10_tests)
  add_executable(weftforge_advance131_aicl_m11_tests
    tests/test_m8_m11_advance131_aicl_m11.cpp)
  target_include_directories(weftforge_advance131_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance131_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance131_aicl_m11_tests)
  add_test(NAME weftforge_advance131_aicl_m11_tests
    COMMAND weftforge_advance131_aicl_m11_tests)
  # one-hundred-thirty-second cut C group: advance132
  # tests (M9 twenty-second-round fresh rotation87
  # tight_2p5m, M10 204 stages; real GPU
  # NOT_VERIFIED).
  add_executable(weftforge_advance132_m9m10_tests
    tests/test_m8_m11_advance132_m9m10.cpp)
  target_include_directories(weftforge_advance132_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance132_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance132_m9m10_tests)
  add_test(NAME weftforge_advance132_m9m10_tests
    COMMAND weftforge_advance132_m9m10_tests)
  add_executable(weftforge_advance132_aicl_m11_tests
    tests/test_m8_m11_advance132_aicl_m11.cpp)
  target_include_directories(weftforge_advance132_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance132_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance132_aicl_m11_tests)
  add_test(NAME weftforge_advance132_aicl_m11_tests
    COMMAND weftforge_advance132_aicl_m11_tests)
  # one-hundred-thirty-third cut C group: advance133
  # tests (M9 twenty-second-round closure summary
  # rotation84-87 no encode, M10 206 stages; real
  # GPU NOT_VERIFIED).
  add_executable(weftforge_advance133_m9m10_tests
    tests/test_m8_m11_advance133_m9m10.cpp)
  target_include_directories(weftforge_advance133_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance133_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance133_m9m10_tests)
  add_test(NAME weftforge_advance133_m9m10_tests
    COMMAND weftforge_advance133_m9m10_tests)
  add_executable(weftforge_advance133_aicl_m11_tests
    tests/test_m8_m11_advance133_aicl_m11.cpp)
  target_include_directories(weftforge_advance133_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance133_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance133_aicl_m11_tests)
  add_test(NAME weftforge_advance133_aicl_m11_tests
    COMMAND weftforge_advance133_aicl_m11_tests)
  # one-hundred-thirty-fourth cut C group:
  # advance134 tests (M9 twenty-third-round
  # synthetic rotation88, M10 208 stages; real
  # GPU NOT_VERIFIED).
  add_executable(weftforge_advance134_m9m10_tests
    tests/test_m8_m11_advance134_m9m10.cpp)
  target_include_directories(weftforge_advance134_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance134_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance134_m9m10_tests)
  add_test(NAME weftforge_advance134_m9m10_tests
    COMMAND weftforge_advance134_m9m10_tests)
  add_executable(weftforge_advance134_aicl_m11_tests
    tests/test_m8_m11_advance134_aicl_m11.cpp)
  target_include_directories(weftforge_advance134_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance134_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance134_aicl_m11_tests)
  add_test(NAME weftforge_advance134_aicl_m11_tests
    COMMAND weftforge_advance134_aicl_m11_tests)
  # one-hundred-thirty-fifth cut C group:
  # advance135 tests (M9 twenty-third-round
  # camera rotation89, M10 210 stages; real
  # GPU NOT_VERIFIED).
  add_executable(weftforge_advance135_m9m10_tests
    tests/test_m8_m11_advance135_m9m10.cpp)
  target_include_directories(weftforge_advance135_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance135_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance135_m9m10_tests)
  add_test(NAME weftforge_advance135_m9m10_tests
    COMMAND weftforge_advance135_m9m10_tests)
  add_executable(weftforge_advance135_aicl_m11_tests
    tests/test_m8_m11_advance135_aicl_m11.cpp)
  target_include_directories(weftforge_advance135_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance135_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance135_aicl_m11_tests)
  add_test(NAME weftforge_advance135_aicl_m11_tests
    COMMAND weftforge_advance135_aicl_m11_tests)
  # one-hundred-thirty-sixth cut C group:
  # advance136 tests (M9 twenty-third-round
  # beach_v17 rotation90, M10 212 stages; real
  # GPU NOT_VERIFIED).
  add_executable(weftforge_advance136_m9m10_tests
    tests/test_m8_m11_advance136_m9m10.cpp)
  target_include_directories(weftforge_advance136_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance136_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance136_m9m10_tests)
  add_test(NAME weftforge_advance136_m9m10_tests
    COMMAND weftforge_advance136_m9m10_tests)
  add_executable(weftforge_advance136_aicl_m11_tests
    tests/test_m8_m11_advance136_aicl_m11.cpp)
  target_include_directories(weftforge_advance136_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance136_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance136_aicl_m11_tests)
  add_test(NAME weftforge_advance136_aicl_m11_tests
    COMMAND weftforge_advance136_aicl_m11_tests)
  # one-hundred-thirty-seventh cut C group:
  # advance137 tests (M9 twenty-third-round
  # camera_fresh_rerender rotation91, M10 214
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance137_m9m10_tests
    tests/test_m8_m11_advance137_m9m10.cpp)
  target_include_directories(weftforge_advance137_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance137_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance137_m9m10_tests)
  add_test(NAME weftforge_advance137_m9m10_tests
    COMMAND weftforge_advance137_m9m10_tests)
  add_executable(weftforge_advance137_aicl_m11_tests
    tests/test_m8_m11_advance137_aicl_m11.cpp)
  target_include_directories(weftforge_advance137_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance137_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance137_aicl_m11_tests)
  add_test(NAME weftforge_advance137_aicl_m11_tests
    COMMAND weftforge_advance137_aicl_m11_tests)
  # one-hundred-thirty-eighth cut C group:
  # advance138 tests (M9 twenty-third-round
  # closure summary rotation88-91 NO encode,
  # M10 216 stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance138_m9m10_tests
    tests/test_m8_m11_advance138_m9m10.cpp)
  target_include_directories(weftforge_advance138_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance138_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance138_m9m10_tests)
  add_test(NAME weftforge_advance138_m9m10_tests
    COMMAND weftforge_advance138_m9m10_tests)
  add_executable(weftforge_advance138_aicl_m11_tests
    tests/test_m8_m11_advance138_aicl_m11.cpp)
  target_include_directories(weftforge_advance138_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance138_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance138_aicl_m11_tests)
  add_test(NAME weftforge_advance138_aicl_m11_tests
    COMMAND weftforge_advance138_aicl_m11_tests)
  # one-hundred-thirty-ninth cut C group:
  # advance139 tests (M9 twenty-fourth-round
  # synthetic_static rotation92, M10 218
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance139_m9m10_tests
    tests/test_m8_m11_advance139_m9m10.cpp)
  target_include_directories(weftforge_advance139_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance139_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance139_m9m10_tests)
  add_test(NAME weftforge_advance139_m9m10_tests
    COMMAND weftforge_advance139_m9m10_tests)
  add_executable(weftforge_advance139_aicl_m11_tests
    tests/test_m8_m11_advance139_aicl_m11.cpp)
  target_include_directories(weftforge_advance139_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance139_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance139_aicl_m11_tests)
  add_test(NAME weftforge_advance139_aicl_m11_tests
    COMMAND weftforge_advance139_aicl_m11_tests)
  # one-hundred-fortieth cut C group:
  # advance140 tests (M9 twenty-fourth-round
  # camera_motion rotation93, M10 220
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance140_m9m10_tests
    tests/test_m8_m11_advance140_m9m10.cpp)
  target_include_directories(weftforge_advance140_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance140_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance140_m9m10_tests)
  add_test(NAME weftforge_advance140_m9m10_tests
    COMMAND weftforge_advance140_m9m10_tests)
  add_executable(weftforge_advance140_aicl_m11_tests
    tests/test_m8_m11_advance140_aicl_m11.cpp)
  target_include_directories(weftforge_advance140_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance140_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance140_aicl_m11_tests)
  add_test(NAME weftforge_advance140_aicl_m11_tests
    COMMAND weftforge_advance140_aicl_m11_tests)
  # one-hundred-forty-first cut C group:
  # advance141 tests (M9 twenty-fourth-round
  # beach_v17 rotation94, M10 222
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance141_m9m10_tests
    tests/test_m8_m11_advance141_m9m10.cpp)
  target_include_directories(weftforge_advance141_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance141_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance141_m9m10_tests)
  add_test(NAME weftforge_advance141_m9m10_tests
    COMMAND weftforge_advance141_m9m10_tests)
  add_executable(weftforge_advance141_aicl_m11_tests
    tests/test_m8_m11_advance141_aicl_m11.cpp)
  target_include_directories(weftforge_advance141_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance141_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance141_aicl_m11_tests)
  add_test(NAME weftforge_advance141_aicl_m11_tests
    COMMAND weftforge_advance141_aicl_m11_tests)
  # one-hundred-forty-second cut C group:
  # advance142 tests (M9 twenty-fourth-round
  # camera_fresh_rerender rotation95, M10 224
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance142_m9m10_tests
    tests/test_m8_m11_advance142_m9m10.cpp)
  target_include_directories(weftforge_advance142_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance142_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance142_m9m10_tests)
  add_test(NAME weftforge_advance142_m9m10_tests
    COMMAND weftforge_advance142_m9m10_tests)
  add_executable(weftforge_advance142_aicl_m11_tests
    tests/test_m8_m11_advance142_aicl_m11.cpp)
  target_include_directories(weftforge_advance142_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance142_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance142_aicl_m11_tests)
  add_test(NAME weftforge_advance142_aicl_m11_tests
    COMMAND weftforge_advance142_aicl_m11_tests)
  # one-hundred-forty-third cut C group:
  # advance143 tests (M9 twenty-fourth-round
  # closure summary rotation92-95, M10 226
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance143_m9m10_tests
    tests/test_m8_m11_advance143_m9m10.cpp)
  target_include_directories(weftforge_advance143_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance143_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance143_m9m10_tests)
  add_test(NAME weftforge_advance143_m9m10_tests
    COMMAND weftforge_advance143_m9m10_tests)
  add_executable(weftforge_advance143_aicl_m11_tests
    tests/test_m8_m11_advance143_aicl_m11.cpp)
  target_include_directories(weftforge_advance143_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance143_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance143_aicl_m11_tests)
  add_test(NAME weftforge_advance143_aicl_m11_tests
    COMMAND weftforge_advance143_aicl_m11_tests)
  # one-hundred-forty-fourth cut C group:
  # advance144 tests (M9 twenty-fifth-round
  # synthetic rotation96, M10 228
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance144_m9m10_tests
    tests/test_m8_m11_advance144_m9m10.cpp)
  target_include_directories(weftforge_advance144_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance144_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance144_m9m10_tests)
  add_test(NAME weftforge_advance144_m9m10_tests
    COMMAND weftforge_advance144_m9m10_tests)
  add_executable(weftforge_advance144_aicl_m11_tests
    tests/test_m8_m11_advance144_aicl_m11.cpp)
  target_include_directories(weftforge_advance144_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance144_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance144_aicl_m11_tests)
  add_test(NAME weftforge_advance144_aicl_m11_tests
    COMMAND weftforge_advance144_aicl_m11_tests)
  # one-hundred-forty-fifth cut C group:
  # advance145 tests (M9 twenty-fifth-round
  # camera rotation97, M10 230
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance145_m9m10_tests
    tests/test_m8_m11_advance145_m9m10.cpp)
  target_include_directories(weftforge_advance145_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance145_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance145_m9m10_tests)
  add_test(NAME weftforge_advance145_m9m10_tests
    COMMAND weftforge_advance145_m9m10_tests)
  add_executable(weftforge_advance145_aicl_m11_tests
    tests/test_m8_m11_advance145_aicl_m11.cpp)
  target_include_directories(weftforge_advance145_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance145_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance145_aicl_m11_tests)
  add_test(NAME weftforge_advance145_aicl_m11_tests
    COMMAND weftforge_advance145_aicl_m11_tests)
  # one-hundred-forty-sixth cut C group:
  # advance146 tests (M9 twenty-fifth-round
  # beach rotation98, M10 232
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance146_m9m10_tests
    tests/test_m8_m11_advance146_m9m10.cpp)
  target_include_directories(weftforge_advance146_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance146_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance146_m9m10_tests)
  add_test(NAME weftforge_advance146_m9m10_tests
    COMMAND weftforge_advance146_m9m10_tests)
  add_executable(weftforge_advance146_aicl_m11_tests
    tests/test_m8_m11_advance146_aicl_m11.cpp)
  target_include_directories(weftforge_advance146_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance146_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance146_aicl_m11_tests)
  add_test(NAME weftforge_advance146_aicl_m11_tests
    COMMAND weftforge_advance146_aicl_m11_tests)
  # one-hundred-forty-seventh cut C group:
  # advance147 tests (M9 twenty-fifth-round
  # fresh rotation99, M10 234
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance147_m9m10_tests
    tests/test_m8_m11_advance147_m9m10.cpp)
  target_include_directories(weftforge_advance147_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance147_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance147_m9m10_tests)
  add_test(NAME weftforge_advance147_m9m10_tests
    COMMAND weftforge_advance147_m9m10_tests)
  add_executable(weftforge_advance147_aicl_m11_tests
    tests/test_m8_m11_advance147_aicl_m11.cpp)
  target_include_directories(weftforge_advance147_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance147_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance147_aicl_m11_tests)
  add_test(NAME weftforge_advance147_aicl_m11_tests
    COMMAND weftforge_advance147_aicl_m11_tests)
  # one-hundred-forty-eighth cut C group:
  # advance148 tests (M9 twenty-fifth-round
  # closure summary rotation96-99 no encode,
  # M10 236 stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance148_m9m10_tests
    tests/test_m8_m11_advance148_m9m10.cpp)
  target_include_directories(weftforge_advance148_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance148_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance148_m9m10_tests)
  add_test(NAME weftforge_advance148_m9m10_tests
    COMMAND weftforge_advance148_m9m10_tests)
  add_executable(weftforge_advance148_aicl_m11_tests
    tests/test_m8_m11_advance148_aicl_m11.cpp)
  target_include_directories(weftforge_advance148_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance148_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance148_aicl_m11_tests)
  add_test(NAME weftforge_advance148_aicl_m11_tests
    COMMAND weftforge_advance148_aicl_m11_tests)
  # one-hundred-forty-ninth cut C group:
  # advance149 tests (M9 twenty-sixth-round
  # synthetic rotation100, M10 238
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance149_m9m10_tests
    tests/test_m8_m11_advance149_m9m10.cpp)
  target_include_directories(weftforge_advance149_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance149_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance149_m9m10_tests)
  add_test(NAME weftforge_advance149_m9m10_tests
    COMMAND weftforge_advance149_m9m10_tests)
  add_executable(weftforge_advance149_aicl_m11_tests
    tests/test_m8_m11_advance149_aicl_m11.cpp)
  target_include_directories(weftforge_advance149_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance149_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance149_aicl_m11_tests)
  add_test(NAME weftforge_advance149_aicl_m11_tests
    COMMAND weftforge_advance149_aicl_m11_tests)
  # one-hundred-fiftieth cut C group:
  # advance150 tests (M9 twenty-sixth-round
  # camera rotation101, M10 240
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance150_m9m10_tests
    tests/test_m8_m11_advance150_m9m10.cpp)
  target_include_directories(weftforge_advance150_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance150_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance150_m9m10_tests)
  add_test(NAME weftforge_advance150_m9m10_tests
    COMMAND weftforge_advance150_m9m10_tests)
  add_executable(weftforge_advance150_aicl_m11_tests
    tests/test_m8_m11_advance150_aicl_m11.cpp)
  target_include_directories(weftforge_advance150_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance150_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance150_aicl_m11_tests)
  add_test(NAME weftforge_advance150_aicl_m11_tests
    COMMAND weftforge_advance150_aicl_m11_tests)
  # one-hundred-fifty-first cut C group:
  # advance151 tests (M9 twenty-sixth-round
  # beach rotation102, M10 242
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance151_m9m10_tests
    tests/test_m8_m11_advance151_m9m10.cpp)
  target_include_directories(weftforge_advance151_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance151_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance151_m9m10_tests)
  add_test(NAME weftforge_advance151_m9m10_tests
    COMMAND weftforge_advance151_m9m10_tests)
  add_executable(weftforge_advance151_aicl_m11_tests
    tests/test_m8_m11_advance151_aicl_m11.cpp)
  target_include_directories(weftforge_advance151_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance151_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance151_aicl_m11_tests)
  add_test(NAME weftforge_advance151_aicl_m11_tests
    COMMAND weftforge_advance151_aicl_m11_tests)
  # one-hundred-fifty-second cut C group:
  # advance152 tests (M9 twenty-sixth-round
  # fresh rotation103, M10 244
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance152_m9m10_tests
    tests/test_m8_m11_advance152_m9m10.cpp)
  target_include_directories(weftforge_advance152_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance152_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance152_m9m10_tests)
  add_test(NAME weftforge_advance152_m9m10_tests
    COMMAND weftforge_advance152_m9m10_tests)
  add_executable(weftforge_advance152_aicl_m11_tests
    tests/test_m8_m11_advance152_aicl_m11.cpp)
  target_include_directories(weftforge_advance152_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance152_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance152_aicl_m11_tests)
  add_test(NAME weftforge_advance152_aicl_m11_tests
    COMMAND weftforge_advance152_aicl_m11_tests)
  # one-hundred-fifty-third cut C group:
  # advance153 tests (M9 twenty-sixth-round
  # closure summary rotation100-103 no real
  # encode this cut, M10 246 stages; real GPU
  # NOT_VERIFIED).
  add_executable(weftforge_advance153_m9m10_tests
    tests/test_m8_m11_advance153_m9m10.cpp)
  target_include_directories(weftforge_advance153_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance153_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance153_m9m10_tests)
  add_test(NAME weftforge_advance153_m9m10_tests
    COMMAND weftforge_advance153_m9m10_tests)
  add_executable(weftforge_advance153_aicl_m11_tests
    tests/test_m8_m11_advance153_aicl_m11.cpp)
  target_include_directories(weftforge_advance153_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance153_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance153_aicl_m11_tests)
  add_test(NAME weftforge_advance153_aicl_m11_tests
    COMMAND weftforge_advance153_aicl_m11_tests)
  # one-hundred-fifty-fourth cut C group:
  # advance154 tests (M9 twenty-seventh-round
  # synthetic rotation104, M10 248 stages; real
  # GPU NOT_VERIFIED).
  add_executable(weftforge_advance154_m9m10_tests
    tests/test_m8_m11_advance154_m9m10.cpp)
  target_include_directories(weftforge_advance154_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance154_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance154_m9m10_tests)
  add_test(NAME weftforge_advance154_m9m10_tests
    COMMAND weftforge_advance154_m9m10_tests)
  add_executable(weftforge_advance154_aicl_m11_tests
    tests/test_m8_m11_advance154_aicl_m11.cpp)
  target_include_directories(weftforge_advance154_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance154_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance154_aicl_m11_tests)
  add_test(NAME weftforge_advance154_aicl_m11_tests
    COMMAND weftforge_advance154_aicl_m11_tests)
  # one-hundred-fifty-fifth cut C group:
  # advance155 tests (M9 twenty-seventh-round
  # camera rotation105, M10 250 stages; real
  # GPU NOT_VERIFIED).
  add_executable(weftforge_advance155_m9m10_tests
    tests/test_m8_m11_advance155_m9m10.cpp)
  target_include_directories(weftforge_advance155_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance155_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance155_m9m10_tests)
  add_test(NAME weftforge_advance155_m9m10_tests
    COMMAND weftforge_advance155_m9m10_tests)
  add_executable(weftforge_advance155_aicl_m11_tests
    tests/test_m8_m11_advance155_aicl_m11.cpp)
  target_include_directories(weftforge_advance155_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance155_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance155_aicl_m11_tests)
  add_test(NAME weftforge_advance155_aicl_m11_tests
    COMMAND weftforge_advance155_aicl_m11_tests)
  # one-hundred-fifty-sixth cut C group:
  # advance156 tests (M9 twenty-seventh-round
  # beach rotation106, M10 252 stages; real
  # GPU NOT_VERIFIED).
  add_executable(weftforge_advance156_m9m10_tests
    tests/test_m8_m11_advance156_m9m10.cpp)
  target_include_directories(weftforge_advance156_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance156_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance156_m9m10_tests)
  add_test(NAME weftforge_advance156_m9m10_tests
    COMMAND weftforge_advance156_m9m10_tests)
  add_executable(weftforge_advance156_aicl_m11_tests
    tests/test_m8_m11_advance156_aicl_m11.cpp)
  target_include_directories(weftforge_advance156_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance156_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance156_aicl_m11_tests)
  add_test(NAME weftforge_advance156_aicl_m11_tests
    COMMAND weftforge_advance156_aicl_m11_tests)
  # one-hundred-fifty-seventh cut C group:
  # advance157 tests (M9 twenty-seventh-round
  # fresh rotation107, M10 254 stages; real
  # GPU NOT_VERIFIED).
  add_executable(weftforge_advance157_m9m10_tests
    tests/test_m8_m11_advance157_m9m10.cpp)
  target_include_directories(weftforge_advance157_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance157_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance157_m9m10_tests)
  add_test(NAME weftforge_advance157_m9m10_tests
    COMMAND weftforge_advance157_m9m10_tests)
  add_executable(weftforge_advance157_aicl_m11_tests
    tests/test_m8_m11_advance157_aicl_m11.cpp)
  target_include_directories(weftforge_advance157_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance157_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance157_aicl_m11_tests)
  add_test(NAME weftforge_advance157_aicl_m11_tests
    COMMAND weftforge_advance157_aicl_m11_tests)
  # one-hundred-fifty-eighth cut C group:
  # advance158 tests (M9 twenty-seventh-round
  # closure summary rotation104-107 no encode,
  # M10 256 stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance158_m9m10_tests
    tests/test_m8_m11_advance158_m9m10.cpp)
  target_include_directories(weftforge_advance158_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance158_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance158_m9m10_tests)
  add_test(NAME weftforge_advance158_m9m10_tests
    COMMAND weftforge_advance158_m9m10_tests)
  add_executable(weftforge_advance158_aicl_m11_tests
    tests/test_m8_m11_advance158_aicl_m11.cpp)
  target_include_directories(weftforge_advance158_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance158_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance158_aicl_m11_tests)
  add_test(NAME weftforge_advance158_aicl_m11_tests
    COMMAND weftforge_advance158_aicl_m11_tests)
  # one-hundred-fifty-ninth cut C group:
  # advance159 tests (M9 twenty-eighth-round
  # synthetic rotation108, M10 258 stages; real
  # GPU NOT_VERIFIED).
  add_executable(weftforge_advance159_m9m10_tests
    tests/test_m8_m11_advance159_m9m10.cpp)
  target_include_directories(weftforge_advance159_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance159_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance159_m9m10_tests)
  add_test(NAME weftforge_advance159_m9m10_tests
    COMMAND weftforge_advance159_m9m10_tests)
  add_executable(weftforge_advance159_aicl_m11_tests
    tests/test_m8_m11_advance159_aicl_m11.cpp)
  target_include_directories(weftforge_advance159_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance159_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance159_aicl_m11_tests)
  add_test(NAME weftforge_advance159_aicl_m11_tests
    COMMAND weftforge_advance159_aicl_m11_tests)
  # one-hundred-sixtieth cut C group:
  # advance160 tests (M9 twenty-eighth-round
  # camera rotation109, M10 260 stages; real
  # GPU NOT_VERIFIED).
  add_executable(weftforge_advance160_m9m10_tests
    tests/test_m8_m11_advance160_m9m10.cpp)
  target_include_directories(weftforge_advance160_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance160_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance160_m9m10_tests)
  add_test(NAME weftforge_advance160_m9m10_tests
    COMMAND weftforge_advance160_m9m10_tests)
  add_executable(weftforge_advance160_aicl_m11_tests
    tests/test_m8_m11_advance160_aicl_m11.cpp)
  target_include_directories(weftforge_advance160_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance160_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance160_aicl_m11_tests)
  add_test(NAME weftforge_advance160_aicl_m11_tests
    COMMAND weftforge_advance160_aicl_m11_tests)
  # one-hundred-sixty-first cut C group:
  # advance161 tests (M9 twenty-eighth-round
  # beach rotation110, M10 262 stages; real
  # GPU NOT_VERIFIED).
  add_executable(weftforge_advance161_m9m10_tests
    tests/test_m8_m11_advance161_m9m10.cpp)
  target_include_directories(weftforge_advance161_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance161_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance161_m9m10_tests)
  add_test(NAME weftforge_advance161_m9m10_tests
    COMMAND weftforge_advance161_m9m10_tests)
  add_executable(weftforge_advance161_aicl_m11_tests
    tests/test_m8_m11_advance161_aicl_m11.cpp)
  target_include_directories(weftforge_advance161_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance161_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance161_aicl_m11_tests)
  add_test(NAME weftforge_advance161_aicl_m11_tests
    COMMAND weftforge_advance161_aicl_m11_tests)
  # one-hundred-sixty-second cut C group:
  # advance162 tests (M9 twenty-eighth-round
  # fresh rotation111, M10 264 stages; real
  # GPU NOT_VERIFIED).
  add_executable(weftforge_advance162_m9m10_tests
    tests/test_m8_m11_advance162_m9m10.cpp)
  target_include_directories(weftforge_advance162_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance162_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance162_m9m10_tests)
  add_test(NAME weftforge_advance162_m9m10_tests
    COMMAND weftforge_advance162_m9m10_tests)
  add_executable(weftforge_advance162_aicl_m11_tests
    tests/test_m8_m11_advance162_aicl_m11.cpp)
  target_include_directories(weftforge_advance162_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance162_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance162_aicl_m11_tests)
  add_test(NAME weftforge_advance162_aicl_m11_tests
    COMMAND weftforge_advance162_aicl_m11_tests)
  # one-hundred-sixty-third cut C group:
  # advance163 tests (M9 twenty-eighth-round
  # closure summary rotation108-111 no encode,
  # M10 266 stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance163_m9m10_tests
    tests/test_m8_m11_advance163_m9m10.cpp)
  target_include_directories(weftforge_advance163_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance163_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance163_m9m10_tests)
  add_test(NAME weftforge_advance163_m9m10_tests
    COMMAND weftforge_advance163_m9m10_tests)
  add_executable(weftforge_advance163_aicl_m11_tests
    tests/test_m8_m11_advance163_aicl_m11.cpp)
  target_include_directories(weftforge_advance163_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance163_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance163_aicl_m11_tests)
  add_test(NAME weftforge_advance163_aicl_m11_tests
    COMMAND weftforge_advance163_aicl_m11_tests)
  # one-hundred-sixty-fourth cut C group:
  # advance164 tests (M9 twenty-ninth-round
  # synthetic rotation112, M10 268 stages; real
  # GPU NOT_VERIFIED).
  add_executable(weftforge_advance164_m9m10_tests
    tests/test_m8_m11_advance164_m9m10.cpp)
  target_include_directories(weftforge_advance164_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance164_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance164_m9m10_tests)
  add_test(NAME weftforge_advance164_m9m10_tests
    COMMAND weftforge_advance164_m9m10_tests)
  add_executable(weftforge_advance164_aicl_m11_tests
    tests/test_m8_m11_advance164_aicl_m11.cpp)
  target_include_directories(weftforge_advance164_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance164_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance164_aicl_m11_tests)
  add_test(NAME weftforge_advance164_aicl_m11_tests
    COMMAND weftforge_advance164_aicl_m11_tests)
  # one-hundred-sixty-fifth cut C group:
  # advance165 tests (M9 twenty-ninth-round
  # camera rotation113, M10 270 stages; real
  # GPU NOT_VERIFIED).
  add_executable(weftforge_advance165_m9m10_tests
    tests/test_m8_m11_advance165_m9m10.cpp)
  target_include_directories(weftforge_advance165_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance165_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance165_m9m10_tests)
  add_test(NAME weftforge_advance165_m9m10_tests
    COMMAND weftforge_advance165_m9m10_tests)
  add_executable(weftforge_advance165_aicl_m11_tests
    tests/test_m8_m11_advance165_aicl_m11.cpp)
  target_include_directories(weftforge_advance165_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance165_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance165_aicl_m11_tests)
  add_test(NAME weftforge_advance165_aicl_m11_tests
    COMMAND weftforge_advance165_aicl_m11_tests)
  # one-hundred-sixty-sixth cut C group:
  # advance166 tests (M9 twenty-ninth-round
  # beach rotation114, M10 272 stages; real
  # GPU NOT_VERIFIED).
  add_executable(weftforge_advance166_m9m10_tests
    tests/test_m8_m11_advance166_m9m10.cpp)
  target_include_directories(weftforge_advance166_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance166_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance166_m9m10_tests)
  add_test(NAME weftforge_advance166_m9m10_tests
    COMMAND weftforge_advance166_m9m10_tests)
  add_executable(weftforge_advance166_aicl_m11_tests
    tests/test_m8_m11_advance166_aicl_m11.cpp)
  target_include_directories(weftforge_advance166_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance166_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance166_aicl_m11_tests)
  add_test(NAME weftforge_advance166_aicl_m11_tests
    COMMAND weftforge_advance166_aicl_m11_tests)
  # one-hundred-sixty-seventh cut C group:
  # advance167 tests (M9 twenty-ninth-round
  # fresh rotation115, M10 274 stages; real
  # GPU NOT_VERIFIED).
  add_executable(weftforge_advance167_m9m10_tests
    tests/test_m8_m11_advance167_m9m10.cpp)
  target_include_directories(weftforge_advance167_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance167_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance167_m9m10_tests)
  add_test(NAME weftforge_advance167_m9m10_tests
    COMMAND weftforge_advance167_m9m10_tests)
  add_executable(weftforge_advance167_aicl_m11_tests
    tests/test_m8_m11_advance167_aicl_m11.cpp)
  target_include_directories(weftforge_advance167_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance167_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance167_aicl_m11_tests)
  add_test(NAME weftforge_advance167_aicl_m11_tests
    COMMAND weftforge_advance167_aicl_m11_tests)
  # one-hundred-sixty-eighth cut C group:
  # advance168 tests (M9 twenty-ninth-round
  # closure summary rotation112-115, M10 276
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance168_m9m10_tests
    tests/test_m8_m11_advance168_m9m10.cpp)
  target_include_directories(weftforge_advance168_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance168_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance168_m9m10_tests)
  add_test(NAME weftforge_advance168_m9m10_tests
    COMMAND weftforge_advance168_m9m10_tests)
  add_executable(weftforge_advance168_aicl_m11_tests
    tests/test_m8_m11_advance168_aicl_m11.cpp)
  target_include_directories(weftforge_advance168_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance168_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance168_aicl_m11_tests)
  add_test(NAME weftforge_advance168_aicl_m11_tests
    COMMAND weftforge_advance168_aicl_m11_tests)
  # one-hundred-sixty-ninth cut C group:
  # advance169 tests (M9 thirtieth-round
  # synthetic rotation116, M10 278
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance169_m9m10_tests
    tests/test_m8_m11_advance169_m9m10.cpp)
  target_include_directories(weftforge_advance169_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance169_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance169_m9m10_tests)
  add_test(NAME weftforge_advance169_m9m10_tests
    COMMAND weftforge_advance169_m9m10_tests)
  add_executable(weftforge_advance169_aicl_m11_tests
    tests/test_m8_m11_advance169_aicl_m11.cpp)
  target_include_directories(weftforge_advance169_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance169_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance169_aicl_m11_tests)
  add_test(NAME weftforge_advance169_aicl_m11_tests
    COMMAND weftforge_advance169_aicl_m11_tests)
  # one-hundred-seventieth cut C group:
  # advance170 tests (M9 thirtieth-round
  # camera rotation117, M10 280
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance170_m9m10_tests
    tests/test_m8_m11_advance170_m9m10.cpp)
  target_include_directories(weftforge_advance170_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance170_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance170_m9m10_tests)
  add_test(NAME weftforge_advance170_m9m10_tests
    COMMAND weftforge_advance170_m9m10_tests)
  add_executable(weftforge_advance170_aicl_m11_tests
    tests/test_m8_m11_advance170_aicl_m11.cpp)
  target_include_directories(weftforge_advance170_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance170_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance170_aicl_m11_tests)
  add_test(NAME weftforge_advance170_aicl_m11_tests
    COMMAND weftforge_advance170_aicl_m11_tests)
  # one-hundred-seventy-first cut C group:
  # advance171 tests (M9 thirtieth-round
  # beach rotation118, M10 282
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance171_m9m10_tests
    tests/test_m8_m11_advance171_m9m10.cpp)
  target_include_directories(weftforge_advance171_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance171_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance171_m9m10_tests)
  add_test(NAME weftforge_advance171_m9m10_tests
    COMMAND weftforge_advance171_m9m10_tests)
  add_executable(weftforge_advance171_aicl_m11_tests
    tests/test_m8_m11_advance171_aicl_m11.cpp)
  target_include_directories(weftforge_advance171_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance171_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance171_aicl_m11_tests)
  add_test(NAME weftforge_advance171_aicl_m11_tests
    COMMAND weftforge_advance171_aicl_m11_tests)
  # one-hundred-seventy-second cut C group:
  # advance172 tests (M9 thirtieth-round
  # fresh rotation119, M10 284
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance172_m9m10_tests
    tests/test_m8_m11_advance172_m9m10.cpp)
  target_include_directories(weftforge_advance172_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance172_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance172_m9m10_tests)
  add_test(NAME weftforge_advance172_m9m10_tests
    COMMAND weftforge_advance172_m9m10_tests)
  add_executable(weftforge_advance172_aicl_m11_tests
    tests/test_m8_m11_advance172_aicl_m11.cpp)
  target_include_directories(weftforge_advance172_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance172_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance172_aicl_m11_tests)
  add_test(NAME weftforge_advance172_aicl_m11_tests
    COMMAND weftforge_advance172_aicl_m11_tests)
  # one-hundred-seventy-third cut C group:
  # advance173 tests (M9 thirtieth-round
  # closure summary rotation116-119 no real
  # encode, M10 286 stages; real GPU
  # NOT_VERIFIED).
  add_executable(weftforge_advance173_m9m10_tests
    tests/test_m8_m11_advance173_m9m10.cpp)
  target_include_directories(weftforge_advance173_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance173_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance173_m9m10_tests)
  add_test(NAME weftforge_advance173_m9m10_tests
    COMMAND weftforge_advance173_m9m10_tests)
  add_executable(weftforge_advance173_aicl_m11_tests
    tests/test_m8_m11_advance173_aicl_m11.cpp)
  target_include_directories(weftforge_advance173_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance173_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance173_aicl_m11_tests)
  add_test(NAME weftforge_advance173_aicl_m11_tests
    COMMAND weftforge_advance173_aicl_m11_tests)
  # one-hundred-seventy-fourth cut C group:
  # advance174 tests (M9 thirty-first-round
  # synthetic rotation120, M10 288 stages; real
  # GPU NOT_VERIFIED).
  add_executable(weftforge_advance174_m9m10_tests
    tests/test_m8_m11_advance174_m9m10.cpp)
  target_include_directories(weftforge_advance174_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance174_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance174_m9m10_tests)
  add_test(NAME weftforge_advance174_m9m10_tests
    COMMAND weftforge_advance174_m9m10_tests)
  add_executable(weftforge_advance174_aicl_m11_tests
    tests/test_m8_m11_advance174_aicl_m11.cpp)
  target_include_directories(weftforge_advance174_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance174_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance174_aicl_m11_tests)
  add_test(NAME weftforge_advance174_aicl_m11_tests
    COMMAND weftforge_advance174_aicl_m11_tests)
  # one-hundred-seventy-fifth cut C group:
  # advance175 tests (M9 thirty-first-round
  # camera rotation121, M10 290 stages; real
  # GPU NOT_VERIFIED).
  add_executable(weftforge_advance175_m9m10_tests
    tests/test_m8_m11_advance175_m9m10.cpp)
  target_include_directories(weftforge_advance175_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance175_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance175_m9m10_tests)
  add_test(NAME weftforge_advance175_m9m10_tests
    COMMAND weftforge_advance175_m9m10_tests)
  add_executable(weftforge_advance175_aicl_m11_tests
    tests/test_m8_m11_advance175_aicl_m11.cpp)
  target_include_directories(weftforge_advance175_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance175_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance175_aicl_m11_tests)
  add_test(NAME weftforge_advance175_aicl_m11_tests
    COMMAND weftforge_advance175_aicl_m11_tests)
  # one-hundred-seventy-sixth cut C group:
  # advance176 tests (M9 thirty-first-round
  # beach rotation122, M10 292 stages; real
  # GPU NOT_VERIFIED).
  add_executable(weftforge_advance176_m9m10_tests
    tests/test_m8_m11_advance176_m9m10.cpp)
  target_include_directories(weftforge_advance176_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance176_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance176_m9m10_tests)
  add_test(NAME weftforge_advance176_m9m10_tests
    COMMAND weftforge_advance176_m9m10_tests)
  add_executable(weftforge_advance176_aicl_m11_tests
    tests/test_m8_m11_advance176_aicl_m11.cpp)
  target_include_directories(weftforge_advance176_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance176_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance176_aicl_m11_tests)
  add_test(NAME weftforge_advance176_aicl_m11_tests
    COMMAND weftforge_advance176_aicl_m11_tests)
  # one-hundred-seventy-seventh cut C group:
  # advance177 tests (M9 thirty-first-round
  # fresh rotation123, M10 294 stages; real
  # GPU NOT_VERIFIED).
  add_executable(weftforge_advance177_m9m10_tests
    tests/test_m8_m11_advance177_m9m10.cpp)
  target_include_directories(weftforge_advance177_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance177_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance177_m9m10_tests)
  add_test(NAME weftforge_advance177_m9m10_tests
    COMMAND weftforge_advance177_m9m10_tests)
  add_executable(weftforge_advance177_aicl_m11_tests
    tests/test_m8_m11_advance177_aicl_m11.cpp)
  target_include_directories(weftforge_advance177_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance177_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance177_aicl_m11_tests)
  add_test(NAME weftforge_advance177_aicl_m11_tests
    COMMAND weftforge_advance177_aicl_m11_tests)
  # one-hundred-seventy-eighth cut C group:
  # advance178 tests (M9 thirty-first-round
  # closure summary rotation120-123 summary_only,
  # M10 296 stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance178_m9m10_tests
    tests/test_m8_m11_advance178_m9m10.cpp)
  target_include_directories(weftforge_advance178_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance178_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance178_m9m10_tests)
  add_test(NAME weftforge_advance178_m9m10_tests
    COMMAND weftforge_advance178_m9m10_tests)
  add_executable(weftforge_advance178_aicl_m11_tests
    tests/test_m8_m11_advance178_aicl_m11.cpp)
  target_include_directories(weftforge_advance178_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance178_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance178_aicl_m11_tests)
  add_test(NAME weftforge_advance178_aicl_m11_tests
    COMMAND weftforge_advance178_aicl_m11_tests)
  # one-hundred-seventy-ninth cut C group:
  # advance179 tests (M9 thirty-second-round
  # synthetic rotation124, M10 298 stages;
  # real GPU NOT_VERIFIED).
  add_executable(weftforge_advance179_m9m10_tests
    tests/test_m8_m11_advance179_m9m10.cpp)
  target_include_directories(weftforge_advance179_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance179_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance179_m9m10_tests)
  add_test(NAME weftforge_advance179_m9m10_tests
    COMMAND weftforge_advance179_m9m10_tests)
  add_executable(weftforge_advance179_aicl_m11_tests
    tests/test_m8_m11_advance179_aicl_m11.cpp)
  target_include_directories(weftforge_advance179_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance179_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance179_aicl_m11_tests)
  add_test(NAME weftforge_advance179_aicl_m11_tests
    COMMAND weftforge_advance179_aicl_m11_tests)
  # one-hundred-eightieth cut C group:
  # advance180 tests (M9 thirty-second-round
  # camera rotation125, M10 300 stages;
  # real GPU NOT_VERIFIED).
  add_executable(weftforge_advance180_m9m10_tests
    tests/test_m8_m11_advance180_m9m10.cpp)
  target_include_directories(weftforge_advance180_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance180_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance180_m9m10_tests)
  add_test(NAME weftforge_advance180_m9m10_tests
    COMMAND weftforge_advance180_m9m10_tests)
  add_executable(weftforge_advance180_aicl_m11_tests
    tests/test_m8_m11_advance180_aicl_m11.cpp)
  target_include_directories(weftforge_advance180_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance180_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance180_aicl_m11_tests)
  add_test(NAME weftforge_advance180_aicl_m11_tests
    COMMAND weftforge_advance180_aicl_m11_tests)
  # one-hundred-eighty-first cut C group:
  # advance181 tests (M9 thirty-second-round
  # beach rotation126, M10 302 stages;
  # real GPU NOT_VERIFIED).
  add_executable(weftforge_advance181_m9m10_tests
    tests/test_m8_m11_advance181_m9m10.cpp)
  target_include_directories(weftforge_advance181_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance181_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance181_m9m10_tests)
  add_test(NAME weftforge_advance181_m9m10_tests
    COMMAND weftforge_advance181_m9m10_tests)
  add_executable(weftforge_advance181_aicl_m11_tests
    tests/test_m8_m11_advance181_aicl_m11.cpp)
  target_include_directories(weftforge_advance181_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance181_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance181_aicl_m11_tests)
  add_test(NAME weftforge_advance181_aicl_m11_tests
    COMMAND weftforge_advance181_aicl_m11_tests)
  # one-hundred-eighty-second cut C group:
  # advance182 tests (M9 thirty-second-round
  # fresh rotation127, M10 304 stages;
  # real GPU NOT_VERIFIED).
  add_executable(weftforge_advance182_m9m10_tests
    tests/test_m8_m11_advance182_m9m10.cpp)
  target_include_directories(weftforge_advance182_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance182_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance182_m9m10_tests)
  add_test(NAME weftforge_advance182_m9m10_tests
    COMMAND weftforge_advance182_m9m10_tests)
  add_executable(weftforge_advance182_aicl_m11_tests
    tests/test_m8_m11_advance182_aicl_m11.cpp)
  target_include_directories(weftforge_advance182_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance182_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance182_aicl_m11_tests)
  add_test(NAME weftforge_advance182_aicl_m11_tests
    COMMAND weftforge_advance182_aicl_m11_tests)
  # one-hundred-eighty-third cut C group:
  # advance183 tests (M9 thirty-second-round
  # closure summary rotation124-127, no real
  # encode, M10 306 stages; real GPU
  # NOT_VERIFIED).
  add_executable(weftforge_advance183_m9m10_tests
    tests/test_m8_m11_advance183_m9m10.cpp)
  target_include_directories(weftforge_advance183_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance183_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance183_m9m10_tests)
  add_test(NAME weftforge_advance183_m9m10_tests
    COMMAND weftforge_advance183_m9m10_tests)
  add_executable(weftforge_advance183_aicl_m11_tests
    tests/test_m8_m11_advance183_aicl_m11.cpp)
  target_include_directories(weftforge_advance183_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance183_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance183_aicl_m11_tests)
  add_test(NAME weftforge_advance183_aicl_m11_tests
    COMMAND weftforge_advance183_aicl_m11_tests)
  # one-hundred-eighty-fourth cut C group:
  # advance184 tests (M9 thirty-third-round
  # synthetic rotation128 real ffmpeg, M10 308
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance184_m9m10_tests
    tests/test_m8_m11_advance184_m9m10.cpp)
  target_include_directories(weftforge_advance184_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance184_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance184_m9m10_tests)
  add_test(NAME weftforge_advance184_m9m10_tests
    COMMAND weftforge_advance184_m9m10_tests)
  add_executable(weftforge_advance184_aicl_m11_tests
    tests/test_m8_m11_advance184_aicl_m11.cpp)
  target_include_directories(weftforge_advance184_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance184_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance184_aicl_m11_tests)
  add_test(NAME weftforge_advance184_aicl_m11_tests
    COMMAND weftforge_advance184_aicl_m11_tests)
  # one-hundred-eighty-fifth cut C group:
  # advance185 tests (M9 thirty-third-round
  # camera rotation129 real ffmpeg, M10 310
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance185_m9m10_tests
    tests/test_m8_m11_advance185_m9m10.cpp)
  target_include_directories(weftforge_advance185_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance185_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance185_m9m10_tests)
  add_test(NAME weftforge_advance185_m9m10_tests
    COMMAND weftforge_advance185_m9m10_tests)
  add_executable(weftforge_advance185_aicl_m11_tests
    tests/test_m8_m11_advance185_aicl_m11.cpp)
  target_include_directories(weftforge_advance185_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance185_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance185_aicl_m11_tests)
  add_test(NAME weftforge_advance185_aicl_m11_tests
    COMMAND weftforge_advance185_aicl_m11_tests)
  # one-hundred-eighty-sixth cut C group:
  # advance186 tests (M9 thirty-third-round
  # beach rotation130 real ffmpeg, M10 312
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance186_m9m10_tests
    tests/test_m8_m11_advance186_m9m10.cpp)
  target_include_directories(weftforge_advance186_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance186_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance186_m9m10_tests)
  add_test(NAME weftforge_advance186_m9m10_tests
    COMMAND weftforge_advance186_m9m10_tests)
  add_executable(weftforge_advance186_aicl_m11_tests
    tests/test_m8_m11_advance186_aicl_m11.cpp)
  target_include_directories(weftforge_advance186_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance186_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance186_aicl_m11_tests)
  add_test(NAME weftforge_advance186_aicl_m11_tests
    COMMAND weftforge_advance186_aicl_m11_tests)
  # one-hundred-eighty-seventh cut C group:
  # advance187 tests (M9 thirty-third-round
  # fresh rotation131 real ffmpeg, M10 314
  # stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance187_m9m10_tests
    tests/test_m8_m11_advance187_m9m10.cpp)
  target_include_directories(weftforge_advance187_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance187_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance187_m9m10_tests)
  add_test(NAME weftforge_advance187_m9m10_tests
    COMMAND weftforge_advance187_m9m10_tests)
  add_executable(weftforge_advance187_aicl_m11_tests
    tests/test_m8_m11_advance187_aicl_m11.cpp)
  target_include_directories(weftforge_advance187_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance187_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance187_aicl_m11_tests)
  add_test(NAME weftforge_advance187_aicl_m11_tests
    COMMAND weftforge_advance187_aicl_m11_tests)
  # one-hundred-eighty-eighth cut C group:
  # advance188 tests (M9 thirty-third-round
  # closure summary rotation128-131 no real
  # encode, M10 316 stages; real GPU
  # NOT_VERIFIED).
  add_executable(weftforge_advance188_m9m10_tests
    tests/test_m8_m11_advance188_m9m10.cpp)
  target_include_directories(weftforge_advance188_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance188_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance188_m9m10_tests)
  add_test(NAME weftforge_advance188_m9m10_tests
    COMMAND weftforge_advance188_m9m10_tests)
  add_executable(weftforge_advance188_aicl_m11_tests
    tests/test_m8_m11_advance188_aicl_m11.cpp)
  target_include_directories(weftforge_advance188_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance188_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance188_aicl_m11_tests)
  add_test(NAME weftforge_advance188_aicl_m11_tests
    COMMAND weftforge_advance188_aicl_m11_tests)
  # one-hundred-eighty-ninth cut C group:
  # advance189 tests (M9 thirty-fourth-round
  # synthetic_static rotation132 real encode,
  # M10 318 stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance189_m9m10_tests
    tests/test_m8_m11_advance189_m9m10.cpp)
  target_include_directories(weftforge_advance189_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance189_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance189_m9m10_tests)
  add_test(NAME weftforge_advance189_m9m10_tests
    COMMAND weftforge_advance189_m9m10_tests)
  add_executable(weftforge_advance189_aicl_m11_tests
    tests/test_m8_m11_advance189_aicl_m11.cpp)
  target_include_directories(weftforge_advance189_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance189_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance189_aicl_m11_tests)
  add_test(NAME weftforge_advance189_aicl_m11_tests
    COMMAND weftforge_advance189_aicl_m11_tests)
  # one-hundred-ninetieth cut C group:
  # advance190 tests (M9 thirty-fourth-round
  # camera rotation133 real encode,
  # M10 320 stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance190_m9m10_tests
    tests/test_m8_m11_advance190_m9m10.cpp)
  target_include_directories(weftforge_advance190_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance190_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance190_m9m10_tests)
  add_test(NAME weftforge_advance190_m9m10_tests
    COMMAND weftforge_advance190_m9m10_tests)
  add_executable(weftforge_advance190_aicl_m11_tests
    tests/test_m8_m11_advance190_aicl_m11.cpp)
  target_include_directories(weftforge_advance190_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance190_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance190_aicl_m11_tests)
  add_test(NAME weftforge_advance190_aicl_m11_tests
    COMMAND weftforge_advance190_aicl_m11_tests)
  # one-hundred-ninety-first cut C group:
  # advance191 tests (M9 thirty-fourth-round
  # beach rotation134 real encode,
  # M10 322 stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance191_m9m10_tests
    tests/test_m8_m11_advance191_m9m10.cpp)
  target_include_directories(weftforge_advance191_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance191_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance191_m9m10_tests)
  add_test(NAME weftforge_advance191_m9m10_tests
    COMMAND weftforge_advance191_m9m10_tests)
  add_executable(weftforge_advance191_aicl_m11_tests
    tests/test_m8_m11_advance191_aicl_m11.cpp)
  target_include_directories(weftforge_advance191_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance191_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance191_aicl_m11_tests)
  add_test(NAME weftforge_advance191_aicl_m11_tests
    COMMAND weftforge_advance191_aicl_m11_tests)
  # one-hundred-ninety-second cut C group:
  # advance192 tests (M9 thirty-fourth-round
  # fresh rotation135 real encode,
  # M10 324 stages; real GPU NOT_VERIFIED).
  add_executable(weftforge_advance192_m9m10_tests
    tests/test_m8_m11_advance192_m9m10.cpp)
  target_include_directories(weftforge_advance192_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance192_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance192_m9m10_tests)
  add_test(NAME weftforge_advance192_m9m10_tests
    COMMAND weftforge_advance192_m9m10_tests)
  add_executable(weftforge_advance192_aicl_m11_tests
    tests/test_m8_m11_advance192_aicl_m11.cpp)
  target_include_directories(weftforge_advance192_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance192_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance192_aicl_m11_tests)
  add_test(NAME weftforge_advance192_aicl_m11_tests
    COMMAND weftforge_advance192_aicl_m11_tests)
  # one-hundred-ninety-third cut C group:
  # advance193 tests (M9 thirty-fourth-round
  # closure summary rotation132-135, no real
  # encode, M10 326 stages; real GPU
  # NOT_VERIFIED).
  add_executable(weftforge_advance193_m9m10_tests
    tests/test_m8_m11_advance193_m9m10.cpp)
  target_include_directories(weftforge_advance193_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance193_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance193_m9m10_tests)
  add_test(NAME weftforge_advance193_m9m10_tests
    COMMAND weftforge_advance193_m9m10_tests)
  add_executable(weftforge_advance193_aicl_m11_tests
    tests/test_m8_m11_advance193_aicl_m11.cpp)
  target_include_directories(weftforge_advance193_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance193_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance193_aicl_m11_tests)
  add_test(NAME weftforge_advance193_aicl_m11_tests
    COMMAND weftforge_advance193_aicl_m11_tests)
  # one-hundred-ninety-fourth cut C group:
  # advance194 tests (M9 thirty-fifth-round
  # synthetic_static rotation136 real ffmpeg
  # strict-VBV, M10 328 stages; real GPU
  # NOT_VERIFIED).
  add_executable(weftforge_advance194_m9m10_tests
    tests/test_m8_m11_advance194_m9m10.cpp)
  target_include_directories(weftforge_advance194_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance194_m9m10_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance194_m9m10_tests)
  add_test(NAME weftforge_advance194_m9m10_tests
    COMMAND weftforge_advance194_m9m10_tests)
  add_executable(weftforge_advance194_aicl_m11_tests
    tests/test_m8_m11_advance194_aicl_m11.cpp)
  target_include_directories(weftforge_advance194_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance194_aicl_m11_tests
    PRIVATE Threads::Threads)
  wf_apply_warnings(weftforge_advance194_aicl_m11_tests)
  add_test(NAME weftforge_advance194_aicl_m11_tests
    COMMAND weftforge_advance194_aicl_m11_tests)
  # one-hundred-ninety-fifth cut C group:
  # advance195 tests (M9 thirty-fifth-round
  # camera_motion rotation137 real ffmpeg
  # strict-VBV, M10 330 stages; real GPU
  # NOT_VERIFIED). Include chain depth crossed
  # the GCC default 200 at advance195 (observed
  # in the m9m10 TU), so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  add_executable(weftforge_advance195_m9m10_tests
    tests/test_m8_m11_advance195_m9m10.cpp)
  target_include_directories(weftforge_advance195_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance195_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance195_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance195_m9m10_tests)
  add_test(NAME weftforge_advance195_m9m10_tests
    COMMAND weftforge_advance195_m9m10_tests)
  add_executable(weftforge_advance195_aicl_m11_tests
    tests/test_m8_m11_advance195_aicl_m11.cpp)
  target_include_directories(weftforge_advance195_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance195_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance195_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance195_aicl_m11_tests)
  add_test(NAME weftforge_advance195_aicl_m11_tests
    COMMAND weftforge_advance195_aicl_m11_tests)
  # one-hundred-ninety-sixth cut C group:
  # advance196 tests (M9 thirty-fifth-round
  # beach_v17 rotation138 real ffmpeg
  # strict-VBV, M10 332 stages; real GPU
  # NOT_VERIFIED). Include chain depth crossed
  # the GCC default 200 at advance195 (observed
  # in the m9m10 TU), so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  add_executable(weftforge_advance196_m9m10_tests
    tests/test_m8_m11_advance196_m9m10.cpp)
  target_include_directories(weftforge_advance196_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance196_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance196_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance196_m9m10_tests)
  add_test(NAME weftforge_advance196_m9m10_tests
    COMMAND weftforge_advance196_m9m10_tests)
  add_executable(weftforge_advance196_aicl_m11_tests
    tests/test_m8_m11_advance196_aicl_m11.cpp)
  target_include_directories(weftforge_advance196_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance196_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance196_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance196_aicl_m11_tests)
  add_test(NAME weftforge_advance196_aicl_m11_tests
    COMMAND weftforge_advance196_aicl_m11_tests)
  # one-hundred-ninety-seventh cut C group:
  # advance197 tests (M9 thirty-fifth-round
  # camera_fresh_rerender rotation139 real ffmpeg
  # strict-VBV, M10 334 stages; real GPU
  # NOT_VERIFIED). Include chain depth crossed
  # the GCC default 200 at advance195 (observed
  # in the m9m10 TU), so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  add_executable(weftforge_advance197_m9m10_tests
    tests/test_m8_m11_advance197_m9m10.cpp)
  target_include_directories(weftforge_advance197_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance197_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance197_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance197_m9m10_tests)
  add_test(NAME weftforge_advance197_m9m10_tests
    COMMAND weftforge_advance197_m9m10_tests)
  add_executable(weftforge_advance197_aicl_m11_tests
    tests/test_m8_m11_advance197_aicl_m11.cpp)
  target_include_directories(weftforge_advance197_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance197_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance197_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance197_aicl_m11_tests)
  add_test(NAME weftforge_advance197_aicl_m11_tests
    COMMAND weftforge_advance197_aicl_m11_tests)
  # one-hundred-ninety-eighth cut C group:
  # advance198 tests (M9 thirty-fifth-round
  # closure summary rotation136-139 no real
  # encode, M10 336 stages; real GPU
  # NOT_VERIFIED). Include chain depth crossed
  # the GCC default 200 at advance195 (observed
  # in the m9m10 TU), so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  add_executable(weftforge_advance198_m9m10_tests
    tests/test_m8_m11_advance198_m9m10.cpp)
  target_include_directories(weftforge_advance198_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance198_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance198_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance198_m9m10_tests)
  add_test(NAME weftforge_advance198_m9m10_tests
    COMMAND weftforge_advance198_m9m10_tests)
  add_executable(weftforge_advance198_aicl_m11_tests
    tests/test_m8_m11_advance198_aicl_m11.cpp)
  target_include_directories(weftforge_advance198_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance198_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance198_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance198_aicl_m11_tests)
  add_test(NAME weftforge_advance198_aicl_m11_tests
    COMMAND weftforge_advance198_aicl_m11_tests)
  # one-hundred-ninety-ninth cut C group:
  # advance199 tests (M9 thirty-sixth-round
  # synthetic rotation140, M10 338 stages;
  # real GPU NOT_VERIFIED). Include chain depth
  # crossed the GCC default 200 at advance195
  # (observed in the m9m10 TU), so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  add_executable(weftforge_advance199_m9m10_tests
    tests/test_m8_m11_advance199_m9m10.cpp)
  target_include_directories(weftforge_advance199_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance199_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance199_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance199_m9m10_tests)
  add_test(NAME weftforge_advance199_m9m10_tests
    COMMAND weftforge_advance199_m9m10_tests)
  add_executable(weftforge_advance199_aicl_m11_tests
    tests/test_m8_m11_advance199_aicl_m11.cpp)
  target_include_directories(weftforge_advance199_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance199_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance199_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance199_aicl_m11_tests)
  add_test(NAME weftforge_advance199_aicl_m11_tests
    COMMAND weftforge_advance199_aicl_m11_tests)
  # two-hundredth cut C group:
  # advance200 tests (M9 thirty-sixth-round
  # camera rotation141, M10 340 stages;
  # real GPU NOT_VERIFIED). Include chain depth
  # crossed the GCC default 200 at advance195
  # (observed in the m9m10 TU), so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  add_executable(weftforge_advance200_m9m10_tests
    tests/test_m8_m11_advance200_m9m10.cpp)
  target_include_directories(weftforge_advance200_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance200_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance200_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance200_m9m10_tests)
  add_test(NAME weftforge_advance200_m9m10_tests
    COMMAND weftforge_advance200_m9m10_tests)
  add_executable(weftforge_advance200_aicl_m11_tests
    tests/test_m8_m11_advance200_aicl_m11.cpp)
  target_include_directories(weftforge_advance200_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance200_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance200_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance200_aicl_m11_tests)
  add_test(NAME weftforge_advance200_aicl_m11_tests
    COMMAND weftforge_advance200_aicl_m11_tests)
  # two-hundred-first cut A group:
  # advance201 tests (M9 thirty-sixth-round
  # beach rotation142, M10 342 stages;
  # real GPU NOT_VERIFIED). Include chain depth
  # crossed the GCC default 200 at advance195
  # (observed in the m9m10 TU), so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  add_executable(weftforge_advance201_m9m10_tests
    tests/test_m8_m11_advance201_m9m10.cpp)
  target_include_directories(weftforge_advance201_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance201_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance201_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance201_m9m10_tests)
  add_test(NAME weftforge_advance201_m9m10_tests
    COMMAND weftforge_advance201_m9m10_tests)
  add_executable(weftforge_advance201_aicl_m11_tests
    tests/test_m8_m11_advance201_aicl_m11.cpp)
  target_include_directories(weftforge_advance201_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance201_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance201_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance201_aicl_m11_tests)
  add_test(NAME weftforge_advance201_aicl_m11_tests
    COMMAND weftforge_advance201_aicl_m11_tests)
  # two-hundred-second cut A group:
  # advance202 tests (M9 thirty-sixth-round
  # fresh rotation143, M10 344 stages;
  # real GPU NOT_VERIFIED). Include chain depth
  # crossed the GCC default 200 at advance195
  # (observed in the m9m10 TU), so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  add_executable(weftforge_advance202_m9m10_tests
    tests/test_m8_m11_advance202_m9m10.cpp)
  target_include_directories(weftforge_advance202_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance202_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance202_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance202_m9m10_tests)
  add_test(NAME weftforge_advance202_m9m10_tests
    COMMAND weftforge_advance202_m9m10_tests)
  add_executable(weftforge_advance202_aicl_m11_tests
    tests/test_m8_m11_advance202_aicl_m11.cpp)
  target_include_directories(weftforge_advance202_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance202_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance202_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance202_aicl_m11_tests)
  add_test(NAME weftforge_advance202_aicl_m11_tests
    COMMAND weftforge_advance202_aicl_m11_tests)
  # two-hundred-third cut A group:
  # advance203 tests (M9 thirty-sixth-round
  # closure summary rotation140-143
  # real_encode=false, M10 346 stages;
  # real GPU NOT_VERIFIED). Include chain depth
  # crossed the GCC default 200 at advance195
  # (observed in the m9m10 TU), so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  add_executable(weftforge_advance203_m9m10_tests
    tests/test_m8_m11_advance203_m9m10.cpp)
  target_include_directories(weftforge_advance203_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance203_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance203_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance203_m9m10_tests)
  add_test(NAME weftforge_advance203_m9m10_tests
    COMMAND weftforge_advance203_m9m10_tests)
  add_executable(weftforge_advance203_aicl_m11_tests
    tests/test_m8_m11_advance203_aicl_m11.cpp)
  target_include_directories(weftforge_advance203_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance203_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance203_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance203_aicl_m11_tests)
  add_test(NAME weftforge_advance203_aicl_m11_tests
    COMMAND weftforge_advance203_aicl_m11_tests)
  # advance204 tests (M9 thirty-seventh-round
  # synthetic_static rotation144 real ffmpeg
  # strict-VBV, M10 348 stages; real GPU
  # NOT_VERIFIED). Include chain depth crossed
  # the GCC default 200 at advance195 (observed
  # in the m9m10 TU), so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  add_executable(weftforge_advance204_m9m10_tests
    tests/test_m8_m11_advance204_m9m10.cpp)
  target_include_directories(weftforge_advance204_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance204_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance204_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance204_m9m10_tests)
  add_test(NAME weftforge_advance204_m9m10_tests
    COMMAND weftforge_advance204_m9m10_tests)
  add_executable(weftforge_advance204_aicl_m11_tests
    tests/test_m8_m11_advance204_aicl_m11.cpp)
  target_include_directories(weftforge_advance204_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance204_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance204_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance204_aicl_m11_tests)
  add_test(NAME weftforge_advance204_aicl_m11_tests
    COMMAND weftforge_advance204_aicl_m11_tests)
  # advance205 tests (M9 thirty-seventh-round
  # camera_motion rotation145 real ffmpeg
  # strict-VBV, M10 350 stages; real GPU
  # NOT_VERIFIED). Include chain depth crossed
  # the GCC default 200 at advance195 (observed
  # in the m9m10 TU), so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  add_executable(weftforge_advance205_m9m10_tests
    tests/test_m8_m11_advance205_m9m10.cpp)
  target_include_directories(weftforge_advance205_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance205_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance205_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance205_m9m10_tests)
  add_test(NAME weftforge_advance205_m9m10_tests
    COMMAND weftforge_advance205_m9m10_tests)
  add_executable(weftforge_advance205_aicl_m11_tests
    tests/test_m8_m11_advance205_aicl_m11.cpp)
  target_include_directories(weftforge_advance205_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance205_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance205_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance205_aicl_m11_tests)
  add_test(NAME weftforge_advance205_aicl_m11_tests
    COMMAND weftforge_advance205_aicl_m11_tests)
  # advance206 tests (M9 thirty-seventh-round
  # beach_v17 rotation146 real ffmpeg
  # strict-VBV, M10 352 stages; real GPU
  # NOT_VERIFIED). Include chain depth crossed
  # the GCC default 200 at advance195 (observed
  # in the m9m10 TU), so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  add_executable(weftforge_advance206_m9m10_tests
    tests/test_m8_m11_advance206_m9m10.cpp)
  target_include_directories(weftforge_advance206_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance206_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance206_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance206_m9m10_tests)
  add_test(NAME weftforge_advance206_m9m10_tests
    COMMAND weftforge_advance206_m9m10_tests)
  add_executable(weftforge_advance206_aicl_m11_tests
    tests/test_m8_m11_advance206_aicl_m11.cpp)
  target_include_directories(weftforge_advance206_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance206_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance206_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance206_aicl_m11_tests)
  add_test(NAME weftforge_advance206_aicl_m11_tests
    COMMAND weftforge_advance206_aicl_m11_tests)
  # advance207 tests (M9 thirty-seventh-round
  # camera_fresh_rerender rotation147 real ffmpeg
  # strict-VBV, M10 354 stages; real GPU
  # NOT_VERIFIED). Include chain depth crossed
  # the GCC default 200 at advance195 (observed
  # in the m9m10 TU), so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  add_executable(weftforge_advance207_m9m10_tests
    tests/test_m8_m11_advance207_m9m10.cpp)
  target_include_directories(weftforge_advance207_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance207_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance207_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance207_m9m10_tests)
  add_test(NAME weftforge_advance207_m9m10_tests
    COMMAND weftforge_advance207_m9m10_tests)
  add_executable(weftforge_advance207_aicl_m11_tests
    tests/test_m8_m11_advance207_aicl_m11.cpp)
  target_include_directories(weftforge_advance207_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance207_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance207_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance207_aicl_m11_tests)
  add_test(NAME weftforge_advance207_aicl_m11_tests
    COMMAND weftforge_advance207_aicl_m11_tests)
  # advance208 tests (M9 thirty-seventh-round
  # closure summary rotation144-147 no real
  # encode real_encode=false, M10 356 stages;
  # real GPU NOT_VERIFIED). Include chain depth
  # crossed the GCC default 200 at advance195
  # (observed in the m9m10 TU), so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  add_executable(weftforge_advance208_m9m10_tests
    tests/test_m8_m11_advance208_m9m10.cpp)
  target_include_directories(weftforge_advance208_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance208_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance208_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance208_m9m10_tests)
  add_test(NAME weftforge_advance208_m9m10_tests
    COMMAND weftforge_advance208_m9m10_tests)
  add_executable(weftforge_advance208_aicl_m11_tests
    tests/test_m8_m11_advance208_aicl_m11.cpp)
  target_include_directories(weftforge_advance208_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance208_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance208_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance208_aicl_m11_tests)
  add_test(NAME weftforge_advance208_aicl_m11_tests
    COMMAND weftforge_advance208_aicl_m11_tests)
  # advance209 tests (M9 thirty-eighth-round
  # synthetic_static rotation148 real ffmpeg
  # strict-VBV, M10 358 stages; real GPU
  # NOT_VERIFIED). Include chain depth crossed
  # the GCC default 200 at advance195 (observed
  # in the m9m10 TU), so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  add_executable(weftforge_advance209_m9m10_tests
    tests/test_m8_m11_advance209_m9m10.cpp)
  target_include_directories(weftforge_advance209_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance209_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance209_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance209_m9m10_tests)
  add_test(NAME weftforge_advance209_m9m10_tests
    COMMAND weftforge_advance209_m9m10_tests)
  add_executable(weftforge_advance209_aicl_m11_tests
    tests/test_m8_m11_advance209_aicl_m11.cpp)
  target_include_directories(weftforge_advance209_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance209_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance209_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance209_aicl_m11_tests)
  add_test(NAME weftforge_advance209_aicl_m11_tests
    COMMAND weftforge_advance209_aicl_m11_tests)
  # advance210 tests (M9 thirty-eighth-round
  # camera_motion rotation149 real ffmpeg
  # strict-VBV, M10 360 stages; real GPU
  # NOT_VERIFIED). Include chain depth crossed
  # the GCC default 200 at advance195 (observed
  # in the m9m10 TU), so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  add_executable(weftforge_advance210_m9m10_tests
    tests/test_m8_m11_advance210_m9m10.cpp)
  target_include_directories(weftforge_advance210_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance210_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance210_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance210_m9m10_tests)
  add_test(NAME weftforge_advance210_m9m10_tests
    COMMAND weftforge_advance210_m9m10_tests)
  add_executable(weftforge_advance210_aicl_m11_tests
    tests/test_m8_m11_advance210_aicl_m11.cpp)
  target_include_directories(weftforge_advance210_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance210_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance210_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance210_aicl_m11_tests)
  add_test(NAME weftforge_advance210_aicl_m11_tests
    COMMAND weftforge_advance210_aicl_m11_tests)
  # advance211 tests (M9 thirty-eighth-round
  # beach_v17 rotation150 real ffmpeg
  # strict-VBV, M10 362 stages; real GPU
  # NOT_VERIFIED). Include chain depth crossed
  # the GCC default 200 at advance195 (observed
  # in the m9m10 TU), so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  add_executable(weftforge_advance211_m9m10_tests
    tests/test_m8_m11_advance211_m9m10.cpp)
  target_include_directories(weftforge_advance211_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance211_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance211_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance211_m9m10_tests)
  add_test(NAME weftforge_advance211_m9m10_tests
    COMMAND weftforge_advance211_m9m10_tests)
  add_executable(weftforge_advance211_aicl_m11_tests
    tests/test_m8_m11_advance211_aicl_m11.cpp)
  target_include_directories(weftforge_advance211_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance211_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance211_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance211_aicl_m11_tests)
  add_test(NAME weftforge_advance211_aicl_m11_tests
    COMMAND weftforge_advance211_aicl_m11_tests)
  # advance212 tests (M9 thirty-eighth-round
  # camera_fresh_rerender rotation151 real ffmpeg
  # strict-VBV, M10 364 stages; real GPU
  # NOT_VERIFIED). Include chain depth crossed
  # the GCC default 200 at advance195 (observed
  # in the m9m10 TU), so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  add_executable(weftforge_advance212_m9m10_tests
    tests/test_m8_m11_advance212_m9m10.cpp)
  target_include_directories(weftforge_advance212_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance212_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance212_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance212_m9m10_tests)
  add_test(NAME weftforge_advance212_m9m10_tests
    COMMAND weftforge_advance212_m9m10_tests)
  add_executable(weftforge_advance212_aicl_m11_tests
    tests/test_m8_m11_advance212_aicl_m11.cpp)
  target_include_directories(weftforge_advance212_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance212_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance212_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance212_aicl_m11_tests)
  add_test(NAME weftforge_advance212_aicl_m11_tests
    COMMAND weftforge_advance212_aicl_m11_tests)
  # advance213 tests (M9 thirty-eighth-round
  # closure summary rotation148-151 no real
  # encode real_encode=false, M10 366 stages;
  # real GPU NOT_VERIFIED). Include chain depth
  # crossed the GCC default 200 at advance195
  # (observed in the m9m10 TU), so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  add_executable(weftforge_advance213_m9m10_tests
    tests/test_m8_m11_advance213_m9m10.cpp)
  target_include_directories(weftforge_advance213_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance213_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance213_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance213_m9m10_tests)
  add_test(NAME weftforge_advance213_m9m10_tests
    COMMAND weftforge_advance213_m9m10_tests)
  add_executable(weftforge_advance213_aicl_m11_tests
    tests/test_m8_m11_advance213_aicl_m11.cpp)
  target_include_directories(weftforge_advance213_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance213_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance213_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance213_aicl_m11_tests)
  add_test(NAME weftforge_advance213_aicl_m11_tests
    COMMAND weftforge_advance213_aicl_m11_tests)
  # advance214 tests (M9 thirty-ninth-round
  # synthetic_static rotation152 real ffmpeg
  # strict-VBV default_2m, M10 368 stages;
  # real GPU NOT_VERIFIED). Include chain depth
  # crossed the GCC default 200 at advance195
  # (observed in the m9m10 TU), so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # The m9m10 suite runs on a 512MB-stack worker
  # thread (fixture nesting; Windows branch
  # included, NOT_VERIFIED on Windows).
  add_executable(weftforge_advance214_m9m10_tests
    tests/test_m8_m11_advance214_m9m10.cpp)
  target_include_directories(weftforge_advance214_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance214_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance214_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance214_m9m10_tests)
  add_test(NAME weftforge_advance214_m9m10_tests
    COMMAND weftforge_advance214_m9m10_tests)
  add_executable(weftforge_advance214_aicl_m11_tests
    tests/test_m8_m11_advance214_aicl_m11.cpp)
  target_include_directories(weftforge_advance214_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance214_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance214_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance214_aicl_m11_tests)
  add_test(NAME weftforge_advance214_aicl_m11_tests
    COMMAND weftforge_advance214_aicl_m11_tests)
  # advance215 tests (M9 thirty-ninth-round
  # camera_motion rotation153 real ffmpeg
  # strict-VBV default_2m, M10 370 stages;
  # real GPU NOT_VERIFIED). Include chain depth
  # crossed the GCC default 200 at advance195
  # (observed in the m9m10 TU), so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # The m9m10 suite runs on a 512MB-stack worker
  # thread (fixture nesting; Windows branch
  # included, NOT_VERIFIED on Windows).
  add_executable(weftforge_advance215_m9m10_tests
    tests/test_m8_m11_advance215_m9m10.cpp)
  target_include_directories(weftforge_advance215_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance215_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance215_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance215_m9m10_tests)
  add_test(NAME weftforge_advance215_m9m10_tests
    COMMAND weftforge_advance215_m9m10_tests)
  add_executable(weftforge_advance215_aicl_m11_tests
    tests/test_m8_m11_advance215_aicl_m11.cpp)
  target_include_directories(weftforge_advance215_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance215_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance215_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance215_aicl_m11_tests)
  add_test(NAME weftforge_advance215_aicl_m11_tests
    COMMAND weftforge_advance215_aicl_m11_tests)
  # advance216 tests (M9 thirty-ninth-round
  # beach_v17 rotation154 real ffmpeg
  # strict-VBV default_2m, M10 372 stages;
  # real GPU NOT_VERIFIED). Include chain depth
  # crossed the GCC default 200 at advance195
  # (observed in the m9m10 TU), so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # The m9m10 suite runs on a 512MB-stack worker
  # thread (fixture nesting; Windows branch
  # included, NOT_VERIFIED on Windows).
  add_executable(weftforge_advance216_m9m10_tests
    tests/test_m8_m11_advance216_m9m10.cpp)
  target_include_directories(weftforge_advance216_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance216_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance216_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance216_m9m10_tests)
  add_test(NAME weftforge_advance216_m9m10_tests
    COMMAND weftforge_advance216_m9m10_tests)
  add_executable(weftforge_advance216_aicl_m11_tests
    tests/test_m8_m11_advance216_aicl_m11.cpp)
  target_include_directories(weftforge_advance216_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance216_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance216_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance216_aicl_m11_tests)
  add_test(NAME weftforge_advance216_aicl_m11_tests
    COMMAND weftforge_advance216_aicl_m11_tests)
  # advance217 tests (M9 thirty-ninth-round
  # camera_fresh_rerender rotation155 real ffmpeg
  # strict-VBV default_2m, M10 374 stages;
  # real GPU NOT_VERIFIED). Include chain depth
  # crossed the GCC default 200 at advance195
  # (observed in the m9m10 TU), so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # The m9m10 suite runs on a 512MB-stack worker
  # thread (fixture nesting; Windows branch
  # included, NOT_VERIFIED on Windows).
  add_executable(weftforge_advance217_m9m10_tests
    tests/test_m8_m11_advance217_m9m10.cpp)
  target_include_directories(weftforge_advance217_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance217_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance217_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance217_m9m10_tests)
  add_test(NAME weftforge_advance217_m9m10_tests
    COMMAND weftforge_advance217_m9m10_tests)
  add_executable(weftforge_advance217_aicl_m11_tests
    tests/test_m8_m11_advance217_aicl_m11.cpp)
  target_include_directories(weftforge_advance217_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance217_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance217_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance217_aicl_m11_tests)
  add_test(NAME weftforge_advance217_aicl_m11_tests
    COMMAND weftforge_advance217_aicl_m11_tests)
  # advance218 tests (M9 thirty-ninth-round
  # closure summary rotation152..155, no real
  # encode real_encode=false, M10 376 stages;
  # real GPU NOT_VERIFIED). Include chain depth
  # crossed the GCC default 200 at advance195
  # (observed in the m9m10 TU), so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # The m9m10 suite runs on a 512MB-stack worker
  # thread (fixture nesting; Windows branch
  # included, NOT_VERIFIED on Windows).
  add_executable(weftforge_advance218_m9m10_tests
    tests/test_m8_m11_advance218_m9m10.cpp)
  target_include_directories(weftforge_advance218_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance218_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance218_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance218_m9m10_tests)
  add_test(NAME weftforge_advance218_m9m10_tests
    COMMAND weftforge_advance218_m9m10_tests)
  add_executable(weftforge_advance218_aicl_m11_tests
    tests/test_m8_m11_advance218_aicl_m11.cpp)
  target_include_directories(weftforge_advance218_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance218_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance218_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance218_aicl_m11_tests)
  add_test(NAME weftforge_advance218_aicl_m11_tests
    COMMAND weftforge_advance218_aicl_m11_tests)
  # advance219 tests (M9 fortieth-round
  # synthetic_static rotation156, real ffmpeg
  # strict-VBV window<=cap PSNR held, M10 378
  # stages; real GPU NOT_VERIFIED). Include chain depth
  # crossed GCC default 200 at advance195, so
  # GNU/Clang get -fmax-include-depth=400 on
  # these targets. The m9m10 suite runs on a
  # 512MB-stack worker thread (fixture nesting;
  # Windows branch included, NOT_VERIFIED on
  # Windows).
  add_executable(weftforge_advance219_m9m10_tests
    tests/test_m8_m11_advance219_m9m10.cpp)
  target_include_directories(weftforge_advance219_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance219_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance219_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance219_m9m10_tests)
  add_test(NAME weftforge_advance219_m9m10_tests
    COMMAND weftforge_advance219_m9m10_tests)
  add_executable(weftforge_advance219_aicl_m11_tests
    tests/test_m8_m11_advance219_aicl_m11.cpp)
  target_include_directories(weftforge_advance219_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance219_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance219_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance219_aicl_m11_tests)
  add_test(NAME weftforge_advance219_aicl_m11_tests
    COMMAND weftforge_advance219_aicl_m11_tests)
  # advance220 tests (M9 fortieth-round
  # camera_motion rotation157, real ffmpeg
  # strict-VBV window<=cap PSNR held, dry camera
  # guarantees=false bound-checked only, M10 380
  # stages; real GPU NOT_VERIFIED). Include chain depth
  # crossed GCC default 200 at advance195, so
  # GNU/Clang get -fmax-include-depth=400 on
  # these targets. The m9m10 suite runs on a
  # 512MB-stack worker thread (fixture nesting;
  # Windows branch included, NOT_VERIFIED on
  # Windows).
  add_executable(weftforge_advance220_m9m10_tests
    tests/test_m8_m11_advance220_m9m10.cpp)
  target_include_directories(weftforge_advance220_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance220_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance220_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance220_m9m10_tests)
  add_test(NAME weftforge_advance220_m9m10_tests
    COMMAND weftforge_advance220_m9m10_tests)
  add_executable(weftforge_advance220_aicl_m11_tests
    tests/test_m8_m11_advance220_aicl_m11.cpp)
  target_include_directories(weftforge_advance220_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance220_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance220_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance220_aicl_m11_tests)
  add_test(NAME weftforge_advance220_aicl_m11_tests
    COMMAND weftforge_advance220_aicl_m11_tests)
  # advance221 tests (M9 fortieth-round
  # beach_v17 rotation158, real ffmpeg
  # strict-VBV window<=cap PSNR held, dry beach
  # guarantees=true dual-checked, dry false
  # classes bound-checked only, M10 382
  # stages; real GPU NOT_VERIFIED). Include chain depth
  # crossed GCC default 200 at advance195, so
  # GNU/Clang get -fmax-include-depth=400 on
  # these targets. The m9m10 suite runs on a
  # 512MB-stack worker thread (fixture nesting;
  # Windows branch included, NOT_VERIFIED on
  # Windows).
  add_executable(weftforge_advance221_m9m10_tests
    tests/test_m8_m11_advance221_m9m10.cpp)
  target_include_directories(weftforge_advance221_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance221_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance221_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance221_m9m10_tests)
  add_test(NAME weftforge_advance221_m9m10_tests
    COMMAND weftforge_advance221_m9m10_tests)
  add_executable(weftforge_advance221_aicl_m11_tests
    tests/test_m8_m11_advance221_aicl_m11.cpp)
  target_include_directories(weftforge_advance221_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance221_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance221_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance221_aicl_m11_tests)
  add_test(NAME weftforge_advance221_aicl_m11_tests
    COMMAND weftforge_advance221_aicl_m11_tests)
  # advance222 tests (M9 fortieth-round
  # camera_fresh_rerender rotation159, real ffmpeg
  # strict-VBV window<=cap PSNR held, guarantees
  # bound-checked only dry fresh false disclosed
  # never upgraded, M10 384 stages; real GPU
  # NOT_VERIFIED). Include chain depth crossed
  # GCC default 200 at advance195, so GNU/Clang
  # get -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance222_m9m10_tests
    tests/test_m8_m11_advance222_m9m10.cpp)
  target_include_directories(weftforge_advance222_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance222_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance222_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance222_m9m10_tests)
  add_test(NAME weftforge_advance222_m9m10_tests
    COMMAND weftforge_advance222_m9m10_tests)
  add_executable(weftforge_advance222_aicl_m11_tests
    tests/test_m8_m11_advance222_aicl_m11.cpp)
  target_include_directories(weftforge_advance222_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance222_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance222_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance222_aicl_m11_tests)
  add_test(NAME weftforge_advance222_aicl_m11_tests
    COMMAND weftforge_advance222_aicl_m11_tests)
  # advance223 tests (M9 fortieth-round closure
  # summary rotation156-159, NO real encode
  # real_encode=false forced, held 4/4 guarantees
  # true 4 dual 2 bound 2 dry false disclosed
  # never upgraded, max window 2067320 min PSNR
  # 36.34, M10 386 stages; real GPU
  # NOT_VERIFIED). Include chain depth crossed
  # GCC default 200 at advance195, so GNU/Clang
  # get -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance223_m9m10_tests
    tests/test_m8_m11_advance223_m9m10.cpp)
  target_include_directories(weftforge_advance223_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance223_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance223_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance223_m9m10_tests)
  add_test(NAME weftforge_advance223_m9m10_tests
    COMMAND weftforge_advance223_m9m10_tests)
  add_executable(weftforge_advance223_aicl_m11_tests
    tests/test_m8_m11_advance223_aicl_m11.cpp)
  target_include_directories(weftforge_advance223_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance223_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance223_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance223_aicl_m11_tests)
  add_test(NAME weftforge_advance223_aicl_m11_tests
    COMMAND weftforge_advance223_aicl_m11_tests)
  # advance224 tests (M9 forty-first-round
  # synthetic_static rotation160 real ffmpeg
  # strict-VBV default_2m window 1878856<=cap
  # 3000000 PSNR 36.83 held guarantees=true
  # dual-checked bound==cap, dry false classes
  # bound-checked only disclosed never upgraded,
  # M10 388 stages; real GPU NOT_VERIFIED).
  # Include chain depth crossed GCC default 200
  # at advance195, so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance224_m9m10_tests
    tests/test_m8_m11_advance224_m9m10.cpp)
  target_include_directories(weftforge_advance224_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance224_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance224_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance224_m9m10_tests)
  add_test(NAME weftforge_advance224_m9m10_tests
    COMMAND weftforge_advance224_m9m10_tests)
  add_executable(weftforge_advance224_aicl_m11_tests
    tests/test_m8_m11_advance224_aicl_m11.cpp)
  target_include_directories(weftforge_advance224_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance224_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance224_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance224_aicl_m11_tests)
  add_test(NAME weftforge_advance224_aicl_m11_tests
    COMMAND weftforge_advance224_aicl_m11_tests)
  # advance225 tests (M9 forty-first-round
  # camera_motion rotation161 real ffmpeg
  # strict-VBV default_2m window 1420824<=cap
  # 3000000 PSNR 52.83 held guarantees=true
  # bound-checked only, dry camera_motion
  # guarantees=false disclosed never upgraded
  # never dual-checked, synthetic derived
  # pan-crop disclosed, M10 390 stages; real
  # GPU NOT_VERIFIED).
  # Include chain depth crossed GCC default 200
  # at advance195, so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance225_m9m10_tests
    tests/test_m8_m11_advance225_m9m10.cpp)
  target_include_directories(weftforge_advance225_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance225_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance225_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance225_m9m10_tests)
  add_test(NAME weftforge_advance225_m9m10_tests
    COMMAND weftforge_advance225_m9m10_tests)
  add_executable(weftforge_advance225_aicl_m11_tests
    tests/test_m8_m11_advance225_aicl_m11.cpp)
  target_include_directories(weftforge_advance225_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance225_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance225_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance225_aicl_m11_tests)
  add_test(NAME weftforge_advance225_aicl_m11_tests
    COMMAND weftforge_advance225_aicl_m11_tests)
  # advance226 tests (M9 forty-first-round
  # beach_v17 rotation162 real ffmpeg
  # strict-VBV default_2m window 1372184<=cap
  # 3000000 PSNR 52.86 held guarantees=true
  # dual-checked bound+dry summary, dry beach_v17
  # guarantees=true disclosed, dry false classes
  # never upgraded never dual-checked, synthetic
  # derived pan-crop disclosed, M10 392 stages;
  # real GPU NOT_VERIFIED).
  # Include chain depth crossed GCC default 200
  # at advance195, so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance226_m9m10_tests
    tests/test_m8_m11_advance226_m9m10.cpp)
  target_include_directories(weftforge_advance226_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance226_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance226_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance226_m9m10_tests)
  add_test(NAME weftforge_advance226_m9m10_tests
    COMMAND weftforge_advance226_m9m10_tests)
  add_executable(weftforge_advance226_aicl_m11_tests
    tests/test_m8_m11_advance226_aicl_m11.cpp)
  target_include_directories(weftforge_advance226_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance226_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance226_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance226_aicl_m11_tests)
  add_test(NAME weftforge_advance226_aicl_m11_tests
    COMMAND weftforge_advance226_aicl_m11_tests)
  # advance227 tests (M9 forty-first-round
  # camera_fresh_rerender rotation163 real ffmpeg
  # strict-VBV default_2m window 1863240<=cap
  # 3000000 PSNR 32.36 held guarantees=true
  # bound-checked only, dry fresh guarantees=false
  # disclosed never upgraded never dual-checked,
  # synthetic CPU fresh per-frame re-render
  # disclosed, M10 394 stages;
  # real GPU NOT_VERIFIED).
  # Include chain depth crossed GCC default 200
  # at advance195, so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance227_m9m10_tests
    tests/test_m8_m11_advance227_m9m10.cpp)
  target_include_directories(weftforge_advance227_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance227_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance227_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance227_m9m10_tests)
  add_test(NAME weftforge_advance227_m9m10_tests
    COMMAND weftforge_advance227_m9m10_tests)
  add_executable(weftforge_advance227_aicl_m11_tests
    tests/test_m8_m11_advance227_aicl_m11.cpp)
  target_include_directories(weftforge_advance227_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance227_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance227_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance227_aicl_m11_tests)
  add_test(NAME weftforge_advance227_aicl_m11_tests
    COMMAND weftforge_advance227_aicl_m11_tests)
  # advance228 tests (M9 forty-first-round closure
  # summary rotation160-163, no real encode this
  # cut real_encode=false forced, held 4/4
  # guarantees true 4 dual 2 bound 2 dry false 2
  # disclosed never upgraded, max window 1878856
  # <=cap 3000000 min PSNR 32.36, legacy red
  # 3031632 retained, hardware encode
  # NOT_VERIFIED, M10 396 stages mismatched=3;
  # real GPU NOT_VERIFIED).
  # Include chain depth crossed GCC default 200
  # at advance195, so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance228_m9m10_tests
    tests/test_m8_m11_advance228_m9m10.cpp)
  target_include_directories(weftforge_advance228_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance228_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance228_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance228_m9m10_tests)
  add_test(NAME weftforge_advance228_m9m10_tests
    COMMAND weftforge_advance228_m9m10_tests)
  add_executable(weftforge_advance228_aicl_m11_tests
    tests/test_m8_m11_advance228_aicl_m11.cpp)
  target_include_directories(weftforge_advance228_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance228_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance228_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance228_aicl_m11_tests)
  add_test(NAME weftforge_advance228_aicl_m11_tests
    COMMAND weftforge_advance228_aicl_m11_tests)
  # advance229 tests (M9 forty-second-round
  # synthetic_static rotation164 real ffmpeg
  # strict-VBV default_2m window 1868592
  # <=cap 3000000 PSNR 36.83 held=true
  # guarantees=true dual-checked bound==cap,
  # dry guarantees=false classes bound-checked
  # only disclosed never upgraded, synthetic
  # derived frames disclosed not capture,
  # legacy red 3031632 retained, hardware
  # encode NOT_VERIFIED, M10 398 stages
  # mismatched=3; real GPU NOT_VERIFIED).
  # Include chain depth crossed GCC default 200
  # at advance195, so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance229_m9m10_tests
    tests/test_m8_m11_advance229_m9m10.cpp)
  target_include_directories(weftforge_advance229_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance229_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance229_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance229_m9m10_tests)
  add_test(NAME weftforge_advance229_m9m10_tests
    COMMAND weftforge_advance229_m9m10_tests)
  add_executable(weftforge_advance229_aicl_m11_tests
    tests/test_m8_m11_advance229_aicl_m11.cpp)
  target_include_directories(weftforge_advance229_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance229_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance229_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance229_aicl_m11_tests)
  add_test(NAME weftforge_advance229_aicl_m11_tests
    COMMAND weftforge_advance229_aicl_m11_tests)
  # advance230 tests (M9 forty-second-round
  # camera_motion rotation165 real ffmpeg
  # strict-VBV default_2m window 1432880
  # <=cap 3000000 PSNR 52.74 held=true
  # guarantees=true bound-checked bound==cap,
  # dry camera guarantees=false disclosed
  # bound-checked only never upgraded,
  # synthetic derived pan-crop frames
  # disclosed not capture not fresh, legacy
  # red 3031632 retained, hardware encode
  # NOT_VERIFIED, M10 400 stages
  # mismatched=3; real GPU NOT_VERIFIED).
  # Include chain depth crossed GCC default 200
  # at advance195, so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance230_m9m10_tests
    tests/test_m8_m11_advance230_m9m10.cpp)
  target_include_directories(weftforge_advance230_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance230_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance230_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance230_m9m10_tests)
  add_test(NAME weftforge_advance230_m9m10_tests
    COMMAND weftforge_advance230_m9m10_tests)
  add_executable(weftforge_advance230_aicl_m11_tests
    tests/test_m8_m11_advance230_aicl_m11.cpp)
  target_include_directories(weftforge_advance230_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance230_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance230_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance230_aicl_m11_tests)
  add_test(NAME weftforge_advance230_aicl_m11_tests
    COMMAND weftforge_advance230_aicl_m11_tests)
  # advance231 tests (M9 forty-second-round
  # beach_v17 rotation166 real ffmpeg
  # strict-VBV default_2m window 1401896
  # <=cap 3000000 PSNR 52.76 held=true
  # guarantees=true dual-checked bound==cap
  # + dry beach guarantees=true disclosed,
  # dry guarantees=false classes never upgraded,
  # synthetic derived pan-crop frames
  # disclosed not capture not fresh, legacy
  # red 3031632 retained, hardware encode
  # NOT_VERIFIED, M10 402 stages
  # mismatched=3; real GPU NOT_VERIFIED).
  # Include chain depth crossed GCC default 200
  # at advance195, so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance231_m9m10_tests
    tests/test_m8_m11_advance231_m9m10.cpp)
  target_include_directories(weftforge_advance231_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance231_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance231_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance231_m9m10_tests)
  add_test(NAME weftforge_advance231_m9m10_tests
    COMMAND weftforge_advance231_m9m10_tests)
  add_executable(weftforge_advance231_aicl_m11_tests
    tests/test_m8_m11_advance231_aicl_m11.cpp)
  target_include_directories(weftforge_advance231_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance231_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance231_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance231_aicl_m11_tests)
  add_test(NAME weftforge_advance231_aicl_m11_tests
    COMMAND weftforge_advance231_aicl_m11_tests)
  # advance232 tests (M9 forty-second-round
  # camera_fresh_rerender rotation167 real ffmpeg
  # strict-VBV default_2m window 1943448
  # <=cap 3000000 PSNR 33.89 held=true
  # guarantees=true bound-checked bound==cap,
  # dry fresh guarantees=false disclosed never
  # upgraded never dual-checked, synthetic CPU
  # fresh per-frame re-render frames disclosed
  # not capture, legacy red 3031632 retained,
  # hardware encode NOT_VERIFIED, M10 404 stages
  # mismatched=3; real GPU NOT_VERIFIED).
  # Include chain depth crossed GCC default 200
  # at advance195, so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance232_m9m10_tests
    tests/test_m8_m11_advance232_m9m10.cpp)
  target_include_directories(weftforge_advance232_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance232_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance232_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance232_m9m10_tests)
  add_test(NAME weftforge_advance232_m9m10_tests
    COMMAND weftforge_advance232_m9m10_tests)
  add_executable(weftforge_advance232_aicl_m11_tests
    tests/test_m8_m11_advance232_aicl_m11.cpp)
  target_include_directories(weftforge_advance232_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance232_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance232_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance232_aicl_m11_tests)
  add_test(NAME weftforge_advance232_aicl_m11_tests
    COMMAND weftforge_advance232_aicl_m11_tests)
  # advance233 tests (M9 forty-second-round
  # closure summary rotation164-167 NO real
  # encode real_encode=false forced, held 4/4
  # guarantees true4 dual2 bound2 dry false2
  # disclosed never upgraded, max window
  # 1943448 <=cap 3000000 min PSNR 33.89,
  # legacy red 3031632 retained, hardware
  # encode NOT_VERIFIED, M10 406 stages
  # mismatched=3; real GPU NOT_VERIFIED).
  # Include chain depth crossed GCC default 200
  # at advance195, so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance233_m9m10_tests
    tests/test_m8_m11_advance233_m9m10.cpp)
  target_include_directories(weftforge_advance233_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance233_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance233_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance233_m9m10_tests)
  add_test(NAME weftforge_advance233_m9m10_tests
    COMMAND weftforge_advance233_m9m10_tests)
  add_executable(weftforge_advance233_aicl_m11_tests
    tests/test_m8_m11_advance233_aicl_m11.cpp)
  target_include_directories(weftforge_advance233_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance233_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance233_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance233_aicl_m11_tests)
  add_test(NAME weftforge_advance233_aicl_m11_tests
    COMMAND weftforge_advance233_aicl_m11_tests)
  # advance234 tests (M9 forty-third-round
  # synthetic_static rotation168 real ffmpeg
  # strict-VBV default_2m window 1829304
  # <=cap 3000000 avg 1565860 PSNR 36.83
  # held=true guarantees=true dual-checked
  # bound+dry_summary (dry guarantees=false
  # classes bound-checked only disclosed
  # never upgraded never dual-checked),
  # synthetic derived frames disclosed,
  # legacy red 3031632 retained, hardware
  # encode NOT_VERIFIED, M10 408 stages
  # mismatched=3; real GPU NOT_VERIFIED).
  # Include chain depth crossed GCC default 200
  # at advance195, so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance234_m9m10_tests
    tests/test_m8_m11_advance234_m9m10.cpp)
  target_include_directories(weftforge_advance234_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance234_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance234_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance234_m9m10_tests)
  add_test(NAME weftforge_advance234_m9m10_tests
    COMMAND weftforge_advance234_m9m10_tests)
  add_executable(weftforge_advance234_aicl_m11_tests
    tests/test_m8_m11_advance234_aicl_m11.cpp)
  target_include_directories(weftforge_advance234_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance234_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance234_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance234_aicl_m11_tests)
  add_test(NAME weftforge_advance234_aicl_m11_tests
    COMMAND weftforge_advance234_aicl_m11_tests)
  # advance235 tests (M9 forty-third-round
  # camera_motion rotation169 real ffmpeg
  # strict-VBV default_2m window 1451216
  # <=cap 3000000 avg 1149878 PSNR 52.70
  # held=true guarantees=true bound-checked
  # only (dry camera guarantees=false disclosed
  # never upgraded never dual-checked),
  # synthetic derived pan-crop frames disclosed,
  # legacy red 3031632 retained, hardware
  # encode NOT_VERIFIED, M10 410 stages
  # mismatched=3; real GPU NOT_VERIFIED).
  # Include chain depth crossed GCC default 200
  # at advance195, so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance235_m9m10_tests
    tests/test_m8_m11_advance235_m9m10.cpp)
  target_include_directories(weftforge_advance235_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance235_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance235_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance235_m9m10_tests)
  add_test(NAME weftforge_advance235_m9m10_tests
    COMMAND weftforge_advance235_m9m10_tests)
  add_executable(weftforge_advance235_aicl_m11_tests
    tests/test_m8_m11_advance235_aicl_m11.cpp)
  target_include_directories(weftforge_advance235_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance235_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance235_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance235_aicl_m11_tests)
  add_test(NAME weftforge_advance235_aicl_m11_tests
    COMMAND weftforge_advance235_aicl_m11_tests)
  # advance236 tests (M9 forty-third-round
  # beach_v17 rotation170 real ffmpeg
  # strict-VBV default_2m window 1460808
  # <=cap 3000000 avg 1140426 PSNR 52.65
  # held=true guarantees=true dual-checked
  # bound+dry_summary (dry beach guarantees=true
  # disclosed; dry guarantees=false classes
  # bound-checked only disclosed never upgraded
  # never claimed dual-checked),
  # synthetic derived pan-crop frames disclosed,
  # legacy red 3031632 retained, hardware
  # encode NOT_VERIFIED, M10 412 stages
  # mismatched=3; real GPU NOT_VERIFIED).
  # Include chain depth crossed GCC default 200
  # at advance195, so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance236_m9m10_tests
    tests/test_m8_m11_advance236_m9m10.cpp)
  target_include_directories(weftforge_advance236_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance236_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance236_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance236_m9m10_tests)
  add_test(NAME weftforge_advance236_m9m10_tests
    COMMAND weftforge_advance236_m9m10_tests)
  add_executable(weftforge_advance236_aicl_m11_tests
    tests/test_m8_m11_advance236_aicl_m11.cpp)
  target_include_directories(weftforge_advance236_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance236_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance236_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance236_aicl_m11_tests)
  add_test(NAME weftforge_advance236_aicl_m11_tests
    COMMAND weftforge_advance236_aicl_m11_tests)
  # advance237 tests (M9 forty-third-round
  # camera_fresh_rerender rotation171 real ffmpeg
  # strict-VBV default_2m window 2024096
  # <=cap 3000000 avg 1703212 PSNR 37.98
  # held=true guarantees=true bound-checked only
  # bound==cap (dry fresh guarantees=false
  # disclosed never upgraded never claimed
  # dual-checked), fresh synthetic CPU per-frame
  # re-render frames disclosed not capture,
  # legacy red 3031632 retained, hardware
  # encode NOT_VERIFIED, M10 414 stages
  # mismatched=3; real GPU NOT_VERIFIED).
  # Include chain depth crossed GCC default 200
  # at advance195, so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance237_m9m10_tests
    tests/test_m8_m11_advance237_m9m10.cpp)
  target_include_directories(weftforge_advance237_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance237_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance237_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance237_m9m10_tests)
  add_test(NAME weftforge_advance237_m9m10_tests
    COMMAND weftforge_advance237_m9m10_tests)
  add_executable(weftforge_advance237_aicl_m11_tests
    tests/test_m8_m11_advance237_aicl_m11.cpp)
  target_include_directories(weftforge_advance237_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance237_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance237_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance237_aicl_m11_tests)
  add_test(NAME weftforge_advance237_aicl_m11_tests
    COMMAND weftforge_advance237_aicl_m11_tests)
  # advance238 tests (M9 forty-third-round
  # closure summary rotation168-171, no real
  # encode this cut real_encode=false forced,
  # held 4/4 guarantees true 4 dual 2 bound 2
  # dry false 2 disclosed never upgraded,
  # max window 2024096 <=cap 3000000
  # min PSNR 36.83, legacy red 3031632
  # retained, hardware encode NOT_VERIFIED,
  # M10 416 stages mismatched=3; real GPU
  # NOT_VERIFIED).
  # Include chain depth crossed GCC default 200
  # at advance195, so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance238_m9m10_tests
    tests/test_m8_m11_advance238_m9m10.cpp)
  target_include_directories(weftforge_advance238_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance238_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance238_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance238_m9m10_tests)
  add_test(NAME weftforge_advance238_m9m10_tests
    COMMAND weftforge_advance238_m9m10_tests)
  add_executable(weftforge_advance238_aicl_m11_tests
    tests/test_m8_m11_advance238_aicl_m11.cpp)
  target_include_directories(weftforge_advance238_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance238_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance238_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance238_aicl_m11_tests)
  add_test(NAME weftforge_advance238_aicl_m11_tests
    COMMAND weftforge_advance238_aicl_m11_tests)
  # advance239 tests (M9 forty-fourth-round
  # synthetic_static rotation172 real ffmpeg
  # strict-VBV window 1892728 <=cap 3000000
  # avg 1557670 PSNR 36.82 held=true
  # guarantees=true dual-checked bound==cap
  # dry guarantees=false classes bound-checked
  # only disclosed never upgraded, synthetic
  # derived frames disclosed, legacy red
  # 3031632 retained, hardware encode
  # NOT_VERIFIED, M10 418 stages
  # mismatched=3; real GPU NOT_VERIFIED).
  # Include chain depth crossed GCC default 200
  # at advance195, so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance239_m9m10_tests
    tests/test_m8_m11_advance239_m9m10.cpp)
  target_include_directories(weftforge_advance239_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance239_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance239_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance239_m9m10_tests)
  add_test(NAME weftforge_advance239_m9m10_tests
    COMMAND weftforge_advance239_m9m10_tests)
  add_executable(weftforge_advance239_aicl_m11_tests
    tests/test_m8_m11_advance239_aicl_m11.cpp)
  target_include_directories(weftforge_advance239_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance239_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance239_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance239_aicl_m11_tests)
  add_test(NAME weftforge_advance239_aicl_m11_tests
    COMMAND weftforge_advance239_aicl_m11_tests)
  # advance240 tests (M9 forty-fourth-round
  # camera_motion rotation173 real ffmpeg
  # strict-VBV window 1405824 <=cap 3000000
  # avg 1139436 PSNR 52.65 held=true
  # guarantees=true bound-checked only bound==cap
  # dry camera guarantees=false disclosed never
  # upgraded never claimed dual-checked,
  # synthetic derived pan-crop disclosed not
  # capture not fresh, legacy red 3031632
  # retained, hardware encode NOT_VERIFIED,
  # M10 420 stages
  # mismatched=3; real GPU NOT_VERIFIED).
  # Include chain depth crossed GCC default 200
  # at advance195, so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance240_m9m10_tests
    tests/test_m8_m11_advance240_m9m10.cpp)
  target_include_directories(weftforge_advance240_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance240_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance240_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance240_m9m10_tests)
  add_test(NAME weftforge_advance240_m9m10_tests
    COMMAND weftforge_advance240_m9m10_tests)
  add_executable(weftforge_advance240_aicl_m11_tests
    tests/test_m8_m11_advance240_aicl_m11.cpp)
  target_include_directories(weftforge_advance240_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance240_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance240_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance240_aicl_m11_tests)
  add_test(NAME weftforge_advance240_aicl_m11_tests
    COMMAND weftforge_advance240_aicl_m11_tests)
  # advance241 tests (M9 forty-fourth-round
  # beach_v17 rotation174 real ffmpeg
  # strict-VBV window 1448032 <=cap 3000000
  # avg 1148178 PSNR 52.68 held=true
  # guarantees=true dual-checked bound==cap
  # + dry beach guarantees=true disclosed,
  # dry guarantees=false classes never
  # upgraded never claimed dual-checked,
  # synthetic derived pan-crop disclosed not
  # capture not fresh not original beach
  # frames, legacy red 3031632
  # retained, hardware encode NOT_VERIFIED,
  # M10 422 stages
  # mismatched=3; real GPU NOT_VERIFIED).
  # Include chain depth crossed GCC default 200
  # at advance195, so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance241_m9m10_tests
    tests/test_m8_m11_advance241_m9m10.cpp)
  target_include_directories(weftforge_advance241_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance241_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance241_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance241_m9m10_tests)
  add_test(NAME weftforge_advance241_m9m10_tests
    COMMAND weftforge_advance241_m9m10_tests)
  add_executable(weftforge_advance241_aicl_m11_tests
    tests/test_m8_m11_advance241_aicl_m11.cpp)
  target_include_directories(weftforge_advance241_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance241_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance241_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance241_aicl_m11_tests)
  add_test(NAME weftforge_advance241_aicl_m11_tests
    COMMAND weftforge_advance241_aicl_m11_tests)
  # advance242 tests (M9 forty-fourth-round
  # camera_fresh_rerender rotation175 real ffmpeg
  # strict-VBV window 2116728 <=cap 3000000
  # avg 2010302 PSNR 38.57 held=true
  # guarantees=true bound-checked only
  # bound==cap, dry camera_fresh_rerender
  # guarantees=false disclosed never upgraded
  # never claimed dual-checked,
  # synthetic CPU per-frame re-render disclosed
  # not derived not capture not advance26 tri
  # frames, legacy red 3031632
  # retained, hardware encode NOT_VERIFIED,
  # M10 424 stages
  # mismatched=3; real GPU NOT_VERIFIED).
  # Include chain depth crossed GCC default 200
  # at advance195, so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance242_m9m10_tests
    tests/test_m8_m11_advance242_m9m10.cpp)
  target_include_directories(weftforge_advance242_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance242_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance242_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance242_m9m10_tests)
  add_test(NAME weftforge_advance242_m9m10_tests
    COMMAND weftforge_advance242_m9m10_tests)
  add_executable(weftforge_advance242_aicl_m11_tests
    tests/test_m8_m11_advance242_aicl_m11.cpp)
  target_include_directories(weftforge_advance242_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance242_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance242_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance242_aicl_m11_tests)
  add_test(NAME weftforge_advance242_aicl_m11_tests
    COMMAND weftforge_advance242_aicl_m11_tests)
  # advance243 tests (M9 forty-fourth-round
  # closure summary rotation172-175, no real
  # encode this cut real_encode=false forced,
  # held 4/4 guarantees true 4 dual-checked 2
  # synthetic/beach bound-checked 2 camera/fresh
  # dry true 2 dry false 2 disclosed never
  # upgraded never claimed dual-checked,
  # max window 2116728 <=cap 3000000
  # min PSNR 36.82, frame sources synthetic
  # disclosed, legacy red 3031632
  # retained, hardware encode NOT_VERIFIED,
  # M10 426 stages
  # mismatched=3; real GPU NOT_VERIFIED).
  # Include chain depth crossed GCC default 200
  # at advance195, so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance243_m9m10_tests
    tests/test_m8_m11_advance243_m9m10.cpp)
  target_include_directories(weftforge_advance243_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance243_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance243_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance243_m9m10_tests)
  add_test(NAME weftforge_advance243_m9m10_tests
    COMMAND weftforge_advance243_m9m10_tests)
  add_executable(weftforge_advance243_aicl_m11_tests
    tests/test_m8_m11_advance243_aicl_m11.cpp)
  target_include_directories(weftforge_advance243_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance243_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance243_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance243_aicl_m11_tests)
  add_test(NAME weftforge_advance243_aicl_m11_tests
    COMMAND weftforge_advance243_aicl_m11_tests)
  # advance244 tests (M9 forty-fifth-round
  # synthetic_static rotation176 real ffmpeg
  # strict-VBV default_2m window 1904720
  # <=cap 3000000 avg 1584708 PSNR 36.83
  # held=true guarantees=true dual-checked
  # bound+dry_summary, dry guarantees=false
  # classes bound-checked only disclosed
  # never upgraded, frame source synthetic
  # derived from v242 still dither seed +409
  # disclosed not capture not fresh, legacy
  # red 3031632 retained, hardware encode
  # NOT_VERIFIED, M10 428 stages
  # mismatched=3; real GPU NOT_VERIFIED).
  # Include chain depth crossed GCC default 200
  # at advance195, so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance244_m9m10_tests
    tests/test_m8_m11_advance244_m9m10.cpp)
  target_include_directories(weftforge_advance244_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance244_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance244_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance244_m9m10_tests)
  add_test(NAME weftforge_advance244_m9m10_tests
    COMMAND weftforge_advance244_m9m10_tests)
  add_executable(weftforge_advance244_aicl_m11_tests
    tests/test_m8_m11_advance244_aicl_m11.cpp)
  target_include_directories(weftforge_advance244_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance244_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance244_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance244_aicl_m11_tests)
  add_test(NAME weftforge_advance244_aicl_m11_tests
    COMMAND weftforge_advance244_aicl_m11_tests)
  # advance245 tests (M9 forty-fifth-round
  # camera_motion rotation177 real ffmpeg
  # strict-VBV default_2m window 1416824
  # <=cap 3000000 avg 1145742 PSNR 52.73
  # held=true guarantees=true bound-checked
  # only, dry guarantees=false classes
  # bound-checked only disclosed never
  # upgraded never claimed dual-checked,
  # frame source synthetic derived pan-crop
  # from v243 still disclosed not capture
  # not fresh, legacy red 3031632 retained,
  # hardware encode NOT_VERIFIED, M10 430
  # stages mismatched=3; real GPU
  # NOT_VERIFIED).
  # Include chain depth crossed GCC default 200
  # at advance195, so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance245_m9m10_tests
    tests/test_m8_m11_advance245_m9m10.cpp)
  target_include_directories(weftforge_advance245_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance245_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance245_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance245_m9m10_tests)
  add_test(NAME weftforge_advance245_m9m10_tests
    COMMAND weftforge_advance245_m9m10_tests)
  add_executable(weftforge_advance245_aicl_m11_tests
    tests/test_m8_m11_advance245_aicl_m11.cpp)
  target_include_directories(weftforge_advance245_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance245_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance245_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance245_aicl_m11_tests)
  add_test(NAME weftforge_advance245_aicl_m11_tests
    COMMAND weftforge_advance245_aicl_m11_tests)
  # advance246 tests (M9 forty-fifth-round
  # beach_v17 rotation178 real ffmpeg
  # strict-VBV default_2m window 1435992
  # <=cap 3000000 avg 1141300 PSNR 52.91
  # held=true guarantees=true bound-checked
  # only, dry beach guarantees=true disclosed
  # dry false classes never upgraded never
  # claimed dual-checked, frame source
  # synthetic derived pan-crop from v244
  # still disclosed not capture not fresh,
  # legacy red 3031632 retained, hardware
  # encode NOT_VERIFIED, M10 432 stages
  # mismatched=3; AICL A3 unauthorized;
  # M11 formal=0; real GPU NOT_VERIFIED).
  # Include chain depth crossed GCC default 200
  # at advance195, so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance246_m9m10_tests
    tests/test_m8_m11_advance246_m9m10.cpp)
  target_include_directories(weftforge_advance246_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance246_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance246_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance246_m9m10_tests)
  add_test(NAME weftforge_advance246_m9m10_tests
    COMMAND weftforge_advance246_m9m10_tests)
  add_executable(weftforge_advance246_aicl_m11_tests
    tests/test_m8_m11_advance246_aicl_m11.cpp)
  target_include_directories(weftforge_advance246_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance246_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance246_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance246_aicl_m11_tests)
  add_test(NAME weftforge_advance246_aicl_m11_tests
    COMMAND weftforge_advance246_aicl_m11_tests)
  # advance247 tests (M9 forty-fifth-round
  # camera_fresh_rerender rotation179 real ffmpeg
  # strict-VBV default_2m window 1971952
  # <=cap 3000000 avg 1636856 PSNR 35.56
  # held=true guarantees=true bound-checked
  # only, dry fresh guarantees=false disclosed
  # never upgraded never claimed dual-checked,
  # frame source synthetic CPU per-frame
  # re-render phase offset +409 disclosed fresh
  # not capture not derived, legacy red 3031632
  # retained, hardware encode NOT_VERIFIED,
  # M10 434 stages mismatched=3; AICL A3
  # unauthorized; M11 formal=0; real GPU
  # NOT_VERIFIED).
  # Include chain depth crossed GCC default 200
  # at advance195, so GNU/Clang get
  # -fmax-include-depth=400 on these targets.
  # Both suites run on a 512MB-stack worker thread
  # (fixture nesting; Windows branch included,
  # NOT_VERIFIED on Windows).
  add_executable(weftforge_advance247_m9m10_tests
    tests/test_m8_m11_advance247_m9m10.cpp)
  target_include_directories(weftforge_advance247_m9m10_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance247_m9m10_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance247_m9m10_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance247_m9m10_tests)
  add_test(NAME weftforge_advance247_m9m10_tests
    COMMAND weftforge_advance247_m9m10_tests)
  add_executable(weftforge_advance247_aicl_m11_tests
    tests/test_m8_m11_advance247_aicl_m11.cpp)
  target_include_directories(weftforge_advance247_aicl_m11_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(weftforge_advance247_aicl_m11_tests
    PRIVATE Threads::Threads)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(weftforge_advance247_aicl_m11_tests
      PRIVATE -fmax-include-depth=400)
  endif()
  wf_apply_warnings(weftforge_advance247_aicl_m11_tests)
  add_test(NAME weftforge_advance247_aicl_m11_tests
    COMMAND weftforge_advance247_aicl_m11_tests)
  # ninety-first cut B group: VK_EXT_metal_surface
  # wiring data layer tests (extension probe, create
  # parameter validation, swapchain format/present/
  # extent/image-count choice; Mac surface creation
  # and real GPU NOT_VERIFIED).
  add_executable(weftforge_metal_surface91_tests
    tests/test_metal_surface91.cpp)
  target_include_directories(weftforge_metal_surface91_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_metal_surface91_tests)
  add_test(NAME weftforge_metal_surface91_tests
    COMMAND weftforge_metal_surface91_tests)
  # ninety-second cut B group: RHI Cocoa swapchain
  # wiring decision tests (non-APPLE named refusal,
  # APPLE extension-probe and create-parameter
  # refusals, proceed decision; Mac real-machine run
  # and real GPU NOT_VERIFIED).
  add_executable(weftforge_cocoa_rhi92_tests
    tests/test_cocoa_rhi92.cpp)
  target_include_directories(weftforge_cocoa_rhi92_tests
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(weftforge_cocoa_rhi92_tests)
  add_test(NAME weftforge_cocoa_rhi92_tests
    COMMAND weftforge_cocoa_rhi92_tests)
  add_executable(adnl_ecs_snapshot_demo
    tools/adnl_ecs_snapshot_demo.cpp)
  target_include_directories(adnl_ecs_snapshot_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(adnl_ecs_snapshot_demo)
  add_executable(m9_rotate6_fresh_encode_demo
    tools/m9_rotate6_fresh_encode_demo.cpp)
  target_include_directories(m9_rotate6_fresh_encode_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(m9_rotate6_fresh_encode_demo)
  add_executable(m10_fortyfour_stage_demo
    tools/m10_fortyfour_stage_demo.cpp)
  target_include_directories(m10_fortyfour_stage_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  wf_apply_warnings(m10_fortyfour_stage_demo)
  add_executable(m11_hash_chain_full_verify_console_merge52_demo
    tools/m11_hash_chain_full_verify_console_merge52_demo.cpp)
  target_include_directories(
    m11_hash_chain_full_verify_console_merge52_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m11_hash_chain_full_verify_console_merge52_demo PRIVATE
    Threads::Threads)
  wf_apply_warnings(
    m11_hash_chain_full_verify_console_merge52_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_detail_merge_nav_expand52_demo
      tools/aicl_detail_merge_nav_expand52_demo.cpp)
    target_include_directories(
      aicl_detail_merge_nav_expand52_demo PRIVATE
      ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_detail_merge_nav_expand52_demo
      PRIVATE weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_detail_merge_nav_expand52_demo)
  endif()
  # advance50 demo tools (header-only data layer; the
  # M9 demo runs a real ffmpeg encode, the AICL demo
  # links the vendored runtime when enabled).
  add_executable(m9_rotate6_camera_encode_demo
    tools/m9_rotate6_camera_encode_demo.cpp)
  target_include_directories(m9_rotate6_camera_encode_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(m9_rotate6_camera_encode_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(m9_rotate6_camera_encode_demo)
  add_executable(
    m10_thirtyeight_stage_batch_index_chain_export_full_demo
    tools/m10_thirtyeight_stage_batch_index_chain_export_full_demo.cpp)
  target_include_directories(
    m10_thirtyeight_stage_batch_index_chain_export_full_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m10_thirtyeight_stage_batch_index_chain_export_full_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m10_thirtyeight_stage_batch_index_chain_export_full_demo)
  add_executable(m11_deterministic_merge_console_tail_demo
    tools/m11_deterministic_merge_console_tail_demo.cpp)
  target_include_directories(
    m11_deterministic_merge_console_tail_demo
    PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(
    m11_deterministic_merge_console_tail_demo
    PRIVATE Threads::Threads)
  wf_apply_warnings(
    m11_deterministic_merge_console_tail_demo)
  if(WF_ENABLE_AICL)
    add_executable(aicl_nav_detail_event_text_demo
      tools/aicl_nav_detail_event_text_demo.cpp)
    target_include_directories(
      aicl_nav_detail_event_text_demo
      PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(aicl_nav_detail_event_text_demo
      PRIVATE weftforge_aicl Threads::Threads)
    wf_apply_warnings(aicl_nav_detail_event_text_demo)
  endif()
  # WF-M5-003 design-phase benchmark candidates (benchmarks/) are
  # compiled into tests and bench only, never into runtime libraries.
  target_include_directories(weftforge_tests PRIVATE ${CMAKE_SOURCE_DIR})
  target_compile_definitions(weftforge_tests PRIVATE
    WF_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
    WF_TEST_BINARY="$<TARGET_FILE:weftforge_tests>"
    WF_GAME_BINARY="$<TARGET_FILE:weftforge_game>")
  wf_apply_warnings(weftforge_tests)
  wf_enable_backtrace_symbols(weftforge_tests)

  add_test(NAME weftforge_unit_tests
    COMMAND weftforge_tests --reporter junit --out ${CMAKE_BINARY_DIR}/test-results.xml)
  add_test(NAME weftforge_stress_tests
    COMMAND weftforge_tests "[stress]")
  # Repeat runs keep their output: a flaky failure must remain diagnosable
  # (the previous /dev/null form hid which test failed).
  # Batch33 P0: failure identity (exact test name/run/exit code)
  # is captured by tools/repeat_stability.sh; raw per-run logs are
  # preserved in the build dir and never deleted by the runner.
  add_test(NAME weftforge_repeat_stability
    COMMAND bash ${CMAKE_SOURCE_DIR}/tools/repeat_stability.sh
            $<TARGET_FILE:weftforge_tests> ${CMAKE_BINARY_DIR} 3)
  add_test(NAME weftforge_smoke_run
    COMMAND weftforge_smoke --ticks 5 --log ${CMAKE_BINARY_DIR}/smoke_test.log)
  add_test(NAME weftforge_viewer_gltf
    COMMAND weftforge_viewer --model ${CMAKE_SOURCE_DIR}/assets/models/DamagedHelmet.glb
            --frames 6 --out ${CMAKE_BINARY_DIR}/viewer_out)
  add_test(NAME weftforge_viewer_test_scene
    COMMAND weftforge_viewer --frames 4 --out ${CMAKE_BINARY_DIR}/viewer_out_scene)
  # The script creates a project under the work dir; remove leftovers from
  # previous runs so the test is idempotent.
  add_test(NAME weftforge_world_viewer
    COMMAND weftforge_world_viewer --width 480 --height 270 --radius 6000
            --out ${CMAKE_BINARY_DIR}/world_out)
  add_test(NAME weftforge_editor_script
    COMMAND bash -c "rm -rf ${CMAKE_BINARY_DIR}/editor_ctest && $<TARGET_FILE:weftforge_editor_app> --script ${CMAKE_SOURCE_DIR}/tests/editor_smoke.wfscript --work-dir ${CMAKE_BINARY_DIR}/editor_ctest --source-dir ${CMAKE_SOURCE_DIR} --frames 3")
  add_test(NAME content_audit_selftest
    COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/content_audit.py --self-test)
  add_test(NAME state_check
    COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/state_check.py
            ${CMAKE_SOURCE_DIR}/state/project_state.json)
  # ADR-0007: game/runtime libraries must carry no editor symbols.
  add_test(NAME editor_symbol_audit
    COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/check_no_editor_symbols.py
            $<TARGET_FILE:weftforge_core> $<TARGET_FILE:weftforge_graphics>
            $<TARGET_FILE:weftforge_world> $<TARGET_FILE:weftforge_physics>
            $<TARGET_FILE:weftforge_world_render>
            $<TARGET_FILE:weftforge_runtime> $<TARGET_FILE:weftforge_game>)
  add_test(NAME weftforge_game_script
    COMMAND bash -c "rm -rf ${CMAKE_BINARY_DIR}/game_ctest && $<TARGET_FILE:weftforge_game> --width 640 --height 360 --radius 2500 --script ${CMAKE_SOURCE_DIR}/tests/game_smoke.wfscript --out ${CMAKE_BINARY_DIR}/game_ctest --settings ${CMAKE_BINARY_DIR}/game_ctest/settings.json --save-dir ${CMAKE_BINARY_DIR}/game_ctest/save1")
  add_test(NAME shipping_audit_selftest
    COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/shipping_audit.py --selftest
            --game-binary $<TARGET_FILE:weftforge_game>)
  # WF-EDITOR-001: minimap model/panel stay read-only; Phase C
  # click-teleport goes through TeleportService only (the audit
  # also forbids direct physics access from minimap files).
  add_test(NAME minimap_readonly_audit
    COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/check_minimap_readonly.py
            ${CMAKE_SOURCE_DIR}/src/editor/minimap.cpp
            ${CMAKE_SOURCE_DIR}/src/editor/minimap_panel.cpp
            ${CMAKE_SOURCE_DIR}/src/editor/minimap_teleport.cpp
            ${CMAKE_SOURCE_DIR}/include/weftforge/editor/minimap.h
            ${CMAKE_SOURCE_DIR}/include/weftforge/editor/minimap_teleport.h)
  add_test(NAME weftforge_minimap_script
    COMMAND bash -c "rm -rf ${CMAKE_BINARY_DIR}/minimap_ctest && $<TARGET_FILE:weftforge_editor_app> --script ${CMAKE_SOURCE_DIR}/tests/minimap_smoke.wfscript --work-dir ${CMAKE_BINARY_DIR}/minimap_ctest --source-dir ${CMAKE_SOURCE_DIR} --frames 3")
  add_test(NAME physics_panel_readonly_audit
    COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/check_physics_panel_readonly.py
            ${CMAKE_SOURCE_DIR}/src/editor/physics_panel.cpp
            ${CMAKE_SOURCE_DIR}/src/editor/physics_panel_ui.cpp
            ${CMAKE_SOURCE_DIR}/include/weftforge/editor/physics_panel.h)
  # WF-M5-009 P2: physics panel script smoke (real demo world,
  # tab tour, 1920x1080 screenshots into the test work dir).
  add_test(NAME weftforge_physics_panel_script
    COMMAND bash -c "rm -rf ${CMAKE_BINARY_DIR}/physics_panel_ctest && $<TARGET_FILE:weftforge_editor_app> --script ${CMAKE_SOURCE_DIR}/tests/physics_panel_smoke.wfscript --work-dir ${CMAKE_BINARY_DIR}/physics_panel_ctest --source-dir ${CMAKE_SOURCE_DIR} --frames 3")
  add_test(NAME wfphys_dump_golden
    COMMAND wfphys_dump ${CMAKE_SOURCE_DIR}/tests/golden/phys_chunk_golden.wfphys)
  # B118: formal entries default to isolated Vulkan gate;
  # CTest entry runs explicitly select default mode (the
  # documented opt-out) so dual-ICD hosts keep prior
  # behavior. Isolation itself is covered by [b118] tests
  # and batch evidence, not by silently weakening entries.
  set_tests_properties(weftforge_viewer_gltf weftforge_viewer_test_scene
    weftforge_world_viewer weftforge_editor_script weftforge_game_script
    weftforge_minimap_script weftforge_physics_panel_script
    PROPERTIES ENVIRONMENT "WF_VULKAN_ISOLATION_MODE=default")
  add_test(NAME wfphys_dump_corrupt_rejected
    COMMAND bash -c "head -c 200 ${CMAKE_SOURCE_DIR}/tests/golden/phys_chunk_golden.wfphys > ${CMAKE_BINARY_DIR}/wfphys_corrupt.wfphys && ! $<TARGET_FILE:wfphys_dump> ${CMAKE_BINARY_DIR}/wfphys_corrupt.wfphys")
  # 208th cut B group: advance fixture chains nest
  # one held-result struct per advance layer by
  # value, so main-thread stack use grows with the
  # advance number. Windows reverify7 (HEAD
  # cfc99b75): advance73-169 m9m10 and
  # advance90-169 aicl_m11 SEGFAULT at startup on
  # Windows (177 tests, ~0.03s) -- the Windows
  # default 1MB main-thread stack vs the deep
  # digest chain; Linux 8MB default passes, and
  # m9m10 from advance175 already runs on a 512MB
  # worker thread for the same reason. Reserve a
  # 512MB main-thread stack for every advance test
  # target (present and future numbers) instead of
  # editing each TU: MSVC /STACK, ld64 -stack_size,
  # GNU ld -z stack-size (the last still respects
  # RLIMIT_STACK on Linux, where the 8MB default
  # is what currently passes; Windows behaviour
  # NOT_VERIFIED until Windows reverify8).
  foreach(wf_advance_n RANGE 41 999)
    foreach(wf_advance_kind IN ITEMS m9m10 aicl_m11)
      set(wf_advance_target
        weftforge_advance${wf_advance_n}_${wf_advance_kind}_tests)
      if(TARGET ${wf_advance_target})
        if(MSVC)
          target_link_options(${wf_advance_target}
            PRIVATE /STACK:536870912)
        elseif(APPLE)
          target_link_options(${wf_advance_target}
            PRIVATE -Wl,-stack_size,536870912)
        elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
          target_link_options(${wf_advance_target}
            PRIVATE -Wl,-z,stack-size=536870912)
        endif()
      endif()
    endforeach()
  endforeach()
  # 215th cut B group: Windows reverify8 original
  # /WX build FAILed in tests/test_editor79.cpp
  # with fatal error C1128 (COFF section count over
  # the format limit): the panels79 header chain
  # (grown through the 207th cut) is included by
  # the editor test TUs, but only the
  # weftforge_editor library carried /bigobj (107th
  # cut, same C1128 in editor_app.cpp); the
  # editor/advance test targets never got it. The
  # patched copy applied exactly this -- /bigobj
  # on weftforge_(editor|advance)[0-9]+.*_tests --
  # and then built the full chain PASS (1648/1648,
  # warnings 0); this loop is that patch upstream,
  # covering every present and future numbered
  # editor/advance test target (advance plain,
  # m9m10 and aicl_m11 kinds) plus the four
  # unnumbered editor test targets, MSVC-only.
  # /bigobj changes no codegen semantics (object
  # file section-count format only); Linux/GNU/
  # Clang builds are untouched. The STATUS line
  # reports the matched target count at configure
  # time on every platform; the flag itself is
  # applied MSVC-only. Windows NOT_VERIFIED until
  # Windows reverify9 builds the original tree
  # with no copy patch; red thresholds unchanged.
  set(wf_bigobj_count 0)
  foreach(wf_bigobj_n RANGE 1 999)
    foreach(wf_bigobj_target IN ITEMS
        weftforge_editor${wf_bigobj_n}_tests
        weftforge_advance${wf_bigobj_n}_tests
        weftforge_advance${wf_bigobj_n}_m9m10_tests
        weftforge_advance${wf_bigobj_n}_aicl_m11_tests)
      if(TARGET ${wf_bigobj_target})
        math(EXPR wf_bigobj_count
          "${wf_bigobj_count} + 1")
        if(MSVC)
          target_compile_options(${wf_bigobj_target}
            PRIVATE /bigobj)
        endif()
      endif()
    endforeach()
  endforeach()
  foreach(wf_bigobj_target IN ITEMS
      weftforge_editor_shell_adnl51_tests
      weftforge_editor_gui52_tests
      weftforge_editor_cocoa89_tests
      weftforge_editor_cocoa90_tests)
    if(TARGET ${wf_bigobj_target})
      math(EXPR wf_bigobj_count
        "${wf_bigobj_count} + 1")
      if(MSVC)
        target_compile_options(${wf_bigobj_target}
          PRIVATE /bigobj)
      endif()
    endif()
  endforeach()
  message(STATUS
    "215th cut /bigobj: ${wf_bigobj_count} "
    "editor/advance test targets matched "
    "(flag applied MSVC-only)")
endif()

# ---------------------------------------------------------------------------
# B121: vkCreateDevice call-site anti-regression guard (build-time).
# Source scan + compiler-preprocessor expansion scan; a violation or a
# preprocessing failure fails the build (fail-closed, never skipped
# silently). GNU/Clang only: other compilers print an explicit
# NOT_VERIFIED warning at configure time instead of pretending coverage.
# ---------------------------------------------------------------------------
option(WF_CALLSITE_GUARD "Run vkCreateDevice call-site guard at build time" ON)
if(WF_CALLSITE_GUARD)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    find_program(WF_PYTHON3 python3 REQUIRED)
    file(GLOB_RECURSE WF_GUARD_SOURCES CONFIGURE_DEPENDS
      ${CMAKE_SOURCE_DIR}/src/*.cpp ${CMAKE_SOURCE_DIR}/src/*.h
      ${CMAKE_SOURCE_DIR}/include/*.h ${CMAKE_SOURCE_DIR}/include/*.hpp
      ${CMAKE_SOURCE_DIR}/apps/*.cpp ${CMAKE_SOURCE_DIR}/apps/*.h)
    add_custom_command(
      OUTPUT ${CMAKE_BINARY_DIR}/wf_callsite_guard.stamp
      COMMAND ${WF_PYTHON3}
        ${CMAKE_SOURCE_DIR}/tools/vkcreatedevice_callsite_guard.py
        ${CMAKE_SOURCE_DIR} --preprocess
        --build-dir ${CMAKE_BINARY_DIR}
        --cxx ${CMAKE_CXX_COMPILER}
      COMMAND ${CMAKE_COMMAND} -E touch
        ${CMAKE_BINARY_DIR}/wf_callsite_guard.stamp
      DEPENDS ${WF_GUARD_SOURCES}
        ${CMAKE_SOURCE_DIR}/tools/vkcreatedevice_callsite_guard.py
        ${WF_SHADERS_HEADER}
        ${CMAKE_BINARY_DIR}/generated/weftforge/build_info.h
      COMMENT "vkCreateDevice call-site guard (source + preprocess scan)"
      VERBATIM)
    add_custom_target(wf_callsite_guard ALL
      DEPENDS ${CMAKE_BINARY_DIR}/wf_callsite_guard.stamp)
  else()
    message(WARNING
      "WF_CALLSITE_GUARD: compiler ${CMAKE_CXX_COMPILER_ID} not "
      "GNU/Clang; call-site guard NOT_VERIFIED for this configuration")
  endif()
endif()

# ---------------------------------------------------------------------------
# X1 (ninety-fifth cut B group): macOS / Xcode project generation
# adaptation. APPLE-only; Linux/Windows builds are untouched.
# Entry point: tools/mac-xcode/gen_xcode_project.sh (cmake -G Xcode
# into build-xcode/, deployment target pinned to macOS 13.0 to match
# native/macos-beach-loop, arm64 by default). The .xcodeproj is a
# generated artifact: never committed, never hand-edited; CMake
# stays the single source of truth. Everything below is
# NOT_VERIFIED until generated and built on a real Mac (the
# preparation VM has no Mac/Xcode/Metal toolchain).
# Plan: docs/design/MAC_XCODE_METAL_PLAN.md (X1; X2 debug linkage,
# X3 MoltenVK, X4 native Metal, X5 packaging/notarization follow).
# ---------------------------------------------------------------------------
if(APPLE)
  # Deployment target default for direct cmake -G Xcode runs that
  # bypass the script (the script passes it explicitly, which is
  # the reliable pin: CMAKE_OSX_DEPLOYMENT_TARGET should ideally be
  # set before project()). An explicitly configured value wins.
  if(NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "13.0" CACHE STRING
      "Minimum macOS version (X1 pin, matches native/macos-beach-loop)")
  endif()

  # Shared schemes for editor/game/tests only, opted in per target.
  # CMAKE_XCODE_GENERATE_SCHEME stays OFF globally (script passes
  # it explicitly): hundreds of demo/test targets would otherwise
  # each grow a scheme and flood Xcode. CMake names a generated
  # scheme after its target, hence scheme names are
  # weftforge_editor_app / weftforge_game / weftforge_tests.
  # Working directory is the repo root so relative asset paths and
  # the editor --work-dir convention resolve as on other hosts
  # (launch arguments themselves are X2, not prefilled here).
  # Signing is ad-hoc only (identity "-"): local builds run
  # without any credential; real signing/notarization (X5) needs
  # the owner's Apple ID and is never handled here.
  foreach(wf_x1_target IN ITEMS
      weftforge_editor_app weftforge_game weftforge_tests)
    if(TARGET ${wf_x1_target})
      set_target_properties(${wf_x1_target} PROPERTIES
        XCODE_GENERATE_SCHEME ON
        XCODE_SCHEME_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        XCODE_ATTRIBUTE_MACOSX_DEPLOYMENT_TARGET
          "${CMAKE_OSX_DEPLOYMENT_TARGET}"
        XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Manual"
        XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED "YES"
        XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "-"
        XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "")
    endif()
  endforeach()

  # App bundles for the two GUI executables (tests stay a plain
  # console executable). Info.plist expands from the shared
  # template in tools/mac-xcode/; the expanded plist inside each
  # .app is generated output. Note $<TARGET_FILE:...> then points
  # inside the bundle, so shipping_package on macOS is X5 scope.
  if(TARGET weftforge_editor_app)
    set_target_properties(weftforge_editor_app PROPERTIES
      MACOSX_BUNDLE ON
      MACOSX_BUNDLE_INFO_PLIST
        "${CMAKE_SOURCE_DIR}/tools/mac-xcode/Info.plist.in"
      MACOSX_BUNDLE_BUNDLE_NAME "Shuttleforge Editor"
      MACOSX_BUNDLE_GUI_IDENTIFIER
        "tech.zhonglike.shuttleforge.editor"
      MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
      MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}")
  endif()
  if(TARGET weftforge_game)
    set_target_properties(weftforge_game PROPERTIES
      MACOSX_BUNDLE ON
      MACOSX_BUNDLE_INFO_PLIST
        "${CMAKE_SOURCE_DIR}/tools/mac-xcode/Info.plist.in"
      MACOSX_BUNDLE_BUNDLE_NAME "Shuttleforge Game"
      MACOSX_BUNDLE_GUI_IDENTIFIER
        "tech.zhonglike.shuttleforge.game"
      MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
      MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}")
  endif()
endif()

# ---------------------------------------------------------------------------
# Install
# ---------------------------------------------------------------------------
include(GNUInstallDirs)
install(TARGETS weftforge_core weftforge_graphics weftforge_smoke weftforge_viewer
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY include/weftforge DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
