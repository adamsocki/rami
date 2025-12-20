#!/bin/bash

BUILD_DIR="build"
BUILD_TYPE="Release"
DEBUG_FLAGS=""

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
            if [ $? -ne 0 ]; then
                echo "Shader compilation failed: $src"
                exit 1
            fi
        fi
    done
    shopt -u nullglob
}

# Parse arguments
for arg in "$@"; do
    case $arg in
        debug)
            BUILD_TYPE="Debug"
            ;;
        test)
            DEBUG_FLAGS="$DEBUG_FLAGS -DDEBUG_TEST=ON"
            ;;
        input)
            DEBUG_FLAGS="$DEBUG_FLAGS -DDEBUG_INPUT=ON"
            ;;
        system)
            DEBUG_FLAGS="$DEBUG_FLAGS -DDEBUG_SYSTEM=ON"
            ;;
        clean)
            rm -rf $BUILD_DIR
            echo "Build directory cleaned"
            exit 0
            ;;
        *)
            echo "Unknown argument: $arg"
            echo "Usage: ./build.sh [debug] [test] [input] [system] [clean]"
            exit 1
            ;;
    esac
done

# Compile shaders before configuring/building
compile_shaders

# Create build directory
mkdir -p $BUILD_DIR
cd $BUILD_DIR

# Configure with CMake
echo "Configuring with CMake..."
cmake .. -DCMAKE_BUILD_TYPE=$BUILD_TYPE $DEBUG_FLAGS

if [ $? -ne 0 ]; then
    echo "CMake configuration failed!"
    exit 1
fi

# Build
echo "Building..."
cmake --build .

if [ $? -eq 0 ]; then
    echo "Build successful!"
    echo "Running application..."
    ./rami
else
    echo "Build failed!"
    exit 1
fi
