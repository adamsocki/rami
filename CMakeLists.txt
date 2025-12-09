cmake_minimum_required(VERSION 3.15)
project(rami VERSION 1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_C_STANDARD 99)

# Debug options
option(DEBUG_TEST "Enable test debug logging" OFF)
option(DEBUG_INPUT "Enable input debug logging" OFF)
option(DEBUG_SYSTEM "Enable system debug logging" OFF)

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
)

# Create executable
add_executable(rami ${SOURCES})

# Include external dependencies (cgltf, stb_image)
target_include_directories(rami PRIVATE ${CMAKE_SOURCE_DIR}/external)

# Find GLFW and Vulkan
find_package(glfw3 REQUIRED)
find_package(Vulkan REQUIRED)

# Platform-specific settings
if(APPLE)
    target_compile_definitions(rami PRIVATE GL_SILENCE_DEPRECATION)
    target_link_libraries(rami PRIVATE glfw Vulkan::Vulkan)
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
