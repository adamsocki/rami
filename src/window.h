#ifndef WINDOW_H
#define WINDOW_H

#include <GLFW/glfw3.h>

struct Window {
    GLFWwindow* window;
    int window_width;
    int window_height;
    
};


void InitWindow();

#endif
