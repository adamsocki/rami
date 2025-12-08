#!/bin/bash

BUILD_DIR="build"
BUILD_TYPE="Release"
DEBUG_FLAGS=""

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
