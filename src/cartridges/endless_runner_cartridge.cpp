#define GL_SILENCE_DEPRECATION

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <GLFW/glfw3.h>

#include "imgui.h"
#include "endless_runner_cartridge.h"
#include "../endless_runner/endless_runner.h"
#include "../rami.h"
#include "../vulkan.h"

// Forward declarations
static void EndlessRunnerInit(void);
static void EndlessRunnerCleanup(void);
static void EndlessRunnerInput(void);
static void EndlessRunnerUpdate(void);
static void EndlessRunnerRender(void);
static void RenderGameUi(struct EndlessRunnerState* state);
static void InitGameState(struct EndlessRunnerState* state);
static void UpdateGameState(struct EndlessRunnerState* state, float dt);

struct EndlessRunnerState* GetERState(void) {
    if (!rami) return NULL;
    struct Cartridge* cartridge = GetCurrentCartridge(&rami->cartridgeManager);
    if (!cartridge) return NULL;
    return (struct EndlessRunnerState*)cartridge->state;
}

void RegisterEndlessRunnerCartridge(struct CartridgeManager* manager) {
    if (!manager) return;

    RegisterCartridge(manager,
                      "Endless Runner",
                      EndlessRunnerInit,
                      EndlessRunnerUpdate,
                      EndlessRunnerRender,
                      EndlessRunnerInput,
                      EndlessRunnerCleanup);
}

static void EndlessRunnerInit(void) {
    printf("Endless Runner: Initializing...\n");

    if (!rami) {
        fprintf(stderr, "Endless Runner: Rami not initialized\n");
        return;
    }

    struct EndlessRunnerState* state = (struct EndlessRunnerState*)malloc(sizeof(struct EndlessRunnerState));
    if (!state) {
        fprintf(stderr, "Endless Runner: Failed to allocate state\n");
        return;
    }
    memset(state, 0, sizeof(struct EndlessRunnerState));

    struct VulkanContext* vkContext = GetVulkanContext();
    if (!vkContext) {
        fprintf(stderr, "Endless Runner: Vulkan context not available\n");
        free(state);
        return;
    }

    InitGameState(state);
    PlayerInit(&state->player);
    TrackInit(state);

    state->cubeMeshIndex = vkContext->default_cube_mesh_index;
    state->initialized = 1;

    struct Cartridge* cartridge = GetCurrentCartridge(&rami->cartridgeManager);
    if (!cartridge) {
        fprintf(stderr, "Endless Runner: Failed to attach state to cartridge\n");
        free(state);
        return;
    }
    cartridge->state = state;

    printf("Endless Runner: Initialized\n");
}

static void EndlessRunnerCleanup(void) {
    printf("Endless Runner: Cleaning up...\n");

    struct EndlessRunnerState* state = GetERState();
    if (!state) return;

    state->initialized = 0;

    free(state);

    struct Cartridge* cartridge = GetCurrentCartridge(&rami->cartridgeManager);
    if (cartridge) {
        cartridge->state = NULL;
    }

    printf("Endless Runner: Cleanup complete\n");
}

static void EndlessRunnerInput(void) {
    struct EndlessRunnerState* state = GetERState();
    if (!state || !state->initialized || !rami) return;

    GLFWwindow* window = rami->window;
    if (!window) return;

    static int leftPressed = 0;
    static int rightPressed = 0;
    static int jumpPressed = 0;

    int left = glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS ||
               glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS;
    int right = glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS ||
                glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS;
    int jump = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS ||
               glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS ||
               glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS;

    if (left && !leftPressed) {
        PlayerMoveLeft(&state->player);
    }
    if (right && !rightPressed) {
        PlayerMoveRight(&state->player);
    }
    if (jump && !jumpPressed) {
        PlayerJump(&state->player);
    }

    leftPressed = left;
    rightPressed = right;
    jumpPressed = jump;
}

static void EndlessRunnerUpdate(void) {
    struct EndlessRunnerState* state = GetERState();
    if (!state || !state->initialized || !rami) return;

    float dt = (float)rami->deltaTime;
    if (dt <= 0.0f) return;

    if (state->game.phase == PHASE_PLAYING) {
        UpdateGameState(state, dt);
        PlayerUpdate(&state->player, state->game.speed, dt);
        TrackUpdate(state, dt);
    }
}

static void EndlessRunnerRender(void) {
    struct EndlessRunnerState* state = GetERState();
    if (!state || !state->initialized) return;

    BeginInstanceBatch();

    for (int i = 0; i < state->segmentCount; i++) {
        struct TrackSegment* seg = &state->segments[i];
        if (!seg->active) continue;

        mat4 model;
        Mat4Identity(model);
        Mat4Translate(model, 0.0f, -0.1f, seg->positionZ + ER_SEGMENT_LENGTH / 2.0f);
        Mat4Scale(model, ER_TRACK_WIDTH, 0.2f, ER_SEGMENT_LENGTH);

        float floorColor[4] = {0.1f, 0.1f, 0.15f, 1.0f};
        AddInstance(model, floorColor, state->cubeMeshIndex);
    }

    {
        mat4 model;
        Mat4Identity(model);
        Mat4Translate(model,
                      state->player.position[0],
                      state->player.position[1],
                      state->player.position[2]);
        Mat4Scale(model, 0.6f, ER_PLAYER_HEIGHT, 0.6f);

        float playerColor[4] = {0.2f, 0.8f, 1.0f, 1.0f};
        AddInstance(model, playerColor, state->cubeMeshIndex);
    }

    EndInstanceBatch();

    if (rami && rami->imguiInitialized) {
        RenderGameUi(state);
    }
}

static void RenderGameUi(struct EndlessRunnerState* state) {
    if (!state) return;

    ImGui::SetNextWindowPos(ImVec2(10, 10));
    ImGui::SetNextWindowSize(ImVec2(200, 0));
    ImGui::Begin("##GameStats", NULL,
                 ImGuiWindowFlags_NoTitleBar |
                 ImGuiWindowFlags_NoResize |
                 ImGuiWindowFlags_NoBackground);

    ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.96f, 1.0f), "SCORE: %d", state->game.score);
    ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.0f, 1.0f), "SPEED: %.1f", state->game.speed);
    ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "HIGH: %d", state->game.highScore);

    ImGui::End();
}

static void InitGameState(struct EndlessRunnerState* state) {
    if (!state) return;

    state->game.phase = PHASE_PLAYING;
    state->game.speed = ER_BASE_SPEED;
    state->game.speedMultiplier = 1.0f;
    state->game.distance = 0.0f;
    state->game.timeElapsed = 0.0f;
    state->game.timeSinceSpeedUp = 0.0f;
    state->game.score = 0;
    state->game.restartTimer = 0.0f;
}

static void UpdateGameState(struct EndlessRunnerState* state, float dt) {
    if (!state) return;
    if (state->game.phase != PHASE_PLAYING) return;

    state->game.timeElapsed += dt;
    state->game.distance += state->game.speed * dt;
    state->game.score = (int)state->game.distance;
}
