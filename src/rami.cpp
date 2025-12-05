#include "rami.h"
#include "window.h"

struct Rami* rami = NULL;

void InitRami(int width, int height, const char* title)
{
    rami = (struct Rami*)malloc(sizeof(struct Rami));
    if (!rami) {
        fprintf(stderr, "Failed to allocate Rami struct\n");
        return;
    }

    rami->myWindow = {};

    InitWindow();

    //rami->myWindow.window_height = height;
    
    
    rami->window_width = width;
    rami->window_height = height;
    rami->should_close = 0;
    rami->background_color[0] = 0.0f;
    rami->background_color[1] = 0.0f;
    rami->background_color[2] = 0.0f;
    rami->mouse_x = 0.0;
    rami->mouse_y = 0.0;
    rami->mouse_button_left = 0;
    rami->mouse_button_right = 0;
    rami->delta_time = 0.0;
    rami->last_time = 0.0;
    
    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW\n");
        free(rami);
        rami = NULL;
        return;
    }
    
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    
    rami->window = glfwCreateWindow(width, height, title, NULL, NULL);
    if (!rami->window) {
        fprintf(stderr, "Failed to create GLFW window\n");
        glfwTerminate();
        free(rami);
        rami = NULL;
        return;
    }
    
    glfwMakeContextCurrent(rami->window);
    glfwGetFramebufferSize(rami->window, &rami->window_width, &rami->window_height);
    
    rami->last_time = glfwGetTime();
}

void RamiUpdate() {
    if (!rami || !rami->window) return;

    double current_time = glfwGetTime();
    rami->delta_time = current_time - rami->last_time;
    rami->last_time = current_time;

    double prev_mouse_x = rami->mouse_x;
    double prev_mouse_y = rami->mouse_y;
    int prev_mouse_left = rami->mouse_button_left;
    int prev_mouse_right = rami->mouse_button_right;

    glfwGetCursorPos(rami->window, &rami->mouse_x, &rami->mouse_y);
    rami->mouse_button_left = glfwGetMouseButton(rami->window, GLFW_MOUSE_BUTTON_LEFT);
    rami->mouse_button_right = glfwGetMouseButton(rami->window, GLFW_MOUSE_BUTTON_RIGHT);

    if (rami->mouse_button_left == GLFW_PRESS && prev_mouse_left == GLFW_RELEASE) {
        LOG_INPUT("Left mouse button pressed at (%.0f, %.0f)\n", rami->mouse_x, rami->mouse_y);
    }
    if (rami->mouse_button_left == GLFW_RELEASE && prev_mouse_left == GLFW_PRESS) {
        LOG_INPUT("Left mouse button released at (%.0f, %.0f)\n", rami->mouse_x, rami->mouse_y);
    }

    if (rami->mouse_button_right == GLFW_PRESS && prev_mouse_right == GLFW_RELEASE) {
        LOG_INPUT("Right mouse button pressed at (%.0f, %.0f)\n", rami->mouse_x, rami->mouse_y);
    }
    if (rami->mouse_button_right == GLFW_RELEASE && prev_mouse_right == GLFW_PRESS) {
        LOG_INPUT("Right mouse button released at (%.0f, %.0f)\n", rami->mouse_x, rami->mouse_y);
    }

    rami->should_close = glfwWindowShouldClose(rami->window);
    
    glClearColor(rami->background_color[0], rami->background_color[1], rami->background_color[2], 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    
    glfwSwapBuffers(rami->window);
    glfwPollEvents();
}

void RamiCleanup() {
    if (rami) {
        if (rami->window) {
            glfwDestroyWindow(rami->window);
        }
        free(rami);
        rami = NULL;
    }
    glfwTerminate();
}
