#!/bin/bash

set -e
echo "Building Rami project with CMake..."

# Configure with CMake
cmake -S . -B build

# Build the project
cmake --build build

echo "Build successful!"
echo "Running the application..."
./build/rami
