# Endless Runner - Complete Implementation Guide

> **Master Reference Document**
> This is the single source of truth for implementing the endless runner game.
> All other documents in this folder provide supplementary details.

---

## Table of Contents

1. [Project Overview](#1-project-overview)
2. [Prerequisites](#2-prerequisites)
3. [File Structure](#3-file-structure)
4. [Phase 1: Foundation](#4-phase-1-foundation)
5. [Phase 2: Core Gameplay](#5-phase-2-core-gameplay)
6. [Phase 3: Collision & Game State](#6-phase-3-collision--game-state)
7. [Phase 4: Graphics & Visual Design](#7-phase-4-graphics--visual-design)
8. [Phase 5: Post-Processing & Effects](#8-phase-5-post-processing--effects)
9. [Phase 6: Polish & Optimization](#9-phase-6-polish--optimization)
10. [Testing Checklist](#10-testing-checklist)
11. [Reference: Data Structures](#11-reference-data-structures)
12. [Reference: Constants](#12-reference-constants)

---

## 1. Project Overview

### Game Description
A 3D endless runner where the player runs along a track, avoiding obstacles by switching lanes and jumping. Features include:
- **3-lane track** with procedural generation
- **Obstacles** moving toward the player
- **Double jump** mechanic
- **Speed progression** (increases every 10 seconds)
- **High score** tracking
- **Synthwave visual aesthetic** with PBR materials, IBL, and bloom

### Target Performance
- 60 FPS with 10,000+ rendered instances
- < 16ms frame time
- < 100MB memory usage

### Visual Style
"Neon Synthwave" - dark environment with vibrant emissive accents (cyan, magenta, orange). Leverages PBR materials, IBL reflections, and emissive glow effects.

---

## 2. Prerequisites

### Engine Systems Used
- Cartridge system (`src/cartridges/`)
- Entity-Component system (`src/core/le_entity.h`, `src/core/component.h`)
- Physics/Collision system (`src/systems/physics_system.h`)
- Event system (`src/core/game_manager.h`)
- Vulkan renderer with instancing (`src/vulkan.h`)
- Light system with IBL (`src/systems/light_system.h`)
- ImGui integration

### Required Assets
Before starting, acquire or create:

| Asset | Source | Notes |
|-------|--------|-------|
| Sunset HDRI | [Poly Haven](https://polyhaven.com/a/belfast_sunset_puresky) | Download 2K HDR |
| Filament cmgen | [Filament Releases](https://github.com/google/filament/releases) | For IBL processing |

### Process HDRI to IBL
```bash
# Process the HDRI for IBL
./tools/build_ibl.sh path/to/sunset.hdr assets/env/synthwave
```

---

## 3. File Structure

Create the following file structure:

```
src/
├── cartridges/
│   ├── endless_runner_cartridge.h      # Header (already exists)
│   └── endless_runner_cartridge.cpp    # Main cartridge implementation
│
└── endless_runner/                      # NEW DIRECTORY
    ├── endless_runner.h                 # Main state structure
    ├── endless_runner_types.h           # Data type definitions
    ├── player_system.h
    ├── player_system.cpp
    ├── track_system.h
    ├── track_system.cpp
    ├── obstacle_system.h
    ├── obstacle_system.cpp
    ├── game_state.h
    ├── game_state.cpp
    ├── collision_handler.h
    ├── collision_handler.cpp
    ├── visual_effects.h
    ├── visual_effects.cpp
    └── er_utils.h

assets/
└── env/
    └── synthwave/                       # IBL assets (generated)
        ├── prefiltered.ktx
        ├── irradiance.ktx
        └── brdf_lut.ktx

shaders/
├── frag.glsl                            # Modify for bloom (Phase 5)
└── (existing shaders)
```

### Update CMakeLists.txt
```cmake
# Add to SOURCES list:
set(ENDLESS_RUNNER_SOURCES
    src/cartridges/endless_runner_cartridge.cpp
    src/endless_runner/player_system.cpp
    src/endless_runner/track_system.cpp
    src/endless_runner/obstacle_system.cpp
    src/endless_runner/game_state.cpp
    src/endless_runner/collision_handler.cpp
    src/endless_runner/visual_effects.cpp
)

list(APPEND SOURCES ${ENDLESS_RUNNER_SOURCES})
```

---

## 4. Phase 1: Foundation

### Step 1.1: Create Type Definitions

**File: `src/endless_runner/endless_runner_types.h`**
```c
#ifndef ENDLESS_RUNNER_TYPES_H
#define ENDLESS_RUNNER_TYPES_H

#include "../core/le_entity.h"
#include "../math_util.h"

// ============================================================================
// CONSTANTS
// ============================================================================

#define ER_LANE_COUNT           3
#define ER_LANE_WIDTH           2.5f
#define ER_TRACK_WIDTH          (ER_LANE_COUNT * ER_LANE_WIDTH)

#define ER_MAX_TRACK_SEGMENTS   64
#define ER_MAX_OBSTACLES        256
#define ER_SEGMENT_LENGTH       10.0f
#define ER_VISIBLE_DISTANCE     150.0f

#define ER_PLAYER_HEIGHT        1.0f
#define ER_GRAVITY              25.0f
#define ER_JUMP_FORCE           12.0f
#define ER_DOUBLE_JUMP_FORCE    10.0f
#define ER_LANE_CHANGE_SPEED    15.0f

#define ER_BASE_SPEED           15.0f
#define ER_MAX_SPEED            50.0f
#define ER_SPEED_INCREASE       0.08f
#define ER_SPEED_INTERVAL       10.0f

#define ER_OBSTACLE_SPAWN_CHANCE 0.4f
#define ER_RESTART_COOLDOWN     1.5f

// ============================================================================
// ENUMS
// ============================================================================

enum ObstacleType {
    Obstacle_LowBlock = 0,    // Jump over
    Obstacle_HighBlock,       // Slide under (future)
    Obstacle_FullBlock,       // Avoid by lane change
    Obstacle_COUNT
};

enum GamePhase {
    Phase_Playing = 0,
    Phase_GameOver,
    Phase_Restarting
};

// ============================================================================
// DATA STRUCTURES
// ============================================================================

struct PlayerData {
    float position[3];
    float velocity[3];
    int current_lane;           // 0, 1, 2 (left, center, right)
    int target_lane;
    int grounded;
    int can_double_jump;
    float lane_lerp;            // 0.0 to 1.0 for smooth lane change
};

struct TrackSegment {
    float position_z;
    int active;
    int has_obstacle[ER_LANE_COUNT];
    int obstacle_type[ER_LANE_COUNT];
};

struct ObstacleData {
    float position[3];
    int type;
    int lane;
    int active;
};

struct GameState {
    enum GamePhase phase;
    float speed;
    float speed_multiplier;
    float distance;
    float time_elapsed;
    float time_since_speed_up;
    int score;
    int high_score;
    float restart_timer;
};

struct VisualState {
    float fov_current;
    float fov_target;
    float emissive_pulse;
    float speed_lines_intensity;
    int32_t floor_material_id;
    int32_t obstacle_material_ids[Obstacle_COUNT];
    int32_t player_material_id;
    int32_t edge_material_id;
};

// ============================================================================
// MAIN STATE STRUCTURE
// ============================================================================

struct EndlessRunnerState {
    // Subsystems
    struct PlayerData player;
    struct GameState game;
    struct VisualState visuals;

    // Track segments (ring buffer)
    struct TrackSegment segments[ER_MAX_TRACK_SEGMENTS];
    int segment_count;
    float next_segment_z;

    // Obstacles (pool)
    struct ObstacleData obstacles[ER_MAX_OBSTACLES];
    int obstacle_count;

    // Rendering
    int32_t cube_mesh_index;

    // State
    int initialized;
};

#endif // ENDLESS_RUNNER_TYPES_H
```

### Step 1.2: Create Main Header

**File: `src/endless_runner/endless_runner.h`**
```c
#ifndef ENDLESS_RUNNER_H
#define ENDLESS_RUNNER_H

#include "endless_runner_types.h"
#include "../core/game_manager.h"

#ifdef __cplusplus
extern "C" {
#endif

// Global state accessor
struct EndlessRunnerState* GetERState(void);

// Subsystem headers (include after this)
#include "player_system.h"
#include "track_system.h"
#include "obstacle_system.h"
#include "game_state.h"
#include "collision_handler.h"
#include "visual_effects.h"
#include "er_utils.h"

#ifdef __cplusplus
}
#endif

#endif // ENDLESS_RUNNER_H
```

### Step 1.3: Create Utility Functions

**File: `src/endless_runner/er_utils.h`**
```c
#ifndef ER_UTILS_H
#define ER_UTILS_H

#include <stdlib.h>
#include <math.h>

static inline float er_random_float(float min, float max) {
    return min + (max - min) * ((float)rand() / (float)RAND_MAX);
}

static inline int er_random_int(int min, int max) {
    return min + rand() % (max - min + 1);
}

static inline float er_lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

static inline float er_clamp(float x, float min, float max) {
    if (x < min) return min;
    if (x > max) return max;
    return x;
}

static inline float er_smoothstep(float edge0, float edge1, float x) {
    float t = er_clamp((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

static inline float er_lane_x(int lane) {
    // Lane 0 = left, 1 = center, 2 = right
    // Center lane (1) is at x=0
    return (lane - 1) * ER_LANE_WIDTH;
}

#endif // ER_UTILS_H
```

### Step 1.4: Implement Player System

**File: `src/endless_runner/player_system.h`**
```c
#ifndef ER_PLAYER_SYSTEM_H
#define ER_PLAYER_SYSTEM_H

#include "endless_runner_types.h"

void PlayerInit(struct PlayerData* player);
void PlayerUpdate(struct PlayerData* player, float speed, float dt);
void PlayerMoveLeft(struct PlayerData* player);
void PlayerMoveRight(struct PlayerData* player);
void PlayerJump(struct PlayerData* player);
void PlayerReset(struct PlayerData* player);

#endif // ER_PLAYER_SYSTEM_H
```

**File: `src/endless_runner/player_system.cpp`**
```c
#include "player_system.h"
#include "er_utils.h"
#include <string.h>

void PlayerInit(struct PlayerData* player) {
    memset(player, 0, sizeof(struct PlayerData));
    player->current_lane = 1;  // Start in center
    player->target_lane = 1;
    player->grounded = 1;
    player->can_double_jump = 1;
    player->position[1] = ER_PLAYER_HEIGHT / 2.0f;
    player->lane_lerp = 1.0f;
}

void PlayerUpdate(struct PlayerData* player, float speed, float dt) {
    // Lane switching (smooth interpolation)
    if (player->current_lane != player->target_lane) {
        player->lane_lerp += ER_LANE_CHANGE_SPEED * dt / ER_LANE_WIDTH;
        if (player->lane_lerp >= 1.0f) {
            player->lane_lerp = 1.0f;
            player->current_lane = player->target_lane;
        }
    }

    // Calculate X position from lane
    float start_x = er_lane_x(player->current_lane);
    float target_x = er_lane_x(player->target_lane);
    if (player->current_lane != player->target_lane) {
        player->position[0] = er_lerp(start_x, target_x, player->lane_lerp);
    } else {
        player->position[0] = target_x;
    }

    // Gravity and jumping
    if (!player->grounded) {
        player->velocity[1] -= ER_GRAVITY * dt;
        player->position[1] += player->velocity[1] * dt;

        // Ground collision
        float ground_y = ER_PLAYER_HEIGHT / 2.0f;
        if (player->position[1] <= ground_y) {
            player->position[1] = ground_y;
            player->velocity[1] = 0.0f;
            player->grounded = 1;
            player->can_double_jump = 1;
        }
    }

    // Player Z is fixed at 0 (track moves toward player)
    player->position[2] = 0.0f;
}

void PlayerMoveLeft(struct PlayerData* player) {
    if (player->target_lane > 0 && player->lane_lerp >= 0.8f) {
        if (player->current_lane == player->target_lane) {
            player->target_lane--;
            player->lane_lerp = 0.0f;
        }
    }
}

void PlayerMoveRight(struct PlayerData* player) {
    if (player->target_lane < ER_LANE_COUNT - 1 && player->lane_lerp >= 0.8f) {
        if (player->current_lane == player->target_lane) {
            player->target_lane++;
            player->lane_lerp = 0.0f;
        }
    }
}

void PlayerJump(struct PlayerData* player) {
    if (player->grounded) {
        player->velocity[1] = ER_JUMP_FORCE;
        player->grounded = 0;
    } else if (player->can_double_jump) {
        player->velocity[1] = ER_DOUBLE_JUMP_FORCE;
        player->can_double_jump = 0;
    }
}

void PlayerReset(struct PlayerData* player) {
    PlayerInit(player);
}
```

### Step 1.5: Implement Track System

**File: `src/endless_runner/track_system.h`**
```c
#ifndef ER_TRACK_SYSTEM_H
#define ER_TRACK_SYSTEM_H

#include "endless_runner_types.h"

void TrackInit(struct EndlessRunnerState* state);
void TrackUpdate(struct EndlessRunnerState* state, float dt);
void TrackReset(struct EndlessRunnerState* state);
void TrackGenerateSegment(struct EndlessRunnerState* state);

#endif // ER_TRACK_SYSTEM_H
```

**File: `src/endless_runner/track_system.cpp`**
```c
#include "track_system.h"
#include "er_utils.h"
#include <string.h>

void TrackInit(struct EndlessRunnerState* state) {
    memset(state->segments, 0, sizeof(state->segments));
    state->segment_count = 0;
    state->next_segment_z = 0.0f;

    // Generate initial segments
    while (state->next_segment_z < ER_VISIBLE_DISTANCE) {
        TrackGenerateSegment(state);
    }
}

void TrackGenerateSegment(struct EndlessRunnerState* state) {
    if (state->segment_count >= ER_MAX_TRACK_SEGMENTS) {
        return;
    }

    struct TrackSegment* seg = &state->segments[state->segment_count];
    memset(seg, 0, sizeof(struct TrackSegment));

    seg->position_z = state->next_segment_z;
    seg->active = 1;

    // Don't spawn obstacles in first few segments
    if (state->next_segment_z > ER_SEGMENT_LENGTH * 3) {
        // Random obstacle generation
        float difficulty = er_clamp(state->game.speed_multiplier, 1.0f, 3.0f);
        float spawn_chance = ER_OBSTACLE_SPAWN_CHANCE * difficulty;

        for (int lane = 0; lane < ER_LANE_COUNT; lane++) {
            if (er_random_float(0.0f, 1.0f) < spawn_chance) {
                seg->has_obstacle[lane] = 1;
                seg->obstacle_type[lane] = er_random_int(0, Obstacle_COUNT - 1);
            }
        }

        // Ensure at least one lane is clear
        int all_blocked = 1;
        for (int lane = 0; lane < ER_LANE_COUNT; lane++) {
            if (!seg->has_obstacle[lane]) {
                all_blocked = 0;
                break;
            }
        }
        if (all_blocked) {
            int clear_lane = er_random_int(0, ER_LANE_COUNT - 1);
            seg->has_obstacle[clear_lane] = 0;
        }
    }

    state->segment_count++;
    state->next_segment_z += ER_SEGMENT_LENGTH;
}

void TrackUpdate(struct EndlessRunnerState* state, float dt) {
    float movement = state->game.speed * dt;

    // Move all segments toward player
    for (int i = 0; i < state->segment_count; i++) {
        state->segments[i].position_z -= movement;
    }
    state->next_segment_z -= movement;

    // Remove segments that passed the player
    int write = 0;
    for (int read = 0; read < state->segment_count; read++) {
        if (state->segments[read].position_z > -ER_SEGMENT_LENGTH * 2) {
            if (write != read) {
                state->segments[write] = state->segments[read];
            }
            write++;
        }
    }
    state->segment_count = write;

    // Generate new segments ahead
    while (state->next_segment_z < ER_VISIBLE_DISTANCE) {
        TrackGenerateSegment(state);
    }
}

void TrackReset(struct EndlessRunnerState* state) {
    TrackInit(state);
}
```

### Step 1.6: Implement Cartridge

**File: `src/cartridges/endless_runner_cartridge.cpp`**
```c
#include "endless_runner_cartridge.h"
#include "../endless_runner/endless_runner.h"
#include "../rami.h"
#include "../vulkan.h"
#include "../systems/light_system.h"
#include "../log.h"

#include <GLFW/glfw3.h>
#include <imgui.h>
#include <string.h>

// Global state
static struct EndlessRunnerState g_er_state;

struct EndlessRunnerState* GetERState(void) {
    return &g_er_state;
}

// Forward declarations
static void EndlessRunnerInit(void);
static void EndlessRunnerCleanup(void);
static void EndlessRunnerInput(void);
static void EndlessRunnerUpdate(void);
static void EndlessRunnerRender(void);

void RegisterEndlessRunnerCartridge(struct CartridgeManager* manager) {
    RegisterCartridge(manager,
                     "Endless Runner",
                     EndlessRunnerInit,
                     EndlessRunnerUpdate,
                     EndlessRunnerRender,
                     EndlessRunnerInput,
                     EndlessRunnerCleanup);
}

static void EndlessRunnerInit(void) {
    LOG_SYSTEM("Endless Runner: Initializing...");

    memset(&g_er_state, 0, sizeof(g_er_state));

    // Initialize subsystems
    PlayerInit(&g_er_state.player);
    GameStateInit(&g_er_state.game);
    TrackInit(&g_er_state);
    ObstacleInit(&g_er_state);
    VisualEffectsInit(&g_er_state);

    // Get mesh reference
    g_er_state.cube_mesh_index = rami->vulkan.default_cube_mesh_index;

    g_er_state.initialized = 1;
    LOG_SYSTEM("Endless Runner: Initialized");
}

static void EndlessRunnerCleanup(void) {
    LOG_SYSTEM("Endless Runner: Cleaning up...");
    VisualEffectsCleanup(&g_er_state);
    g_er_state.initialized = 0;
}

static void EndlessRunnerInput(void) {
    if (!g_er_state.initialized) return;

    GLFWwindow* window = rami->window;

    // Game phase handling
    if (g_er_state.game.phase == Phase_GameOver) {
        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS ||
            glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS) {
            GameStateRestart(&g_er_state);
        }
        return;
    }

    // Player controls
    static int left_pressed = 0;
    static int right_pressed = 0;
    static int jump_pressed = 0;

    int left = glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS ||
               glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS;
    int right = glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS ||
                glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS;
    int jump = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS ||
               glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS ||
               glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS;

    // Edge detection for lane changes
    if (left && !left_pressed) {
        PlayerMoveLeft(&g_er_state.player);
    }
    if (right && !right_pressed) {
        PlayerMoveRight(&g_er_state.player);
    }
    if (jump && !jump_pressed) {
        PlayerJump(&g_er_state.player);
    }

    left_pressed = left;
    right_pressed = right;
    jump_pressed = jump;
}

static void EndlessRunnerUpdate(void) {
    if (!g_er_state.initialized) return;

    float dt = rami->deltaTime;

    if (g_er_state.game.phase == Phase_Playing) {
        // Update game systems
        GameStateUpdate(&g_er_state.game, dt);
        PlayerUpdate(&g_er_state.player, g_er_state.game.speed, dt);
        TrackUpdate(&g_er_state, dt);
        ObstacleUpdate(&g_er_state, dt);

        // Check collisions
        CollisionCheck(&g_er_state);
    }

    // Update visuals (always, for transitions)
    VisualEffectsUpdate(&g_er_state, dt);
}

static void EndlessRunnerRender(void) {
    if (!g_er_state.initialized) return;

    // Render 3D scene
    BeginInstanceBatch();

    // Render track floor
    for (int i = 0; i < g_er_state.segment_count; i++) {
        struct TrackSegment* seg = &g_er_state.segments[i];
        if (!seg->active) continue;

        // Floor tile
        mat4 model;
        mat4_identity(model);
        mat4_translate(model, 0.0f, -0.1f, seg->position_z + ER_SEGMENT_LENGTH / 2.0f);
        mat4_scale(model, ER_TRACK_WIDTH, 0.2f, ER_SEGMENT_LENGTH);

        float floor_color[4] = {0.1f, 0.1f, 0.15f, 1.0f};
        AddInstance(model, floor_color, g_er_state.visuals.floor_material_id);
    }

    // Render obstacles
    for (int i = 0; i < g_er_state.obstacle_count; i++) {
        struct ObstacleData* obs = &g_er_state.obstacles[i];
        if (!obs->active) continue;

        mat4 model;
        mat4_identity(model);
        mat4_translate(model, obs->position[0], obs->position[1], obs->position[2]);

        float size = 0.8f;
        if (obs->type == Obstacle_FullBlock) size = 1.2f;
        mat4_scale(model, size, size, size);

        float obs_color[4] = {1.0f, 0.3f, 0.1f, 1.0f};
        int mat_id = g_er_state.visuals.obstacle_material_ids[obs->type];
        AddInstance(model, obs_color, mat_id);
    }

    // Render player
    {
        mat4 model;
        mat4_identity(model);
        mat4_translate(model,
                      g_er_state.player.position[0],
                      g_er_state.player.position[1],
                      g_er_state.player.position[2]);
        mat4_scale(model, 0.6f, ER_PLAYER_HEIGHT, 0.6f);

        float player_color[4] = {0.2f, 0.8f, 1.0f, 1.0f};
        AddInstance(model, player_color, g_er_state.visuals.player_material_id);
    }

    EndInstanceBatch();

    // Render UI
    RenderGameUI(&g_er_state);
}

// UI Rendering
static void RenderGameUI(struct EndlessRunnerState* state) {
    ImGui::SetNextWindowPos(ImVec2(10, 10));
    ImGui::SetNextWindowSize(ImVec2(200, 0));
    ImGui::Begin("##GameStats", NULL,
                 ImGuiWindowFlags_NoTitleBar |
                 ImGuiWindowFlags_NoResize |
                 ImGuiWindowFlags_NoBackground);

    ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.96f, 1.0f), "SCORE: %d", state->game.score);
    ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.0f, 1.0f), "SPEED: %.1f", state->game.speed);
    ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "HIGH: %d", state->game.high_score);

    ImGui::End();

    // Game Over overlay
    if (state->game.phase == Phase_GameOver) {
        ImVec2 center = ImVec2(ImGui::GetIO().DisplaySize.x * 0.5f,
                               ImGui::GetIO().DisplaySize.y * 0.5f);
        ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));

        ImGui::Begin("##GameOver", NULL,
                     ImGuiWindowFlags_NoTitleBar |
                     ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_AlwaysAutoResize);

        ImGui::TextColored(ImVec4(1.0f, 0.2f, 0.2f, 1.0f), "GAME OVER");
        ImGui::Separator();
        ImGui::Text("Score: %d", state->game.score);
        if (state->game.score >= state->game.high_score) {
            ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.0f, 1.0f), "NEW HIGH SCORE!");
        }
        ImGui::Text("High Score: %d", state->game.high_score);
        ImGui::Separator();
        ImGui::Text("Press SPACE to restart");

        ImGui::End();
    }
}
```

---

## 5. Phase 2: Core Gameplay

### Step 2.1: Implement Obstacle System

**File: `src/endless_runner/obstacle_system.h`**
```c
#ifndef ER_OBSTACLE_SYSTEM_H
#define ER_OBSTACLE_SYSTEM_H

#include "endless_runner_types.h"

void ObstacleInit(struct EndlessRunnerState* state);
void ObstacleUpdate(struct EndlessRunnerState* state, float dt);
void ObstacleSpawnFromSegment(struct EndlessRunnerState* state, struct TrackSegment* seg);
void ObstacleReset(struct EndlessRunnerState* state);

#endif // ER_OBSTACLE_SYSTEM_H
```

**File: `src/endless_runner/obstacle_system.cpp`**
```c
#include "obstacle_system.h"
#include "er_utils.h"
#include <string.h>

void ObstacleInit(struct EndlessRunnerState* state) {
    memset(state->obstacles, 0, sizeof(state->obstacles));
    state->obstacle_count = 0;

    // Spawn obstacles from initial track segments
    for (int i = 0; i < state->segment_count; i++) {
        ObstacleSpawnFromSegment(state, &state->segments[i]);
    }
}

void ObstacleSpawnFromSegment(struct EndlessRunnerState* state, struct TrackSegment* seg) {
    for (int lane = 0; lane < ER_LANE_COUNT; lane++) {
        if (!seg->has_obstacle[lane]) continue;
        if (state->obstacle_count >= ER_MAX_OBSTACLES) return;

        struct ObstacleData* obs = &state->obstacles[state->obstacle_count];
        obs->position[0] = er_lane_x(lane);
        obs->position[1] = 0.5f;  // Half height above ground
        obs->position[2] = seg->position_z + ER_SEGMENT_LENGTH / 2.0f;
        obs->type = seg->obstacle_type[lane];
        obs->lane = lane;
        obs->active = 1;

        state->obstacle_count++;

        // Mark as spawned so we don't respawn
        seg->has_obstacle[lane] = 0;
    }
}

void ObstacleUpdate(struct EndlessRunnerState* state, float dt) {
    float movement = state->game.speed * dt;

    // Move obstacles toward player
    for (int i = 0; i < state->obstacle_count; i++) {
        state->obstacles[i].position[2] -= movement;
    }

    // Remove obstacles that passed the player
    int write = 0;
    for (int read = 0; read < state->obstacle_count; read++) {
        if (state->obstacles[read].position[2] > -5.0f) {
            if (write != read) {
                state->obstacles[write] = state->obstacles[read];
            }
            write++;
        }
    }
    state->obstacle_count = write;

    // Spawn obstacles from new segments
    for (int i = 0; i < state->segment_count; i++) {
        ObstacleSpawnFromSegment(state, &state->segments[i]);
    }
}

void ObstacleReset(struct EndlessRunnerState* state) {
    ObstacleInit(state);
}
```

### Step 2.2: Implement Game State

**File: `src/endless_runner/game_state.h`**
```c
#ifndef ER_GAME_STATE_H
#define ER_GAME_STATE_H

#include "endless_runner_types.h"

void GameStateInit(struct GameState* game);
void GameStateUpdate(struct GameState* game, float dt);
void GameStateRestart(struct EndlessRunnerState* state);
void GameStateGameOver(struct EndlessRunnerState* state);

#endif // ER_GAME_STATE_H
```

**File: `src/endless_runner/game_state.cpp`**
```c
#include "game_state.h"
#include "endless_runner.h"
#include "er_utils.h"
#include <string.h>

void GameStateInit(struct GameState* game) {
    memset(game, 0, sizeof(struct GameState));
    game->phase = Phase_Playing;
    game->speed = ER_BASE_SPEED;
    game->speed_multiplier = 1.0f;
}

void GameStateUpdate(struct GameState* game, float dt) {
    if (game->phase != Phase_Playing) return;

    game->time_elapsed += dt;
    game->distance += game->speed * dt;
    game->score = (int)game->distance;

    // Speed progression
    game->time_since_speed_up += dt;
    if (game->time_since_speed_up >= ER_SPEED_INTERVAL) {
        game->time_since_speed_up = 0.0f;
        game->speed_multiplier += ER_SPEED_INCREASE;
        game->speed = er_clamp(ER_BASE_SPEED * game->speed_multiplier,
                               ER_BASE_SPEED, ER_MAX_SPEED);
    }
}

void GameStateGameOver(struct EndlessRunnerState* state) {
    state->game.phase = Phase_GameOver;

    // Update high score
    if (state->game.score > state->game.high_score) {
        state->game.high_score = state->game.score;
    }
}

void GameStateRestart(struct EndlessRunnerState* state) {
    PlayerReset(&state->player);
    GameStateInit(&state->game);
    state->game.high_score = state->game.high_score; // Preserve high score
    TrackReset(state);
    ObstacleReset(state);
}
```

---

## 6. Phase 3: Collision & Game State

### Step 3.1: Implement Collision Detection

**File: `src/endless_runner/collision_handler.h`**
```c
#ifndef ER_COLLISION_HANDLER_H
#define ER_COLLISION_HANDLER_H

#include "endless_runner_types.h"

void CollisionCheck(struct EndlessRunnerState* state);

#endif // ER_COLLISION_HANDLER_H
```

**File: `src/endless_runner/collision_handler.cpp`**
```c
#include "collision_handler.h"
#include "game_state.h"
#include "er_utils.h"
#include <math.h>

// Simple AABB collision
static int CheckAABB(float ax, float ay, float az, float aw, float ah, float ad,
                     float bx, float by, float bz, float bw, float bh, float bd) {
    return (fabsf(ax - bx) < (aw + bw) / 2.0f) &&
           (fabsf(ay - by) < (ah + bh) / 2.0f) &&
           (fabsf(az - bz) < (ad + bd) / 2.0f);
}

void CollisionCheck(struct EndlessRunnerState* state) {
    if (state->game.phase != Phase_Playing) return;

    struct PlayerData* player = &state->player;

    // Player hitbox (slightly smaller than visual)
    float pw = 0.5f;
    float ph = ER_PLAYER_HEIGHT * 0.9f;
    float pd = 0.5f;

    for (int i = 0; i < state->obstacle_count; i++) {
        struct ObstacleData* obs = &state->obstacles[i];
        if (!obs->active) continue;

        // Obstacle hitbox
        float ow = 0.7f;
        float oh = 0.9f;
        float od = 0.7f;

        if (CheckAABB(player->position[0], player->position[1], player->position[2],
                      pw, ph, pd,
                      obs->position[0], obs->position[1], obs->position[2],
                      ow, oh, od)) {
            GameStateGameOver(state);
            return;
        }
    }
}
```

---

## 7. Phase 4: Graphics & Visual Design

### Step 4.1: Implement Visual Effects System

**File: `src/endless_runner/visual_effects.h`**
```c
#ifndef ER_VISUAL_EFFECTS_H
#define ER_VISUAL_EFFECTS_H

#include "endless_runner_types.h"

void VisualEffectsInit(struct EndlessRunnerState* state);
void VisualEffectsUpdate(struct EndlessRunnerState* state, float dt);
void VisualEffectsCleanup(struct EndlessRunnerState* state);

#endif // ER_VISUAL_EFFECTS_H
```

**File: `src/endless_runner/visual_effects.cpp`**
```c
#include "visual_effects.h"
#include "../vulkan.h"
#include "../systems/light_system.h"
#include "er_utils.h"
#include <math.h>

// Color definitions (linear space)
static float COLOR_FLOOR[4] = {0.05f, 0.05f, 0.08f, 1.0f};
static float COLOR_FLOOR_EMISSIVE[3] = {0.0f, 0.1f, 0.1f};

static float COLOR_OBSTACLE_LOW[4] = {1.0f, 0.4f, 0.0f, 1.0f};
static float COLOR_OBSTACLE_HIGH[4] = {1.0f, 0.0f, 0.25f, 1.0f};
static float COLOR_OBSTACLE_FULL[4] = {1.0f, 0.0f, 0.0f, 1.0f};

static float COLOR_PLAYER[4] = {1.0f, 1.0f, 1.0f, 1.0f};
static float COLOR_PLAYER_EMISSIVE[3] = {0.2f, 0.8f, 0.9f};

static float COLOR_EDGE[4] = {1.0f, 0.0f, 1.0f, 1.0f};

void VisualEffectsInit(struct EndlessRunnerState* state) {
    struct VisualState* vis = &state->visuals;

    vis->fov_current = 60.0f;
    vis->fov_target = 60.0f;
    vis->emissive_pulse = 0.0f;
    vis->speed_lines_intensity = 0.0f;

    // Create PBR materials for game objects
    // Floor material - dark metallic with subtle cyan emissive
    vis->floor_material_id = CreatePBRMaterial(
        -1,  // base color texture (none, use factor)
        -1,  // metallic roughness texture
        -1,  // normal texture
        -1,  // occlusion texture
        -1   // emissive texture
    );
    if (vis->floor_material_id >= 0) {
        struct PBRMaterial* mat = &rami->vulkan.materials[vis->floor_material_id];
        mat->base_color_factor[0] = 0.08f;
        mat->base_color_factor[1] = 0.08f;
        mat->base_color_factor[2] = 0.12f;
        mat->base_color_factor[3] = 1.0f;
        mat->metallic_factor = 0.7f;
        mat->roughness_factor = 0.4f;
        mat->emissive_factor[0] = 0.0f;
        mat->emissive_factor[1] = 0.15f;
        mat->emissive_factor[2] = 0.15f;
    }

    // Obstacle materials with bright emissive
    const float* obs_colors[Obstacle_COUNT] = {
        COLOR_OBSTACLE_LOW,
        COLOR_OBSTACLE_HIGH,
        COLOR_OBSTACLE_FULL
    };
    float obs_emissive[Obstacle_COUNT][3] = {
        {2.0f, 0.6f, 0.0f},   // Orange glow
        {2.0f, 0.0f, 0.4f},   // Red-pink glow
        {2.5f, 0.0f, 0.0f}    // Red glow
    };

    for (int i = 0; i < Obstacle_COUNT; i++) {
        vis->obstacle_material_ids[i] = CreatePBRMaterial(-1, -1, -1, -1, -1);
        if (vis->obstacle_material_ids[i] >= 0) {
            struct PBRMaterial* mat = &rami->vulkan.materials[vis->obstacle_material_ids[i]];
            mat->base_color_factor[0] = obs_colors[i][0];
            mat->base_color_factor[1] = obs_colors[i][1];
            mat->base_color_factor[2] = obs_colors[i][2];
            mat->base_color_factor[3] = 1.0f;
            mat->metallic_factor = 0.85f;
            mat->roughness_factor = 0.15f;
            mat->emissive_factor[0] = obs_emissive[i][0];
            mat->emissive_factor[1] = obs_emissive[i][1];
            mat->emissive_factor[2] = obs_emissive[i][2];
        }
    }

    // Player material - white chrome with cyan emissive
    vis->player_material_id = CreatePBRMaterial(-1, -1, -1, -1, -1);
    if (vis->player_material_id >= 0) {
        struct PBRMaterial* mat = &rami->vulkan.materials[vis->player_material_id];
        mat->base_color_factor[0] = 1.0f;
        mat->base_color_factor[1] = 1.0f;
        mat->base_color_factor[2] = 1.0f;
        mat->base_color_factor[3] = 1.0f;
        mat->metallic_factor = 0.95f;
        mat->roughness_factor = 0.1f;
        mat->emissive_factor[0] = COLOR_PLAYER_EMISSIVE[0];
        mat->emissive_factor[1] = COLOR_PLAYER_EMISSIVE[1];
        mat->emissive_factor[2] = COLOR_PLAYER_EMISSIVE[2];
    }

    // Track edge material - magenta emissive
    vis->edge_material_id = CreatePBRMaterial(-1, -1, -1, -1, -1);
    if (vis->edge_material_id >= 0) {
        struct PBRMaterial* mat = &rami->vulkan.materials[vis->edge_material_id];
        mat->base_color_factor[0] = 1.0f;
        mat->base_color_factor[1] = 0.0f;
        mat->base_color_factor[2] = 1.0f;
        mat->base_color_factor[3] = 1.0f;
        mat->metallic_factor = 0.9f;
        mat->roughness_factor = 0.2f;
        mat->emissive_factor[0] = 2.0f;
        mat->emissive_factor[1] = 0.0f;
        mat->emissive_factor[2] = 2.0f;
    }

    // Configure lighting for synthwave aesthetic
    g_light_system.ambient_color[0] = 0.05f;
    g_light_system.ambient_color[1] = 0.02f;
    g_light_system.ambient_color[2] = 0.08f;
    g_light_system.ambient_intensity = 0.15f;

    g_light_system.ibl_intensity = 0.8f;
    g_light_system.ibl_diffuse_scale = 0.3f;
    g_light_system.ibl_specular_scale = 1.2f;
    g_light_system.emissive_multiplier = 1.5f;
    g_light_system.dirty = 1;

    // Load IBL environment (if available)
    SetEnvironmentPrefilteredFromDirectory("assets/env/synthwave");
}

void VisualEffectsUpdate(struct EndlessRunnerState* state, float dt) {
    struct VisualState* vis = &state->visuals;

    // Speed-based FOV
    float speed_factor = (state->game.speed - ER_BASE_SPEED) / (ER_MAX_SPEED - ER_BASE_SPEED);
    vis->fov_target = 60.0f + 15.0f * er_smoothstep(0.0f, 1.0f, speed_factor);
    vis->fov_current = er_lerp(vis->fov_current, vis->fov_target, dt * 3.0f);

    // Emissive pulse effect
    vis->emissive_pulse = sinf(state->game.time_elapsed * 2.0f) * 0.2f + 1.0f;

    // Update emissive multiplier based on speed
    float emissive_boost = 1.0f + speed_factor * 0.5f;
    g_light_system.emissive_multiplier = 1.5f * emissive_boost * vis->emissive_pulse;
    g_light_system.dirty = 1;

    // Speed lines intensity
    vis->speed_lines_intensity = er_smoothstep(0.3f, 0.8f, speed_factor);
}

void VisualEffectsCleanup(struct EndlessRunnerState* state) {
    // Materials are cleaned up by the Vulkan system
}
```

### Step 4.2: Configure IBL Environment

Before running, ensure IBL assets are generated:

```bash
# Download HDRI from Poly Haven (belfast_sunset_puresky_2k.hdr)
# Then process:
./tools/build_ibl.sh /path/to/belfast_sunset_puresky_2k.hdr assets/env/synthwave
```

---

## 8. Phase 5: Post-Processing & Effects

### Step 5.1: Add Bloom to Fragment Shader

**Modify: `shaders/frag.glsl`**

Add this simplified bloom approximation before the final output (around line 220):

```glsl
// === SIMPLIFIED BLOOM (add before final tonemapping) ===

// Calculate bloom contribution from bright areas
float bloom_threshold = 0.8;
vec3 bloom_color = vec3(0.0);

// Emissive always contributes to bloom
bloom_color += emissive * 0.4;

// Bright areas above threshold contribute
float brightness = dot(color, vec3(0.2126, 0.7152, 0.0722));
if (brightness > bloom_threshold) {
    vec3 excess = color * (brightness - bloom_threshold) / brightness;
    bloom_color += excess * 0.3;
}

// Soft bloom blend (fake blur by desaturating slightly)
float bloom_lum = dot(bloom_color, vec3(0.2126, 0.7152, 0.0722));
vec3 bloom_soft = mix(bloom_color, vec3(bloom_lum), 0.4);
color += bloom_soft * 0.5;

// === END BLOOM ===

// HDR tonemapping (Reinhard) - EXISTING CODE
color = color / (color + vec3(1.0));
```

**Recompile shaders:**
```bash
cd shaders && glslc -fshader-stage=fragment frag.glsl -o frag.spv
```

### Step 5.2: Add Lane Edge Rendering

Update the render loop in `endless_runner_cartridge.cpp` to add glowing lane edges:

```c
// In EndlessRunnerRender(), after floor tiles:

// Render track edge rails
for (int i = 0; i < g_er_state.segment_count; i++) {
    struct TrackSegment* seg = &g_er_state.segments[i];
    if (!seg->active) continue;

    float z = seg->position_z + ER_SEGMENT_LENGTH / 2.0f;

    // Left edge
    {
        mat4 model;
        mat4_identity(model);
        mat4_translate(model, -ER_TRACK_WIDTH / 2.0f - 0.1f, 0.3f, z);
        mat4_scale(model, 0.1f, 0.6f, ER_SEGMENT_LENGTH);

        float edge_color[4] = {1.0f, 0.0f, 1.0f, 1.0f};
        AddInstance(model, edge_color, g_er_state.visuals.edge_material_id);
    }

    // Right edge
    {
        mat4 model;
        mat4_identity(model);
        mat4_translate(model, ER_TRACK_WIDTH / 2.0f + 0.1f, 0.3f, z);
        mat4_scale(model, 0.1f, 0.6f, ER_SEGMENT_LENGTH);

        float edge_color[4] = {1.0f, 0.0f, 1.0f, 1.0f};
        AddInstance(model, edge_color, g_er_state.visuals.edge_material_id);
    }
}
```

---

## 9. Phase 6: Polish & Optimization

### Step 6.1: Performance Optimizations

**Object Culling:**
```c
// In ObstacleUpdate, skip obstacles too far away
if (obs->position[2] > ER_VISIBLE_DISTANCE + 10.0f) {
    // Don't render, but keep in array
    obs->active = 0;
}
```

**Distance-based Alpha:**
```c
// Fade obstacles at distance
float fade_start = ER_VISIBLE_DISTANCE * 0.6f;
float fade_end = ER_VISIBLE_DISTANCE;
float alpha = 1.0f - er_smoothstep(fade_start, fade_end, obs->position[2]);
obs_color[3] = alpha;
```

### Step 6.2: Add Screen Shake

```c
// In visual_effects.h, add to VisualState:
float screen_shake_intensity;
float screen_shake_timer;

// In collision_handler.cpp, when collision detected:
state->visuals.screen_shake_intensity = 0.3f;
state->visuals.screen_shake_timer = 0.2f;

// In visual_effects.cpp update:
if (vis->screen_shake_timer > 0.0f) {
    vis->screen_shake_timer -= dt;
    // Apply shake to camera offset in render
}
```

### Step 6.3: Audio Feedback (Optional)

If audio system is available:
- Jump sound on PlayerJump()
- Speed increase chime every 10 seconds
- Collision/game over sound
- Ambient synthwave music loop

---

## 10. Testing Checklist

### Gameplay Tests
- [ ] Player moves between lanes correctly
- [ ] Jump and double jump work
- [ ] Obstacles spawn and move toward player
- [ ] Collision detection triggers game over
- [ ] Score increases with distance
- [ ] Speed increases every 10 seconds
- [ ] Restart works correctly
- [ ] High score persists between runs

### Visual Tests
- [ ] Floor tiles render correctly
- [ ] Obstacles have correct colors per type
- [ ] Player has cyan emissive glow
- [ ] Track edges glow magenta
- [ ] IBL reflections visible on metallic surfaces
- [ ] Bloom effect visible on emissives
- [ ] FOV increases with speed
- [ ] UI displays correctly

### Performance Tests
- [ ] 60 FPS with 100+ track segments
- [ ] No memory leaks after multiple restarts
- [ ] Smooth frame times (no stuttering)

---

## 11. Reference: Data Structures

### Complete State Structure
```c
struct EndlessRunnerState {
    struct PlayerData player;
    struct GameState game;
    struct VisualState visuals;

    struct TrackSegment segments[ER_MAX_TRACK_SEGMENTS];
    int segment_count;
    float next_segment_z;

    struct ObstacleData obstacles[ER_MAX_OBSTACLES];
    int obstacle_count;

    int32_t cube_mesh_index;
    int initialized;
};
```

---

## 12. Reference: Constants

| Constant | Value | Description |
|----------|-------|-------------|
| ER_LANE_COUNT | 3 | Number of lanes |
| ER_LANE_WIDTH | 2.5f | Width of each lane |
| ER_SEGMENT_LENGTH | 10.0f | Length of each track segment |
| ER_VISIBLE_DISTANCE | 150.0f | How far ahead to generate |
| ER_BASE_SPEED | 15.0f | Starting speed |
| ER_MAX_SPEED | 50.0f | Maximum speed |
| ER_SPEED_INTERVAL | 10.0f | Seconds between speed increases |
| ER_JUMP_FORCE | 12.0f | Jump velocity |
| ER_DOUBLE_JUMP_FORCE | 10.0f | Double jump velocity |
| ER_GRAVITY | 25.0f | Gravity acceleration |

---

## Related Documents

- [Visual Design Details](endless_runner_visual_design.md) - Color palettes, material specs
- [IBL Asset Guide](endless_runner_ibl_assets.md) - HDRI sources and processing
- [Technical Specification](endless_runner_technical_spec.md) - Deep implementation details
- [File Structure](endless_runner_file_structure.md) - Complete file dependencies
