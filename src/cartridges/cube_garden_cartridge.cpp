/*
 * CUBE GARDEN CARTRIDGE
 *
 * An interactive demo where clicking spawns colorful cubes that pulse and animate.
 * Each cube grows and shrinks smoothly, creating a living garden of geometry.
 *
 * Controls:
 * - Left Click: Spawn a new cube at cursor position
 * - Right Click: Clear all cubes
 */

#include "cube_garden_cartridge.h"
#include "../rami.h"
#include "../entity.h"
#include "../camera.h"
#include "imgui.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

// =============================================================================
// STATE DEFINITION
// =============================================================================

#define MAX_CUBES 200

struct CubeData {
    float pulse_offset;     // Offset for sine wave animation
    float pulse_speed;      // Speed of pulsing animation
    float base_size;        // Base size of the cube
};

struct CubeGardenState {
    struct EntityHandle cube_entities[MAX_CUBES];
    struct CubeData cube_data[MAX_CUBES];
    int cube_count;

    double last_spawn_time;
    const double spawn_cooldown = 0.1;  // 100ms between spawns

    float time_elapsed;  // Total time for animations
};

// =============================================================================
// HELPER FUNCTIONS
// =============================================================================

static struct CubeGardenState* GetState() {
    struct Cartridge* cartridge = GetCurrentCartridge(&rami->cartridgeManager);
    if (!cartridge) return NULL;
    return (struct CubeGardenState*)cartridge->state;
}

// Simple random float between min and max
static float RandomFloat(float min, float max) {
    return min + (float)rand() / (float)RAND_MAX * (max - min);
}

// Convert screen coordinates to world position using camera ray
static void ScreenToWorld(double screenX, double screenY, float depth, vec3 out_pos) {
    // Simple conversion - place cubes on a plane in front of camera
    float* cam_pos = rami->camera.position;
    float* cam_forward = rami->camera.front;
    float* cam_right = rami->camera.right;
    float* cam_up = rami->camera.up;

    // Normalize screen coordinates to -1..1
    float ndcX = (float)(screenX / rami->windowWidth) * 2.0f - 1.0f;
    float ndcY = 1.0f - (float)(screenY / rami->windowHeight) * 2.0f;

    // Place at depth units in front of camera
    out_pos[0] = cam_pos[0] + cam_forward[0] * depth + cam_right[0] * ndcX * depth + cam_up[0] * ndcY * depth;
    out_pos[1] = cam_pos[1] + cam_forward[1] * depth + cam_right[1] * ndcX * depth + cam_up[1] * ndcY * depth;
    out_pos[2] = cam_pos[2] + cam_forward[2] * depth + cam_right[2] * ndcX * depth + cam_up[2] * ndcY * depth;
}

// =============================================================================
// LIFECYCLE FUNCTIONS
// =============================================================================

static void CubeGardenInit() {
    LOG_SYSTEM("CubeGardenCartridge: Initializing...\n");

    struct CubeGardenState* state = (struct CubeGardenState*)malloc(sizeof(struct CubeGardenState));
    memset(state, 0, sizeof(struct CubeGardenState));

    state->cube_count = 0;
    state->last_spawn_time = glfwGetTime();
    state->time_elapsed = 0.0f;

    // Store state in cartridge
    struct Cartridge* cartridge = GetCurrentCartridge(&rami->cartridgeManager);
    if (cartridge) {
        cartridge->state = state;
    }

    LOG_SYSTEM("CubeGardenCartridge: Initialized\n");
}

static void CubeGardenCleanup() {
    LOG_SYSTEM("CubeGardenCartridge: Cleaning up...\n");

    struct CubeGardenState* state = GetState();
    if (!state) return;

    // Delete all cube entities
    for (int i = 0; i < state->cube_count; i++) {
        DeleteEntity(&rami->entityManager, state->cube_entities[i]);
    }
    LOG_SYSTEM("CubeGardenCartridge: Deleted %d cubes\n", state->cube_count);

    // Free state memory
    free(state);

    // Clear state pointer
    struct Cartridge* cartridge = GetCurrentCartridge(&rami->cartridgeManager);
    if (cartridge) {
        cartridge->state = NULL;
    }

    LOG_SYSTEM("CubeGardenCartridge: Cleanup complete\n");
}

