#!/bin/bash

echo "Compiling Rami project (DEBUG SYSTEM)..."
gcc -DDEBUG_SYSTEM src/main.c src/rami.c src/game.c -o rami -L$(brew --prefix glfw)/lib -lglfw -framework OpenGL

if [ $? -eq 0 ]; then
    echo "Compilation successful!"
    echo "Running the application..."
    ./rami
else
    echo "Compilation failed!"
    exit 1
fi
