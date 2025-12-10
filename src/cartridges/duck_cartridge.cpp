#include "duck_cartridge.h"
#include "../rami.h"
#include "../gltf_loader.h"
#include "../entity.h"
#include "imgui.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

// Duck cartridge state
struct OrbitData {
    float radius;
    float speed;
    float height;
    float angle;
    float color_tint[3];
};

#define MAX_SPAWNED_ENTITIES 200

struct DuckCartridgeState {
    struct GLTFModel duck_model;
    int model_loaded;

    struct EntityHandle spawned_entities[MAX_SPAWNED_ENTITIES];
    int spawned_count;

    struct OrbitData orbit_data[MAX_SPAWNED_ENTITIES];

    double last_spawn_time;
    const double spawn_cooldown;

    DuckCartridgeState() : spawn_cooldown(0.1) {}
};

// Forward declarations
static float RandomFloat(float min, float max);
static void SpawnOrbitingEntity(struct DuckCartridgeState* state);
static void ClearAllSpawned(struct DuckCartridgeState* state);
static struct DuckCartridgeState* GetState();

// Get state from current cartridge
static struct DuckCartridgeState* GetState() {
    struct Cartridge* cartridge = GetCurrentCartridge(&rami->cartridgeManager);
    if (!cartridge) return NULL;
    return (struct DuckCartridgeState*)cartridge->state;
}

// Duck cartridge lifecycle functions
static void DuckInit() {
    LOG_SYSTEM("DuckCartridge: Initializing...\n");

    // Allocate and initialize state
    struct DuckCartridgeState* state = (struct DuckCartridgeState*)malloc(sizeof(struct DuckCartridgeState));
    memset(state, 0, sizeof(struct DuckCartridgeState));

    // Initialize spawn_cooldown (can't use initializer list in C-style)
    *(double*)&state->spawn_cooldown = 0.1;

    // Load glTF model
    LOG_SYSTEM("DuckCartridge: Loading Duck model...\n");
    const char* modelPath = "../assets/models/Duck.glb";

    if (LoadGLTF(modelPath, &state->duck_model)) {
        LOG_SYSTEM("DuckCartridge: Duck model loaded successfully!\n");
        LOG_SYSTEM("  Meshes: %u\n", state->duck_model.mesh_count);
        LOG_SYSTEM("  Materials: %u\n", state->duck_model.material_count);
        LOG_SYSTEM("  Textures: %u\n", state->duck_model.texture_count);
        state->model_loaded = 1;
    } else {
        LOG_ERROR("DuckCartridge: Failed to load Duck model from %s\n", modelPath);
        LOG_ERROR("Download from: https://github.com/KhronosGroup/glTF-Sample-Models\n");
        state->model_loaded = 0;
    }

    state->spawned_count = 0;
    state->last_spawn_time = 0.0;

    // Store state in cartridge
    struct Cartridge* cartridge = GetCurrentCartridge(&rami->cartridgeManager);
    if (cartridge) {
        cartridge->state = state;
    }

    LOG_SYSTEM("DuckCartridge: Initialized\n");
}

static void DuckCleanup() {
    LOG_SYSTEM("DuckCartridge: Cleaning up...\n");

    struct DuckCartridgeState* state = GetState();
    if (!state) return;

    // Delete all spawned entities
    for (int i = 0; i < state->spawned_count; i++) {
        DeleteEntity(&rami->entityManager, state->spawned_entities[i]);
    }
    LOG_SYSTEM("DuckCartridge: Deleted %d entities\n", state->spawned_count);

    // Destroy glTF model (releases Vulkan resources)
    if (state->model_loaded) {
        LOG_SYSTEM("DuckCartridge: Destroying Duck model...\n");
        DestroyGLTFModel(&state->duck_model);
        FreeGLTFModel(&state->duck_model);
    }

    // Free state
    free(state);

    // Clear state pointer in cartridge
    struct Cartridge* cartridge = GetCurrentCartridge(&rami->cartridgeManager);
    if (cartridge) {
        cartridge->state = NULL;
    }

    LOG_SYSTEM("DuckCartridge: Cleanup complete\n");
}

static void DuckInput() {
    struct DuckCartridgeState* state = GetState();
    if (!state || !rami) return;

    // Left-click to spawn entity
    if (rami->mouseButtonLeft && state->model_loaded && state->spawned_count < MAX_SPAWNED_ENTITIES) {
        double currentTime = glfwGetTime();
        if (currentTime - state->last_spawn_time > state->spawn_cooldown) {
            SpawnOrbitingEntity(state);
            state->last_spawn_time = currentTime;
        }
    }

    // Right-click to clear all
    if (rami->mouseButtonRight) {
        ClearAllSpawned(state);
    }
}

