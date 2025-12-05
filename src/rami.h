#ifndef RAMI_H
#define RAMI_H

#define GL_SILENCE_DEPRECATION

#include <stdio.h>
#include <stdlib.h>
#include <GLFW/glfw3.h>
#include "window.h"
#include "log.h"

struct Rami {
    struct Window myWindow;

    GLFWwindow* window;
    int window_width;
    int window_height;
    int should_close;
    
    float background_color[3];
    
    double mouse_x;
    double mouse_y;
    int mouse_button_left;
    int mouse_button_right;
    
    double delta_time;
    double last_time;
};

extern struct Rami* rami;

void InitRami(int width, int height, const char* title);
void RamiUpdate();
void RamiCleanup();

#endif
