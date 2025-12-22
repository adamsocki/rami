#include "rami.h"
#include "window.h"
#include "vulkan.h"
#include "imgui_integration.h"
#include "cartridges/duck_cartridge.h"
#include "cartridges/template_cartridge.h"
#include "cartridges/cube_garden_cartridge.h"
#include "cartridges/level_editor_cartridge.h"
#include "editor/editor_state.h"
#include "platform/file_dialog.h"

struct Rami* rami = NULL;

// Framebuffer resize callback
static void framebuffer_resize_callback(GLFWwindow* window, int width, int height) {
    (void)window;  // unused
    (void)width;   // unused - we'll get fresh dimensions when recreating
    (void)height;  // unused
    if (rami) {
        rami->framebufferResized = 1;
    }
}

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
    
    
    rami->windowWidth = width;
    rami->windowHeight = height;
    rami->shouldClose = 0;
    rami->backgroundColor[0] = 0.0f;
    rami->backgroundColor[1] = 0.0f;
    rami->backgroundColor[2] = 0.0f;
    rami->mouseX = 0.0;
    rami->mouseY = 0.0;
    rami->mouseButtonLeft = 0;
    rami->mouseButtonRight = 0;
    rami->deltaTime = 0.0;
    rami->lastTime = 0.0;
    rami->vulkanContext = NULL;
    rami->imguiInitialized = 0;
    rami->framebufferResized = 0;

    // Initialize entity manager
    LOG_SYSTEM("Initializing entity manager...\n");
    InitializeEntityManager(&rami->entityManager);
    LOG_SYSTEM("Entity manager initialized\n");

    // Initialize camera
    LOG_SYSTEM("Initializing camera...\n");
    InitCamera(&rami->camera, CameraType_Free);
    LOG_SYSTEM("Camera initialized\n");

    // Initialize cartridge manager
    LOG_SYSTEM("Initializing cartridge manager...\n");
    InitializeCartridgeManager(&rami->cartridgeManager);
    LOG_SYSTEM("Cartridge manager initialized\n");

    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW\n");
        free(rami);
        rami = NULL;
        return;
    }
    
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    
    rami->window = glfwCreateWindow(width, height, title, NULL, NULL);
    if (!rami->window) {
        fprintf(stderr, "Failed to create GLFW window\n");
        glfwTerminate();
        free(rami);
        rami = NULL;
        return;
    }
    
    glfwGetFramebufferSize(rami->window, &rami->windowWidth, &rami->windowHeight);
    
    // Register framebuffer resize callback
    glfwSetFramebufferSizeCallback(rami->window, framebuffer_resize_callback);
    
    if (!InitVulkan(rami->window, width, height)) {
        fprintf(stderr, "Failed to initialize Vulkan\n");
        glfwDestroyWindow(rami->window);
        glfwTerminate();
        free(rami);
        rami = NULL;
        return;
    }

    // Initialize ImGui
    if (InitImGui(rami->window, GetVulkanContext())) {
        rami->imguiInitialized = 1;
    } else {
        fprintf(stderr, "Failed to initialize ImGui\n");
    }

    // Register cartridges
    LOG_SYSTEM("Registering cartridges...\n");
    
    // Register Level Editor cartridge first (as the default)
    RegisterCartridge(&rami->cartridgeManager,
                     "Level Editor",
                     LevelEditorCartridgeInit,
                     LevelEditorCartridgeUpdate,
                     LevelEditorCartridgeRender,
                     LevelEditorCartridgeInput,
                     LevelEditorCartridgeCleanup);
    
    RegisterDuckCartridge(&rami->cartridgeManager);
    RegisterTemplateCartridge(&rami->cartridgeManager);
    RegisterCubeGardenCartridge(&rami->cartridgeManager);

    // Activate first cartridge
    if (rami->cartridgeManager.cartridge_count > 0) {
        LOG_SYSTEM("Activating first cartridge...\n");
        RequestCartridgeSwitch(&rami->cartridgeManager, 0);
    }

    rami->lastTime = glfwGetTime();
}