static void DuckUpdate() {
    struct DuckCartridgeState* state = GetState();
    if (!state || !state->model_loaded) return;

    // Update orbital motion for all spawned entities
    for (int i = 0; i < state->spawned_count; i++) {
        struct GameObject* obj = GetGameObject(&rami->entityManager, state->spawned_entities[i]);
        if (obj) {
            // Update orbital angle
            state->orbit_data[i].angle += state->orbit_data[i].speed * rami->deltaTime;

            // Calculate orbital position
            obj->position.x = cosf(state->orbit_data[i].angle) * state->orbit_data[i].radius;
            obj->position.z = sinf(state->orbit_data[i].angle) * state->orbit_data[i].radius;
            obj->position.y = state->orbit_data[i].height;
        }
    }
}

static void DuckRender() {
    struct DuckCartridgeState* state = GetState();
    if (!state) return;

    // Set background color
    rami->backgroundColor[0] = 0.1f;
    rami->backgroundColor[1] = 0.5f;
    rami->backgroundColor[2] = 0.2f;

    // Duck info window
    if (rami->imguiInitialized) {
        ImGui::SetNextWindowPos(ImVec2(10, 120), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(300, 120), ImGuiCond_FirstUseEver);

        if (ImGui::Begin("Duck Orbital Demo")) {
            ImGui::Text("Spawned Ducks: %d / %d", state->spawned_count, MAX_SPAWNED_ENTITIES);
            ImGui::Text("FPS: %.1f", 1.0 / rami->deltaTime);
            ImGui::Separator();
            ImGui::Text("Left-click: Spawn duck");
            ImGui::Text("Right-click: Clear all");
        }
        ImGui::End();
    }
}

// Helper functions
static float RandomFloat(float min, float max) {
    return min + ((float)rand() / RAND_MAX) * (max - min);
}

static void SpawnOrbitingEntity(struct DuckCartridgeState* state) {
    if (!state || state->spawned_count >= MAX_SPAWNED_ENTITIES) {
        LOG_SYSTEM("DuckCartridge: Max entities reached (%d)\n", MAX_SPAWNED_ENTITIES);
        return;
    }

    // Create GameObject entity
    struct EntityHandle handle = AddEntity(&rami->entityManager, EntityType_GameObject);
    if (handle.indexInInfo == -1) {
        LOG_ERROR("DuckCartridge: Failed to create entity\n");
        return;
    }

    struct GameObject* obj = GetGameObject(&rami->entityManager, handle);
    if (!obj) {
        LOG_ERROR("DuckCartridge: Failed to get GameObject\n");
        return;
    }

    // Set up orbit parameters
    int index = state->spawned_count;
    state->orbit_data[index].radius = RandomFloat(3.0f, 8.0f);
    state->orbit_data[index].speed = RandomFloat(0.5f, 2.0f);
    state->orbit_data[index].height = RandomFloat(-2.0f, 2.0f);
    state->orbit_data[index].angle = RandomFloat(0.0f, 6.28318f);
    state->orbit_data[index].color_tint[0] = RandomFloat(0.7f, 1.0f);
    state->orbit_data[index].color_tint[1] = RandomFloat(0.7f, 1.0f);
    state->orbit_data[index].color_tint[2] = RandomFloat(0.7f, 1.0f);

    // Set initial position
    obj->position.x = cosf(state->orbit_data[index].angle) * state->orbit_data[index].radius;
    obj->position.z = sinf(state->orbit_data[index].angle) * state->orbit_data[index].radius;
    obj->position.y = state->orbit_data[index].height;

    // Zero velocity
    obj->velocity.vx = 0.0f;
    obj->velocity.vy = 0.0f;
    obj->velocity.vz = 0.0f;

    // Set render properties
    obj->render.r = state->orbit_data[index].color_tint[0];
    obj->render.g = state->orbit_data[index].color_tint[1];
    obj->render.b = state->orbit_data[index].color_tint[2];
    obj->render.a = 1.0f;
    obj->render.size = 0.03f;

    // Use first mesh and material from loaded model
    if (state->duck_model.mesh_count > 0) {
        obj->render.mesh_index = state->duck_model.mesh_indices[0];
    } else {
        obj->render.mesh_index = -1;
    }

    if (state->duck_model.material_count > 0) {
        obj->render.material_index = state->duck_model.material_indices[0];
    } else {
        obj->render.material_index = -1;
    }

    state->spawned_entities[index] = handle;
    state->spawned_count++;

    LOG_SYSTEM("DuckCartridge: Spawned duck %d (total: %d/%d)\n",
               index + 1, state->spawned_count, MAX_SPAWNED_ENTITIES);
}

static void ClearAllSpawned(struct DuckCartridgeState* state) {
    if (!state) return;

    for (int i = 0; i < state->spawned_count; i++) {
        DeleteEntity(&rami->entityManager, state->spawned_entities[i]);
    }
    LOG_SYSTEM("DuckCartridge: Cleared %d entities\n", state->spawned_count);
    state->spawned_count = 0;
}

// Registration function
void RegisterDuckCartridge(struct CartridgeManager* manager) {
    RegisterCartridge(manager,
                     "Duck Orbital Demo",
                     DuckInit,
                     DuckUpdate,
                     DuckRender,
                     DuckInput,
                     DuckCleanup);
    LOG_SYSTEM("DuckCartridge: Registered\n");
}
