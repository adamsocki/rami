#!/bin/bash

set -e

echo "Building Rami project with CMake..."

compile_shaders() {
    if ! command -v glslc >/dev/null 2>&1; then
        echo "glslc not found in PATH. Install the Vulkan SDK or add glslc to PATH."
        exit 1
    fi

    shopt -s nullglob
    for src in shaders/*.vert shaders/*.frag shaders/*.glsl; do
        ext="${src##*.}"
        stage=""
        out=""

        if [ "$ext" = "vert" ]; then
            stage="vertex"
            out="${src}.spv"
        elif [ "$ext" = "frag" ]; then
            stage="fragment"
            out="${src}.spv"
        elif [ "$ext" = "glsl" ]; then
            base="$(basename "$src")"
            if [[ "$base" == *vert* ]]; then
                stage="vertex"
            elif [[ "$base" == *frag* ]]; then
                stage="fragment"
            else
                echo "Unknown shader stage for $src (expected name to contain vert or frag)"
                exit 1
            fi
            out="${src%.glsl}.spv"
        else
            continue
        fi

        if [ ! -f "$out" ] || [ "$src" -nt "$out" ]; then
            echo "Compiling shader: $src -> $out"
            glslc -fshader-stage="$stage" "$src" -o "$out"
        fi
    done
    shopt -u nullglob
}

# Compile shaders before configuring/building
compile_shaders

# Configure with CMake
cmake -S . -B build

# Build game logic library first
echo "Building game logic library..."
cmake --build build --target rami_game

# Build main executable
echo "Building engine..."
cmake --build build --target rami

echo "Build successful!"
echo "Running the application..."
./build/rami
