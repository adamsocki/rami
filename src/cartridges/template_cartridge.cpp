/*
 * TEMPLATE CARTRIDGE
 *
 * This is a minimal template for creating new cartridges.
 * Copy this file and modify it to create your own game modes/demos.
 *
 * STEPS TO CREATE A NEW CARTRIDGE:
 * 1. Copy template_cartridge.cpp to your_cartridge.cpp
 * 2. Copy template_cartridge.h to your_cartridge.h
 * 3. Rename all "Template" references to your cartridge name
 * 4. Modify the state struct to hold your cartridge's data
 * 5. Implement the lifecycle functions (Init, Update, Render, Input, Cleanup)
 * 6. Add your_cartridge.cpp to CMakeLists.txt
 * 7. Register your cartridge in rami.cpp InitRami()
 */

#include "template_cartridge.h"
#include "../rami.h"
#include "../entity.h"
#include "../gltf_loader.h"
#include "imgui.h"
#include <stdlib.h>
#include <string.h>

// =============================================================================
// STATE DEFINITION
// =============================================================================

// Define your cartridge's state here
// This struct holds all data specific to your cartridge
struct TemplateCartridgeState {
    // Example: Track if we've initialized
    int initialized;

    // Example: Store a simple counter
    int frame_count;

    // Example: Model data (uncomment if you need to load glTF models)
    // struct GLTFModel model;
    // int model_loaded;

    // Example: Entity tracking (uncomment if you spawn entities)
    // struct EntityHandle entities[100];
    // int entity_count;

    // Add your own state variables here...
};

// =============================================================================
// HELPER FUNCTIONS
// =============================================================================

// Get the current cartridge's state
static struct TemplateCartridgeState* GetState() {
    struct Cartridge* cartridge = GetCurrentCartridge(&rami->cartridgeManager);
    if (!cartridge) return NULL;
    return (struct TemplateCartridgeState*)cartridge->state;
}

// Add your own helper functions here...
// Example: Random number generator, entity spawning, physics calculations, etc.

// =============================================================================
// LIFECYCLE FUNCTIONS
// =============================================================================

/*
 * INIT - Called when cartridge is loaded
 *
 * Use this to:
 * - Allocate and initialize your state struct
 * - Load glTF models and assets
 * - Create initial entities
 * - Set up any resources you need
 */
static void TemplateInit() {
    LOG_SYSTEM("TemplateCartridge: Initializing...\n");

    // Allocate state memory
    struct TemplateCartridgeState* state = (struct TemplateCartridgeState*)malloc(sizeof(struct TemplateCartridgeState));
    memset(state, 0, sizeof(struct TemplateCartridgeState));

    // Initialize your state variables
    state->initialized = 1;
    state->frame_count = 0;

    // Example: Load a glTF model (uncomment if needed)
    /*
    const char* modelPath = "../assets/models/YourModel.glb";
    if (LoadGLTF(modelPath, &state->model)) {
        LOG_SYSTEM("TemplateCartridge: Model loaded successfully\n");
        state->model_loaded = 1;
    } else {
        LOG_ERROR("TemplateCartridge: Failed to load model\n");
        state->model_loaded = 0;
    }
    */

    // Example: Create initial entities (uncomment if needed)
    /*
    state->entity_count = 0;
    struct EntityHandle entity = AddEntity(&rami->entityManager, EntityType_GameObject);
    if (entity.indexInInfo != -1) {
        struct GameObject* obj = GetGameObject(&rami->entityManager, entity);
        if (obj) {
            obj->position = (vec3){0.0f, 0.0f, 0.0f};
            obj->render.size = 1.0f;
            obj->render.r = 1.0f;
            obj->render.g = 1.0f;
            obj->render.b = 1.0f;
            obj->render.a = 1.0f;
            state->entities[state->entity_count++] = entity;
        }
    }
    */

    // Store state in cartridge
    struct Cartridge* cartridge = GetCurrentCartridge(&rami->cartridgeManager);
    if (cartridge) {
        cartridge->state = state;
    }

    LOG_SYSTEM("TemplateCartridge: Initialized\n");
}

/*
 * CLEANUP - Called when cartridge is unloaded
 *
 * Use this to:
 * - Delete all entities you created
 * - Destroy models and Vulkan resources
 * - Free allocated memory
 * - Clean up any resources
 */