static void CubeGardenInput() {
    struct CubeGardenState* state = GetState();
    if (!state || !rami) return;

    double current_time = glfwGetTime();

    // Left-click to spawn cube
    if (rami->mouseButtonLeft == GLFW_PRESS &&
        (current_time - state->last_spawn_time) >= state->spawn_cooldown) {

        if (state->cube_count < MAX_CUBES) {
            // Create cube entity
            struct EntityHandle cube = AddEntity(&rami->entityManager, EntityType_GameObject);
            if (cube.indexInInfo != -1) {
                struct GameObject* obj = GetGameObject(&rami->entityManager, cube);
                if (obj) {
                    // Position cube in world space based on cursor
                    vec3 spawn_pos;
                    ScreenToWorld(rami->mouseX, rami->mouseY, 10.0f, spawn_pos);
                    obj->position.x = spawn_pos[0];
                    obj->position.y = spawn_pos[1];
                    obj->position.z = spawn_pos[2];

                    // Random color
                    obj->render.r = RandomFloat(0.3f, 1.0f);
                    obj->render.g = RandomFloat(0.3f, 1.0f);
                    obj->render.b = RandomFloat(0.3f, 1.0f);
                    obj->render.a = 1.0f;

                    // Base size
                    float base_size = RandomFloat(0.3f, 0.8f);
                    obj->render.size = base_size;

                    // Store entity and animation data
                    state->cube_entities[state->cube_count] = cube;
                    state->cube_data[state->cube_count].pulse_offset = RandomFloat(0.0f, 6.28f);  // Random phase
                    state->cube_data[state->cube_count].pulse_speed = RandomFloat(1.0f, 3.0f);
                    state->cube_data[state->cube_count].base_size = base_size;
                    state->cube_count++;

                    LOG_SYSTEM("CubeGardenCartridge: Spawned cube %d/%d\n", state->cube_count, MAX_CUBES);
                }
            }

            state->last_spawn_time = current_time;
        }
    }

    // Right-click to clear all cubes
    if (rami->mouseButtonRight == GLFW_PRESS) {
        for (int i = 0; i < state->cube_count; i++) {
            DeleteEntity(&rami->entityManager, state->cube_entities[i]);
        }
        LOG_SYSTEM("CubeGardenCartridge: Cleared %d cubes\n", state->cube_count);
        state->cube_count = 0;
    }
}

static void CubeGardenUpdate() {
    struct CubeGardenState* state = GetState();
    if (!state) return;

    // Update time for animations
    state->time_elapsed += (float)rami->deltaTime;

    // Update all cubes - pulse animation
    for (int i = 0; i < state->cube_count; i++) {
        struct GameObject* obj = GetGameObject(&rami->entityManager, state->cube_entities[i]);
        if (obj) {
            struct CubeData* data = &state->cube_data[i];

            // Pulsing size using sine wave
            float pulse = sinf(state->time_elapsed * data->pulse_speed + data->pulse_offset);
            obj->render.size = data->base_size + pulse * 0.2f;
        }
    }
}

static void CubeGardenRender() {
    struct CubeGardenState* state = GetState();
    if (!state) return;

    // Set background color - dark purple/blue gradient
    rami->backgroundColor[0] = 0.15f;
    rami->backgroundColor[1] = 0.12f;
    rami->backgroundColor[2] = 0.25f;

    // Render ImGui info window
    if (rami->imguiInitialized) {
        ImGui::SetNextWindowPos(ImVec2(10, 120), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(320, 180), ImGuiCond_FirstUseEver);

        if (ImGui::Begin("Cube Garden")) {
            ImGui::Text("Cube Garden Demo");
            ImGui::Separator();
            ImGui::Text("Cubes: %d / %d", state->cube_count, MAX_CUBES);
            ImGui::Text("FPS: %.1f", 1.0 / rami->deltaTime);
            ImGui::Separator();
            ImGui::TextColored(ImVec4(0.5f, 1.0f, 0.5f, 1.0f), "Controls:");
            ImGui::BulletText("Left Click: Spawn cube");
            ImGui::BulletText("Right Click: Clear all");
            ImGui::Separator();
            ImGui::TextWrapped("Watch the cubes pulse and grow in your interactive garden!");
        }
        ImGui::End();
    }
}

// =============================================================================
// REGISTRATION
// =============================================================================

void RegisterCubeGardenCartridge(struct CartridgeManager* manager) {
    RegisterCartridge(manager,
                     "Cube Garden",
                     CubeGardenInit,
                     CubeGardenUpdate,
                     CubeGardenRender,
                     CubeGardenInput,
                     CubeGardenCleanup);
    LOG_SYSTEM("CubeGardenCartridge: Registered\n");
}