void RamiUpdate() {
    if (!rami || !rami->window) return;

    double currentTime = glfwGetTime();
    rami->deltaTime = currentTime - rami->lastTime;
    rami->lastTime = currentTime;

    double prevMouseX = rami->mouseX;
    double prevMouseY = rami->mouseY;
    int prevMouseLeft = rami->mouseButtonLeft;
    int prevMouseRight = rami->mouseButtonRight;

    glfwGetCursorPos(rami->window, &rami->mouseX, &rami->mouseY);
    rami->mouseButtonLeft = glfwGetMouseButton(rami->window, GLFW_MOUSE_BUTTON_LEFT);
    rami->mouseButtonRight = glfwGetMouseButton(rami->window, GLFW_MOUSE_BUTTON_RIGHT);

    if (rami->mouseButtonLeft == GLFW_PRESS && prevMouseLeft == GLFW_RELEASE) {
        LOG_INPUT("Left mouse button pressed at (%.0f, %.0f)\n", rami->mouseX, rami->mouseY);
    }
    if (rami->mouseButtonLeft == GLFW_RELEASE && prevMouseLeft == GLFW_PRESS) {
        LOG_INPUT("Left mouse button released at (%.0f, %.0f)\n", rami->mouseX, rami->mouseY);
    }

    if (rami->mouseButtonRight == GLFW_PRESS && prevMouseRight == GLFW_RELEASE) {
        LOG_INPUT("Right mouse button pressed at (%.0f, %.0f)\n", rami->mouseX, rami->mouseY);
    }
    if (rami->mouseButtonRight == GLFW_RELEASE && prevMouseRight == GLFW_PRESS) {
        LOG_INPUT("Right mouse button released at (%.0f, %.0f)\n", rami->mouseX, rami->mouseY);
    }

    if (glfwWindowShouldClose(rami->window)) {
        if (IsEditorActive() && g_editor_state.unsaved_changes) {
            if (!ShowConfirmDialog("Unsaved Changes", "You have unsaved changes. Exit without saving?")) {
                glfwSetWindowShouldClose(rami->window, GLFW_FALSE);
                rami->shouldClose = 0;
            } else {
                rami->shouldClose = 1;
            }
        } else {
            rami->shouldClose = 1;
        }
    } else {
        rami->shouldClose = 0;
    }

    // Begin ImGui frame
    if (rami->imguiInitialized) {
        BeginImGuiFrame();

        // Render cartridge UI
        RenderCartridgeUI(&rami->cartridgeManager);
    }

    // Check if ImGui wants to capture input
    int imgui_wants_mouse = rami->imguiInitialized ? ImGuiWantCaptureMouse() : 0;
    int imgui_wants_keyboard = rami->imguiInitialized ? ImGuiWantCaptureKeyboard() : 0;

    // Camera movement with WASD + QE (only if ImGui doesn't want keyboard input)
    if (!imgui_wants_keyboard) {
        int forward = glfwGetKey(rami->window, GLFW_KEY_W) == GLFW_PRESS;
        int backward = glfwGetKey(rami->window, GLFW_KEY_S) == GLFW_PRESS;
        int left = glfwGetKey(rami->window, GLFW_KEY_A) == GLFW_PRESS;
        int right = glfwGetKey(rami->window, GLFW_KEY_D) == GLFW_PRESS;
        int up = glfwGetKey(rami->window, GLFW_KEY_SPACE) == GLFW_PRESS ||
                 glfwGetKey(rami->window, GLFW_KEY_E) == GLFW_PRESS;
        int down = glfwGetKey(rami->window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
                   glfwGetKey(rami->window, GLFW_KEY_Q) == GLFW_PRESS;

        ProcessCameraMovement(&rami->camera, forward, backward, left, right, up, down, (float)rami->deltaTime);

        // Exit on ESC
        if (glfwGetKey(rami->window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(rami->window, GLFW_TRUE);
        }
    }

    // Process game input (only if ImGui doesn't want input)
    if (!imgui_wants_mouse && !imgui_wants_keyboard) {
        GameInput();
    }

    // Process cartridge switches (before game logic)
    ProcessCartridgeSwitch(&rami->cartridgeManager);

    // Update game logic
    GameUpdate();

    // Render game (this also calls GameInit on first run)
    GameRender();

    // End ImGui frame
    if (rami->imguiInitialized) {
        EndImGuiFrame();
    }

    // Handle window resize - update dimensions before drawing
    if (rami->framebufferResized) {
        int width = 0, height = 0;
        glfwGetFramebufferSize(rami->window, &width, &height);
        
        // Wait if window is minimized
        while (width == 0 || height == 0) {
            glfwGetFramebufferSize(rami->window, &width, &height);
            glfwWaitEvents();
        }
        
        rami->windowWidth = width;
        rami->windowHeight = height;
        rami->framebufferResized = 0;
        
        RecreateSwapchain();
    }

    DrawFrame();

    glfwPollEvents();
}

void RamiCleanup() {
    LOG_SYSTEM("Starting cleanup...\n");

    if (rami) {
        // Cleanup game resources first
        GameCleanup();

        // Cleanup ImGui (before Vulkan cleanup)
        if (rami->imguiInitialized) {
            CleanupImGui();
            rami->imguiInitialized = 0;
        }

        // Cleanup entity manager
        LOG_SYSTEM("Cleaning up entity manager...\n");
        CleanupEntityManager(&rami->entityManager);
        LOG_SYSTEM("Entity manager cleaned up\n");

        if (rami->window) {
            LOG_SYSTEM("Destroying window...\n");
            glfwDestroyWindow(rami->window);
        }
        LOG_SYSTEM("Freeing rami struct...\n");
        free(rami);
        rami = NULL;
    }

    LOG_SYSTEM("Cleaning up Vulkan...\n");
    CleanupVulkan();
    LOG_SYSTEM("Vulkan cleaned up\n");

    LOG_SYSTEM("Terminating GLFW...\n");
    glfwTerminate();
    LOG_SYSTEM("Cleanup complete\n");
}