static void TemplateCleanup() {
    LOG_SYSTEM("TemplateCartridge: Cleaning up...\n");

    struct TemplateCartridgeState* state = GetState();
    if (!state) return;

    // Example: Delete all entities (uncomment if you created entities)
    /*
    for (int i = 0; i < state->entity_count; i++) {
        DeleteEntity(&rami->entityManager, state->entities[i]);
    }
    LOG_SYSTEM("TemplateCartridge: Deleted %d entities\n", state->entity_count);
    */

    // Example: Destroy glTF model (uncomment if you loaded a model)
    /*
    if (state->model_loaded) {
        DestroyGLTFModel(&state->model);
        FreeGLTFModel(&state->model);
    }
    */

    // Free state memory
    free(state);

    // Clear state pointer in cartridge
    struct Cartridge* cartridge = GetCurrentCartridge(&rami->cartridgeManager);
    if (cartridge) {
        cartridge->state = NULL;
    }

    LOG_SYSTEM("TemplateCartridge: Cleanup complete\n");
}

/*
 * INPUT - Called each frame to handle input
 *
 * Use this to:
 * - Handle mouse clicks
 * - Handle keyboard input
 * - Spawn/delete entities based on input
 *
 * Note: This is only called when ImGui doesn't capture input
 */
static void TemplateInput() {
    struct TemplateCartridgeState* state = GetState();
    if (!state || !rami) return;

    // Example: Left-click to do something
    if (rami->mouseButtonLeft) {
        LOG_SYSTEM("TemplateCartridge: Left mouse button clicked\n");
        // Add your input handling here...
    }

    // Example: Right-click to do something else
    if (rami->mouseButtonRight) {
        LOG_SYSTEM("TemplateCartridge: Right mouse button clicked\n");
        // Add your input handling here...
    }

    // Example: Keyboard input
    // Note: You'll need to add keyboard state tracking to the Rami struct
    // or use GLFW directly: glfwGetKey(rami->window, GLFW_KEY_SPACE)
}

/*
 * UPDATE - Called each frame to update game logic
 *
 * Use this to:
 * - Update entity positions
 * - Run physics simulations
 * - Update animations
 * - Handle game logic
 *
 * Available timing: rami->deltaTime (seconds since last frame)
 */
static void TemplateUpdate() {
    struct TemplateCartridgeState* state = GetState();
    if (!state) return;

    // Increment frame counter
    state->frame_count++;

    // Example: Update entities (uncomment if you have entities)
    /*
    for (int i = 0; i < state->entity_count; i++) {
        struct GameObject* obj = GetGameObject(&rami->entityManager, state->entities[i]);
        if (obj) {
            // Update entity position, rotation, etc.
            obj->position.y += 0.5f * rami->deltaTime;  // Move up slowly
        }
    }
    */

    // Add your update logic here...
}

/*
 * RENDER - Called each frame to render UI and set visual state
 *
 * Use this to:
 * - Set background color
 * - Render ImGui windows
 * - Display debug information
 * - Show game UI
 *
 * Note: Actual 3D rendering happens automatically via the entity system
 */
static void TemplateRender() {
    struct TemplateCartridgeState* state = GetState();
    if (!state) return;

    // Set background color (RGB values 0.0 to 1.0)
    rami->backgroundColor[0] = 0.2f;  // Red
    rami->backgroundColor[1] = 0.2f;  // Green
    rami->backgroundColor[2] = 0.3f;  // Blue

    // Render ImGui window (if ImGui is initialized)
    if (rami->imguiInitialized) {
        ImGui::SetNextWindowPos(ImVec2(10, 120), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(300, 150), ImGuiCond_FirstUseEver);

        if (ImGui::Begin("Template Cartridge")) {
            ImGui::Text("Frame Count: %d", state->frame_count);
            ImGui::Text("FPS: %.1f", 1.0 / rami->deltaTime);
            ImGui::Separator();
            ImGui::Text("This is a template cartridge.");
            ImGui::Text("Modify this file to create");
            ImGui::Text("your own game mode!");

            // Add your own UI elements here...
            // ImGui::Button("Click me!");
            // ImGui::SliderFloat("Value", &some_value, 0.0f, 1.0f);
        }
        ImGui::End();
    }
}

// =============================================================================
// REGISTRATION
// =============================================================================

/*
 * REGISTER - Called once to register the cartridge with the manager
 *
 * Change the display name to describe your cartridge
 */
void RegisterTemplateCartridge(struct CartridgeManager* manager) {
    RegisterCartridge(manager,
                     "Template Cartridge",  // Change this name
                     TemplateInit,
                     TemplateUpdate,
                     TemplateRender,
                     TemplateInput,
                     TemplateCleanup);
    LOG_SYSTEM("TemplateCartridge: Registered\n");
}
