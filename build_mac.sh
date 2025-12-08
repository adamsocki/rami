#!/bin/bash

echo "Building Rami project with CMake..."

# Create build directory
mkdir -p build
cd build

# Configure with CMake
cmake ..

# Build the project
make

if [ $? -eq 0 ]; then
    echo "Build successful!"
    echo "Running the application..."
    ./rami
else
    echo "Build failed!"
    exit 1
fi