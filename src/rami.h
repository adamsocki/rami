#ifndef RAMI_H
#define RAMI_H

#include <stdio.h>
#include <stdlib.h>
#include <GLFW/glfw3.h>
#include "window.h"
#include "log.h"
#include "vulkan.h"
#include "entity.h"
#include "camera.h"
#include "cartridge.h"

struct Rami {
    struct Window myWindow;

    GLFWwindow* window;
    int windowWidth;
    int windowHeight;
    int shouldClose;
    
    float backgroundColor[3];
    
    double mouseX;
    double mouseY;
    int mouseButtonLeft;
    int mouseButtonRight;
    
    double deltaTime;
    double lastTime;

    struct VulkanContext* vulkanContext;
    struct EntityManager entityManager;
    struct Camera camera;
    struct CartridgeManager cartridgeManager;

    // ImGui integration
    int imguiInitialized;

    // Window resize handling
    int framebufferResized;
};

#ifdef __cplusplus
extern "C" {
#endif

extern struct Rami* rami;

void InitRami(int width, int height, const char* title);
void RamiUpdate();
void RamiCleanup();

// Game functions
void GameInit();
void GameUpdate();
void GameRender();
void GameInput();
void GameCleanup();

#ifdef __cplusplus
}
#endif

#endif
