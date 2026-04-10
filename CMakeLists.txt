cmake_minimum_required(VERSION 3.15)
project(rami VERSION 1.0 LANGUAGES C CXX OBJCXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_C_STANDARD 99)

# Helper function to add compile definitions to all core targets
# Use this for any feature flags that affect engine code (vulkan.cpp, etc.)
# IMPORTANT: Can only be called AFTER rami, rami_engine, and rami_game targets are created!
# Usage: rami_add_definition(DEFINITION_NAME) or rami_add_definition(DEFINITION_NAME=VALUE)
function(rami_add_definition DEFINITION)
    target_compile_definitions(rami PRIVATE ${DEFINITION})
    target_compile_definitions(rami_engine PRIVATE ${DEFINITION})
    target_compile_definitions(rami_game PRIVATE ${DEFINITION})
endfunction()

# Helper function to add include directories to all core targets
function(rami_add_include_dir INCLUDE_DIR)
    target_include_directories(rami PRIVATE ${INCLUDE_DIR})
    target_include_directories(rami_engine PRIVATE ${INCLUDE_DIR})
    target_include_directories(rami_game PRIVATE ${INCLUDE_DIR})
endfunction()

# Helper function to link libraries to rami and rami_engine (engine-level dependencies)
function(rami_link_engine_library LIBRARY)
    target_link_libraries(rami PRIVATE ${LIBRARY})
    target_link_libraries(rami_engine PRIVATE ${LIBRARY})
endfunction()

# Debug options
option(DEBUG_TEST "Enable test debug logging" OFF)
option(DEBUG_INPUT "Enable input debug logging" OFF)
option(DEBUG_SYSTEM "Enable system debug logging" OFF)

# ImGui sources
set(IMGUI_SOURCES
    external/imgui/imgui.cpp
    external/imgui/imgui_draw.cpp
    external/imgui/imgui_tables.cpp
    external/imgui/imgui_widgets.cpp
    external/imgui/backends/imgui_impl_glfw.cpp
    external/imgui/backends/imgui_impl_vulkan.cpp
)

# cJSON sources
set(CJSON_SOURCES
    external/cjson/cJSON.c
)

# Core level editor sources
set(CORE_SOURCES
    src/core/game_manager.cpp
    src/core/component.cpp
    src/core/le_entity.cpp
    src/core/entity_reference.cpp
    src/core/entity_hierarchy.cpp
    src/core/event.cpp
    src/core/model_cache.cpp
    src/input/input_manager.cpp
)

# System sources
set(SYSTEM_SOURCES
    src/systems/camera_system.cpp
    src/systems/light_system.cpp
    src/systems/script_system.cpp
    src/systems/event_system.cpp
    src/systems/physics_system.cpp
    src/systems/transition_system.cpp
)

# Camera module sources
set(CAMERA_MODULE_SOURCES
    src/camera/camera_modules.c
    src/camera/module_profiling.c
    src/camera/module_serialization.cpp
    src/camera/modules/smooth_movement.cpp
    src/camera/modules/input_processing.cpp
    src/camera/modules/spring_damper.cpp
    src/camera/modules/collision_avoidance.cpp
    src/camera/modules/constraints.cpp
)

# Script sources (Core - Registry & Loader)
set(SCRIPT_CORE_SOURCES
    src/scripts/script_registry.cpp
    src/scripts/script_library.cpp
    src/scripts/script_entity_ref.cpp
)

