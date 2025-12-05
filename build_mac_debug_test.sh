#!/bin/bash

echo "Compiling Rami project (DEBUG BUILD)..."
gcc -g -O0 -Wall -DDEBUG_TEST \
    src/main.cpp src/rami.cpp src/game.c src/window.cpp \
    -o rami \
    -L$(brew --prefix glfw)/lib -lglfw -framework OpenGL

if [ $? -eq 0 ]; then
    echo "Debug compilation successful!"
    echo "Running the application..."
    ./rami
else
    echo "Compilation failed!"
    exit 1
fi
