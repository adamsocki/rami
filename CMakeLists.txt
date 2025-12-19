cmake_minimum_required(VERSION 3.15)
project(rami VERSION 1.0 LANGUAGES C CXX OBJCXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_C_STANDARD 99)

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
    src/core/event.cpp
    src/core/model_cache.cpp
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

# Script sources
set(SCRIPT_SOURCES
    src/scripts/script_registry.cpp
    src/scripts/builtin_scripts.cpp
)

# Editor sources
set(EDITOR_SOURCES
    src/editor/editor_state.cpp
    src/editor/editor_ui.cpp
    src/editor/asset_browser.cpp
    src/editor/undo_redo.cpp
    src/editor/debug_render.cpp
)

# Level sources
set(LEVEL_SOURCES
    src/level/level_data.cpp
    src/level/level_loader.cpp
    src/level/level_saver.cpp
    src/level/world_graph.cpp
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
)

# Source files
set(SOURCES
    src/main.cpp
    src/rami.cpp
    src/game.cpp
    src/window.cpp
    src/vulkan.cpp
    src/entity.cpp
    src/camera.cpp
    src/math_util.cpp
    src/gltf_loader.cpp
    src/imgui_integration.cpp
    src/cartridge.cpp
    ${CORE_SOURCES}
    ${SYSTEM_SOURCES}
    ${SCRIPT_SOURCES}
    ${EDITOR_SOURCES}
    ${LEVEL_SOURCES}
    ${CARTRIDGE_SOURCES}
    ${PLATFORM_SOURCES}
    ${CJSON_SOURCES}
    ${IMGUI_SOURCES}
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

# Find GLFW and Vulkan
find_package(glfw3 REQUIRED)
find_package(Vulkan REQUIRED)

# Platform-specific settings
if(APPLE)
    find_library(COCOA_LIBRARY Cocoa)
    target_compile_definitions(rami PRIVATE GL_SILENCE_DEPRECATION)
    target_link_libraries(rami PRIVATE glfw Vulkan::Vulkan ${COCOA_LIBRARY})
elseif(UNIX)
    target_link_libraries(rami PRIVATE glfw Vulkan::Vulkan)
elseif(WIN32)
    target_link_libraries(rami PRIVATE glfw Vulkan::Vulkan)
endif()

# Debug flags
if(DEBUG_TEST)
    target_compile_definitions(rami PRIVATE DEBUG_TEST)
endif()

if(DEBUG_INPUT)
    target_compile_definitions(rami PRIVATE DEBUG_INPUT)
endif()

if(DEBUG_SYSTEM)
    target_compile_definitions(rami PRIVATE DEBUG_SYSTEM)
endif()

# Compiler warnings
if(MSVC)
    target_compile_options(rami PRIVATE /W4)
else()
    target_compile_options(rami PRIVATE -Wall -Wextra)
endif()