# Script sources (Game - Implementations)
file(GLOB_RECURSE CUSTOM_SCRIPT_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/src/scripts/custom/*.cpp"
)

set(SCRIPT_GAME_SOURCES
    src/scripts/builtin_scripts.cpp
    src/scripts/game_scripts.cpp
    src/scripts/custom_scripts.cpp
    ${CUSTOM_SCRIPT_SOURCES}
)

# Editor sources
set(EDITOR_SOURCES
    src/editor/editor_state.cpp
    src/editor/editor_ui.cpp
    src/editor/camera_preview_manager.cpp
    src/editor/camera_preview_ui.cpp
    src/editor/camera_rig_editor.cpp
    src/editor/asset_browser.cpp
    src/editor/undo_redo.cpp
    src/editor/debug_render.cpp
    src/editor/entity_picker.cpp
    src/editor/help_system.cpp
)

# Level sources
set(LEVEL_SOURCES
    src/level/level_data.cpp
    src/level/level_loader.cpp
    src/level/level_saver.cpp
    src/level/world_graph.cpp
    src/level/entity_reference_serializer.cpp
)

# Project sources
set(PROJECT_SOURCES
    src/project/project_data.cpp
    src/project/project_manager.cpp
)

# Platform sources (macOS)
set(PLATFORM_SOURCES
    src/platform/file_dialog_mac.mm
)

# Cartridge sources
set(CARTRIDGE_SOURCES
    src/cartridges/duck_cartridge.cpp
    src/cartridges/template_cartridge.cpp
    src/cartridges/cube_garden_cartridge.cpp
    src/cartridges/level_editor_cartridge.cpp
    src/cartridges/game_cartridges.cpp
)

# Game library sources (scripts + cartridges)
set(GAME_LIBRARY_SOURCES
    ${SCRIPT_GAME_SOURCES}
    ${CARTRIDGE_SOURCES}
)

# Engine library sources (core + systems + level + project + scripts + math + gltf + editor + platform + imgui)
set(ENGINE_LIBRARY_SOURCES
    ${CORE_SOURCES}
    ${SYSTEM_SOURCES}
    ${CAMERA_MODULE_SOURCES}
    ${LEVEL_SOURCES}
    ${PROJECT_SOURCES}
    ${SCRIPT_CORE_SOURCES}
    ${CJSON_SOURCES}
    ${PLATFORM_SOURCES}
    ${IMGUI_SOURCES}
    src/math_util.cpp
    src/gltf_loader.cpp
    ${EDITOR_SOURCES}
    src/editor/script_watcher.cpp
    src/rami.cpp
    src/game.cpp
    src/window.cpp
    src/vulkan.cpp
    src/entity.cpp
    src/camera.cpp
    src/imgui_integration.cpp
    src/cartridge.cpp
)

# Create engine library (shared)
add_library(rami_engine SHARED
    ${ENGINE_LIBRARY_SOURCES}
)

# Create game library (shared)
add_library(rami_game SHARED
    ${GAME_LIBRARY_SOURCES}
)

# Source files for main executable
set(SOURCES
    src/main.cpp
)

# Create executable
add_executable(rami ${SOURCES})

# Include external dependencies (cgltf, stb_image, imgui, cjson)
target_include_directories(rami PRIVATE
    ${CMAKE_SOURCE_DIR}/external
    ${CMAKE_SOURCE_DIR}/external/imgui
    ${CMAKE_SOURCE_DIR}/external/imgui/backends
    ${CMAKE_SOURCE_DIR}/external/cjson
    ${CMAKE_SOURCE_DIR}/src
)

# Include directories for engine library
target_include_directories(rami_engine PRIVATE
    ${CMAKE_SOURCE_DIR}/external
    ${CMAKE_SOURCE_DIR}/external/imgui
    ${CMAKE_SOURCE_DIR}/external/imgui/backends
    ${CMAKE_SOURCE_DIR}/external/cjson
    ${CMAKE_SOURCE_DIR}/src
)

# Include directories for game library
target_include_directories(rami_game PRIVATE
    ${CMAKE_SOURCE_DIR}/external
    ${CMAKE_SOURCE_DIR}/external/imgui
    ${CMAKE_SOURCE_DIR}/external/imgui/backends
    ${CMAKE_SOURCE_DIR}/external/cjson
    ${CMAKE_SOURCE_DIR}/src
)

# Optional KTX2 support (external/ktx or system install)
set(KTX_FOUND FALSE)

if (EXISTS "${CMAKE_SOURCE_DIR}/external/ktx/CMakeLists.txt")
    set(KTX_FEATURE_TESTS OFF CACHE BOOL "Disable KTX tests" FORCE)
    set(KTX_FEATURE_TOOLS OFF CACHE BOOL "Disable KTX tools" FORCE)
    add_subdirectory(external/ktx)
    rami_add_include_dir(${CMAKE_SOURCE_DIR}/external/ktx/include)
    if (TARGET ktx)
        rami_link_engine_library(ktx)
    elseif (TARGET ktx_static)
        rami_link_engine_library(ktx_static)
    elseif (TARGET ktx_shared)
        rami_link_engine_library(ktx_shared)
    endif()
    rami_add_definition(RAMI_HAS_KTX=1)
    set(KTX_FOUND TRUE)
endif()

if (NOT KTX_FOUND)
    find_path(KTX_INCLUDE_DIR ktx.h)
    find_library(KTX_LIBRARY ktx)
    if (KTX_INCLUDE_DIR AND KTX_LIBRARY)
        rami_add_include_dir(${KTX_INCLUDE_DIR})
        rami_link_engine_library(${KTX_LIBRARY})
        rami_add_definition(RAMI_HAS_KTX=1)
        set(KTX_FOUND TRUE)
    endif()
endif()

if (NOT KTX_FOUND)
    message(STATUS "KTX-Software not found; building without KTX2 support")
endif()

# Find GLFW and Vulkan
find_package(glfw3 REQUIRED)
find_package(Vulkan REQUIRED)

# Platform-specific settings
if(APPLE)
    find_library(COCOA_LIBRARY Cocoa)
    target_compile_definitions(rami PRIVATE GL_SILENCE_DEPRECATION)
    target_compile_definitions(rami_engine PRIVATE GL_SILENCE_DEPRECATION)
    target_compile_definitions(rami_game PRIVATE GL_SILENCE_DEPRECATION)
    target_link_libraries(rami PRIVATE glfw Vulkan::Vulkan ${COCOA_LIBRARY} rami_engine rami_game)
    target_link_libraries(rami_engine PRIVATE glfw Vulkan::Vulkan ${COCOA_LIBRARY})
    target_link_libraries(rami_game PRIVATE rami_engine glfw ${COCOA_LIBRARY})
elseif(UNIX)
    target_link_libraries(rami PRIVATE glfw Vulkan::Vulkan rami_engine rami_game)
    target_link_libraries(rami_engine PRIVATE glfw Vulkan::Vulkan)
    target_link_libraries(rami_game PRIVATE rami_engine glfw)
elseif(WIN32)
    target_link_libraries(rami PRIVATE glfw Vulkan::Vulkan rami_engine rami_game)
    target_link_libraries(rami_engine PRIVATE glfw Vulkan::Vulkan)
    target_link_libraries(rami_game PRIVATE rami_engine glfw)
endif()

# Test runner
add_executable(rami_tests
    tests/test_runner.cpp
    tests/camera/camera_module_tests.cpp
)

target_include_directories(rami_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/external
    ${CMAKE_SOURCE_DIR}/external/imgui
    ${CMAKE_SOURCE_DIR}/external/imgui/backends
    ${CMAKE_SOURCE_DIR}/external/cjson
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/tests
)

target_link_libraries(rami_tests PRIVATE rami_engine)
target_compile_definitions(rami_tests PRIVATE DEBUG_TEST)

# Debug flags - apply to all targets using helper function
if(DEBUG_TEST)
    rami_add_definition(DEBUG_TEST)
endif()

if(DEBUG_INPUT)
    rami_add_definition(DEBUG_INPUT)
endif()

if(DEBUG_SYSTEM)
    rami_add_definition(DEBUG_SYSTEM)
endif()

# Compiler warnings
if(MSVC)
    target_compile_options(rami PRIVATE /W4)
else()
    target_compile_options(rami PRIVATE -Wall -Wextra)
endif()
