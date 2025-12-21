# Endless Runner - Complete Implementation Guide

> **Master Reference Document**
> This is the single source of truth for implementing the endless runner game.
> All other documents in this folder provide supplementary details.
> Update this document with completion status of various tasks as they are completed.
> Provide a short next steps guide for the next developer to pick up where most resent work left off

## Implementation Status (Current)

- [x] Phase 1: Types (`endless_runner_types.h`), main header (`endless_runner.h`), utils (`er_utils.h`)
- [x] Phase 1: Player system (`player_system.h/.cpp`)
- [x] Phase 1: Track system (`track_system.h/.cpp`)
- [x] Phase 1: Cartridge skeleton (`endless_runner_cartridge.cpp`) with basic state/input/update/render
- [x] Phase 2: Obstacle system implementation (`obstacle_system.cpp`)
- [x] Phase 2: Game state implementation (`game_state.cpp`)
- [x] Phase 3: Collision implementation (`collision_handler.cpp`)
- [x] Phase 4: Visual effects implementation (`visual_effects.cpp`)

## Next Steps (Developer Handoff)

1. Add lane edge rendering and simplified bloom (`shaders/frag.glsl`) for the synthwave look.
2. Add game-over/restart UI prompt and restart cooldown feedback.
3. Tune obstacle sizes/spawn rules and collision volumes for fair gameplay.
4. Run the gameplay/visual/performance test checklists and update results.

## Session Handoff Checklist (Do Every Session)

1. Update **Implementation Status (Current)** with new completions.
2. Update **Next Steps (Developer Handoff)** based on what remains.
3. Update **Last Implemented Notes** with a brief summary and file list.
4. Update **Known Gaps / Risks** if anything is blocked or broken.

## Last Implemented Notes

- Summary: Implemented obstacle, game state, collision, and visual effects systems; added per-material cube meshes, wired update/render/restart flow, and refreshed guide status.
- Files: `src/endless_runner/obstacle_system.cpp`, `src/endless_runner/game_state.cpp`, `src/endless_runner/collision_handler.cpp`, `src/endless_runner/visual_effects.cpp`, `src/endless_runner/endless_runner_types.h`, `src/endless_runner/er_utils.h`, `src/cartridges/endless_runner_cartridge.cpp`, `CMakeLists.txt`, `plans/endless_runner/IMPLEMENTATION_GUIDE.md`.

## Known Gaps / Risks

- Phase 5 effects (bloom + lane edges) are still pending.
- Synthwave IBL assets must exist under `assets/env/synthwave` for full lighting.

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

Status: `endless_runner_types.h`, `endless_runner.h`, `er_utils.h`, `player_system.h/.cpp`, `track_system.h/.cpp`,
`obstacle_system.h`, `game_state.h`, `collision_handler.h`, `visual_effects.h`, and
`endless_runner_cartridge.cpp` are implemented. The `obstacle_system.cpp`, `game_state.cpp`,
`collision_handler.cpp`, and `visual_effects.cpp` implementations are now in place.

### Update CMakeLists.txt
```cmake
# Add to SOURCES list:
set(ENDLESS_RUNNER_SOURCES
    src/cartridges/endless_runner_cartridge.cpp
    src/endless_runner/obstacle_system.cpp
    src/endless_runner/game_state.cpp
    src/endless_runner/collision_handler.cpp
    src/endless_runner/visual_effects.cpp
    src/endless_runner/player_system.cpp
    src/endless_runner/track_system.cpp
)

list(APPEND SOURCES ${ENDLESS_RUNNER_SOURCES})
```
Keep `ENDLESS_RUNNER_SOURCES` in sync with the subsystem `.cpp` files as new ones are added.

---

## 4. Phase 1: Foundation

Status: Steps 1.1-1.6 are complete (cartridge wired to gameplay, collision, and visuals).

### Step 1.1: Create Type Definitions
Status: Done.

**File: `src/endless_runner/endless_runner_types.h`**
```c
#ifndef ENDLESS_RUNNER_TYPES_H
#define ENDLESS_RUNNER_TYPES_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// CONSTANTS
// ============================================================================

#define ER_LANE_COUNT 3
#define ER_LANE_WIDTH 2.5f
#define ER_TRACK_WIDTH (ER_LANE_COUNT * ER_LANE_WIDTH)

#define ER_MAX_TRACK_SEGMENTS 64
#define ER_MAX_OBSTACLES 256
#define ER_SEGMENT_LENGTH 10.0f
#define ER_VISIBLE_DISTANCE 150.0f

#define ER_PLAYER_HEIGHT 1.0f
#define ER_GRAVITY 25.0f
#define ER_JUMP_FORCE 12.0f
#define ER_DOUBLE_JUMP_FORCE 10.0f
#define ER_LANE_CHANGE_SPEED 15.0f

#define ER_BASE_SPEED 15.0f
#define ER_MAX_SPEED 50.0f
#define ER_SPEED_INCREASE 0.08f
#define ER_SPEED_INTERVAL 10.0f

#define ER_OBSTACLE_SPAWN_CHANCE 0.4f
#define ER_RESTART_COOLDOWN 1.5f

// ============================================================================
// ENUMS
// ============================================================================

enum ObstacleType {
    OBSTACLE_LOW_BLOCK = 0,
    OBSTACLE_HIGH_BLOCK,
    OBSTACLE_FULL_BLOCK,
    OBSTACLE_COUNT
};

enum GamePhase {
    PHASE_PLAYING = 0,
    PHASE_GAME_OVER,
    PHASE_RESTARTING
};

// ============================================================================
// DATA STRUCTURES
// ============================================================================

struct PlayerData {
    float position[3];
    float velocity[3];
    int currentLane;
    int targetLane;
    int grounded;
    int canDoubleJump;
    float laneLerp;
};

struct TrackSegment {
    float positionZ;
    int active;
    int hasObstacle[ER_LANE_COUNT];
    int obstacleType[ER_LANE_COUNT];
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
    float speedMultiplier;
    float distance;
    float timeElapsed;
    float timeSinceSpeedUp;
    int score;
    int highScore;
    float restartTimer;
};

struct VisualState {
    float fovCurrent;
    float fovTarget;
    float emissivePulse;
    float speedLinesIntensity;
    int32_t floorMaterialId;
    int32_t obstacleMaterialIds[OBSTACLE_COUNT];
    int32_t playerMaterialId;
    int32_t edgeMaterialId;
    int32_t floorMeshId;
    int32_t obstacleMeshIds[OBSTACLE_COUNT];
    int32_t playerMeshId;
    int32_t edgeMeshId;
};

// ============================================================================
// MAIN STATE STRUCTURE
// ============================================================================

struct EndlessRunnerState {
    struct PlayerData player;
    struct GameState game;
    struct VisualState visuals;

    struct TrackSegment segments[ER_MAX_TRACK_SEGMENTS];
    int segmentCount;
    float nextSegmentZ;

    struct ObstacleData obstacles[ER_MAX_OBSTACLES];
    int obstacleCount;

    int32_t cubeMeshIndex;

    int initialized;
};

#ifdef __cplusplus
}
#endif

#endif // ENDLESS_RUNNER_TYPES_H
```

### Step 1.2: Create Main Header
Status: Done.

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
Status: Done.

**File: `src/endless_runner/er_utils.h`**
```c
#ifndef ER_UTILS_H
#define ER_UTILS_H

#include <math.h>
#include <stdlib.h>

#include "endless_runner_types.h"

static inline float ErRandomFloat(float minValue, float maxValue) {
    return minValue + (maxValue - minValue) * ((float)rand() / (float)RAND_MAX);
}

static inline int ErRandomInt(int minValue, int maxValue) {
    return minValue + rand() % (maxValue - minValue + 1);
}

static inline float ErLerp(float a, float b, float t) {
    return a + (b - a) * t;
}

static inline float ErClamp(float value, float minValue, float maxValue) {
    if (value < minValue) return minValue;
    if (value > maxValue) return maxValue;
    return value;
}

static inline float ErSmoothStep(float edge0, float edge1, float value) {
    float t = ErClamp((value - edge0) / (edge1 - edge0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

static inline float ErLaneX(int lane) {
    return (float)(lane - 1) * ER_LANE_WIDTH;
}

static inline void ErGetObstacleDimensions(int type, float* width, float* height, float* depth) {
    float w = 0.8f;
    float h = 0.8f;
    float d = 0.8f;

    switch (type) {
        case OBSTACLE_LOW_BLOCK:
            h = 0.6f;
            break;
        case OBSTACLE_HIGH_BLOCK:
            h = 1.4f;
            break;
        case OBSTACLE_FULL_BLOCK:
            w = 1.0f;
            h = 1.0f;
            d = 1.0f;
            break;
        default:
            break;
    }

    if (width) *width = w;
    if (height) *height = h;
    if (depth) *depth = d;
}

#endif // ER_UTILS_H
```

### Step 1.4: Implement Player System
Status: Done.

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
    player->currentLane = 1;  // Start in center
    player->targetLane = 1;
    player->grounded = 1;
    player->canDoubleJump = 1;
    player->position[1] = ER_PLAYER_HEIGHT / 2.0f;
    player->laneLerp = 1.0f;
}

void PlayerUpdate(struct PlayerData* player, float speed, float dt) {
    // Lane switching (smooth interpolation)
    if (player->currentLane != player->targetLane) {
        player->laneLerp += ER_LANE_CHANGE_SPEED * dt / ER_LANE_WIDTH;
        if (player->laneLerp >= 1.0f) {
            player->laneLerp = 1.0f;
            player->currentLane = player->targetLane;
        }
    }

    // Calculate X position from lane
    float startX = ErLaneX(player->currentLane);
    float targetX = ErLaneX(player->targetLane);
    if (player->currentLane != player->targetLane) {
        player->position[0] = ErLerp(startX, targetX, player->laneLerp);
    } else {
        player->position[0] = targetX;
    }

    // Gravity and jumping
    if (!player->grounded) {
        player->velocity[1] -= ER_GRAVITY * dt;
        player->position[1] += player->velocity[1] * dt;

        // Ground collision
        float groundY = ER_PLAYER_HEIGHT / 2.0f;
        if (player->position[1] <= groundY) {
            player->position[1] = groundY;
            player->velocity[1] = 0.0f;
            player->grounded = 1;
            player->canDoubleJump = 1;
        }
    }

    // Player Z is fixed at 0 (track moves toward player)
    player->position[2] = 0.0f;
}

void PlayerMoveLeft(struct PlayerData* player) {
    if (player->targetLane > 0 && player->laneLerp >= 0.8f) {
        if (player->currentLane == player->targetLane) {
            player->targetLane--;
            player->laneLerp = 0.0f;
        }
    }
}

void PlayerMoveRight(struct PlayerData* player) {
    if (player->targetLane < ER_LANE_COUNT - 1 && player->laneLerp >= 0.8f) {
        if (player->currentLane == player->targetLane) {
            player->targetLane++;
            player->laneLerp = 0.0f;
        }
    }
}

void PlayerJump(struct PlayerData* player) {
    if (player->grounded) {
        player->velocity[1] = ER_JUMP_FORCE;
        player->grounded = 0;
    } else if (player->canDoubleJump) {
        player->velocity[1] = ER_DOUBLE_JUMP_FORCE;
        player->canDoubleJump = 0;
    }
}

void PlayerReset(struct PlayerData* player) {
    PlayerInit(player);
}
```

### Step 1.5: Implement Track System
Status: Done.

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
    state->segmentCount = 0;
    state->nextSegmentZ = 0.0f;

    // Generate initial segments
    while (state->nextSegmentZ < ER_VISIBLE_DISTANCE) {
        TrackGenerateSegment(state);
    }
}

void TrackGenerateSegment(struct EndlessRunnerState* state) {
    if (state->segmentCount >= ER_MAX_TRACK_SEGMENTS) {
        return;
    }

    struct TrackSegment* seg = &state->segments[state->segmentCount];
    memset(seg, 0, sizeof(struct TrackSegment));

    seg->positionZ = state->nextSegmentZ;
    seg->active = 1;

    // Don't spawn obstacles in first few segments
    if (state->nextSegmentZ > ER_SEGMENT_LENGTH * 3) {
        // Random obstacle generation
        float difficulty = ErClamp(state->game.speedMultiplier, 1.0f, 3.0f);
        float spawnChance = ER_OBSTACLE_SPAWN_CHANCE * difficulty;

        for (int lane = 0; lane < ER_LANE_COUNT; lane++) {
            if (ErRandomFloat(0.0f, 1.0f) < spawnChance) {
                seg->hasObstacle[lane] = 1;
                seg->obstacleType[lane] = ErRandomInt(0, OBSTACLE_COUNT - 1);
            }
        }

        // Ensure at least one lane is clear
        int allBlocked = 1;
        for (int lane = 0; lane < ER_LANE_COUNT; lane++) {
            if (!seg->hasObstacle[lane]) {
                allBlocked = 0;
                break;
            }
        }
        if (allBlocked) {
            int clearLane = ErRandomInt(0, ER_LANE_COUNT - 1);
            seg->hasObstacle[clearLane] = 0;
        }
    }

    state->segmentCount++;
    state->nextSegmentZ += ER_SEGMENT_LENGTH;
}

void TrackUpdate(struct EndlessRunnerState* state, float dt) {
    float movement = state->game.speed * dt;

    // Move all segments toward player
    for (int i = 0; i < state->segmentCount; i++) {
        state->segments[i].positionZ -= movement;
    }
    state->nextSegmentZ -= movement;

    // Remove segments that passed the player
    int write = 0;
    for (int read = 0; read < state->segmentCount; read++) {
        if (state->segments[read].positionZ > -ER_SEGMENT_LENGTH * 2) {
            if (write != read) {
                state->segments[write] = state->segments[read];
            }
            write++;
        }
    }
    state->segmentCount = write;

    // Generate new segments ahead
    while (state->nextSegmentZ < ER_VISIBLE_DISTANCE) {
        TrackGenerateSegment(state);
    }
}

void TrackReset(struct EndlessRunnerState* state) {
    TrackInit(state);
}
```

### Step 1.6: Implement Cartridge
Status: Done (cartridge wires gameplay, obstacles, collision, and visual effects).

**File: `src/cartridges/endless_runner_cartridge.cpp`**
```c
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

    GameStateInit(&state->game);
    PlayerInit(&state->player);
    TrackInit(state);
    ObstacleInit(state);
    VisualEffectsInit(state);

    (void)vkContext;
    state->cubeMeshIndex = -1;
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

    VisualEffectsCleanup(state);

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
    static int restartPressed = 0;

    int left = glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS ||
               glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS;
    int right = glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS ||
                glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS;
    int jump = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS ||
               glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS ||
               glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS;
    int restart = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS ||
                  glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS ||
                  glfwGetKey(window, GLFW_KEY_KP_ENTER) == GLFW_PRESS;

    if (state->game.phase == PHASE_PLAYING) {
        if (left && !leftPressed) {
            PlayerMoveLeft(&state->player);
        }
        if (right && !rightPressed) {
            PlayerMoveRight(&state->player);
        }
        if (jump && !jumpPressed) {
            PlayerJump(&state->player);
        }
    } else if (state->game.phase == PHASE_GAME_OVER) {
        if (restart && !restartPressed && state->game.restartTimer <= 0.0f) {
            GameStateRestart(state);
        }
    }

    leftPressed = left;
    rightPressed = right;
    jumpPressed = jump;
    restartPressed = restart;
}

static void EndlessRunnerUpdate(void) {
    struct EndlessRunnerState* state = GetERState();
    if (!state || !state->initialized || !rami) return;

    float dt = (float)rami->deltaTime;
    if (dt <= 0.0f) return;

    GameStateUpdate(&state->game, dt);

    if (state->game.phase == PHASE_PLAYING) {
        PlayerUpdate(&state->player, state->game.speed, dt);
        TrackUpdate(state, dt);
        ObstacleUpdate(state, dt);
        CollisionCheck(state);
    }

    VisualEffectsUpdate(state, dt);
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
        int32_t floorMeshId = state->visuals.floorMeshId >= 0 ? state->visuals.floorMeshId : state->cubeMeshIndex;
        AddInstance(model, floorColor, floorMeshId);
    }

    for (int i = 0; i < state->obstacleCount; i++) {
        struct ObstacleData* obs = &state->obstacles[i];
        if (!obs->active) continue;

        float width = 0.8f;
        float height = 0.8f;
        float depth = 0.8f;
        ErGetObstacleDimensions(obs->type, &width, &height, &depth);

        mat4 model;
        Mat4Identity(model);
        Mat4Translate(model, obs->position[0], obs->position[1], obs->position[2]);
        Mat4Scale(model, width, height, depth);

        float obsColor[4] = {1.0f, 0.4f, 0.0f, 1.0f};
        if (obs->type == OBSTACLE_HIGH_BLOCK) {
            obsColor[0] = 1.0f;
            obsColor[1] = 0.0f;
            obsColor[2] = 0.25f;
        } else if (obs->type == OBSTACLE_FULL_BLOCK) {
            obsColor[0] = 1.0f;
            obsColor[1] = 0.0f;
            obsColor[2] = 0.0f;
        }

        int32_t obstacleMeshId = state->cubeMeshIndex;
        if (obs->type >= 0 && obs->type < OBSTACLE_COUNT &&
            state->visuals.obstacleMeshIds[obs->type] >= 0) {
            obstacleMeshId = state->visuals.obstacleMeshIds[obs->type];
        }
        AddInstance(model, obsColor, obstacleMeshId);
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
        int32_t playerMeshId = state->visuals.playerMeshId >= 0 ? state->visuals.playerMeshId : state->cubeMeshIndex;
        AddInstance(model, playerColor, playerMeshId);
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
```

---

## 5. Phase 2: Core Gameplay

### Step 2.1: Implement Obstacle System
Status: Done.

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
#include <string.h>

#include "obstacle_system.h"
#include "er_utils.h"

void ObstacleInit(struct EndlessRunnerState* state) {
    if (!state) return;

    memset(state->obstacles, 0, sizeof(state->obstacles));
    state->obstacleCount = 0;

    for (int i = 0; i < state->segmentCount; i++) {
        ObstacleSpawnFromSegment(state, &state->segments[i]);
    }
}

void ObstacleSpawnFromSegment(struct EndlessRunnerState* state, struct TrackSegment* seg) {
    if (!state || !seg) return;

    for (int lane = 0; lane < ER_LANE_COUNT; lane++) {
        if (!seg->hasObstacle[lane]) continue;
        if (state->obstacleCount >= ER_MAX_OBSTACLES) return;

        struct ObstacleData* obs = &state->obstacles[state->obstacleCount];
        float height = 0.8f;

        ErGetObstacleDimensions(seg->obstacleType[lane], NULL, &height, NULL);

        obs->position[0] = ErLaneX(lane);
        obs->position[1] = height * 0.5f;
        obs->position[2] = seg->positionZ + ER_SEGMENT_LENGTH * 0.5f;
        obs->type = seg->obstacleType[lane];
        obs->lane = lane;
        obs->active = 1;

        state->obstacleCount++;

        seg->hasObstacle[lane] = 0;
    }
}

void ObstacleUpdate(struct EndlessRunnerState* state, float dt) {
    if (!state) return;
    if (dt <= 0.0f) return;

    float movement = state->game.speed * dt;

    for (int i = 0; i < state->obstacleCount; i++) {
        state->obstacles[i].position[2] -= movement;
    }

    int write = 0;
    for (int read = 0; read < state->obstacleCount; read++) {
        if (state->obstacles[read].position[2] > -5.0f) {
            if (write != read) {
                state->obstacles[write] = state->obstacles[read];
            }
            write++;
        }
    }
    state->obstacleCount = write;

    for (int i = 0; i < state->segmentCount; i++) {
        ObstacleSpawnFromSegment(state, &state->segments[i]);
    }
}

void ObstacleReset(struct EndlessRunnerState* state) {
    if (!state) return;
    ObstacleInit(state);
}
```

### Step 2.2: Implement Game State
Status: Done.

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
#include <string.h>

#include "game_state.h"
#include "endless_runner.h"
#include "er_utils.h"

void GameStateInit(struct GameState* game) {
    if (!game) return;

    memset(game, 0, sizeof(struct GameState));
    game->phase = PHASE_PLAYING;
    game->speed = ER_BASE_SPEED;
    game->speedMultiplier = 1.0f;
}

void GameStateUpdate(struct GameState* game, float dt) {
    if (!game) return;
    if (dt <= 0.0f) return;

    if (game->phase == PHASE_GAME_OVER || game->phase == PHASE_RESTARTING) {
        if (game->restartTimer > 0.0f) {
            game->restartTimer -= dt;
            if (game->restartTimer < 0.0f) {
                game->restartTimer = 0.0f;
            }
        }
        return;
    }

    if (game->phase != PHASE_PLAYING) return;

    game->timeElapsed += dt;
    game->distance += game->speed * dt;
    game->score = (int)game->distance;

    game->timeSinceSpeedUp += dt;
    if (game->timeSinceSpeedUp >= ER_SPEED_INTERVAL) {
        game->timeSinceSpeedUp = 0.0f;
        game->speedMultiplier += ER_SPEED_INCREASE;
        game->speed = ErClamp(ER_BASE_SPEED * game->speedMultiplier,
                              ER_BASE_SPEED, ER_MAX_SPEED);
    }
}

void GameStateGameOver(struct EndlessRunnerState* state) {
    if (!state) return;
    if (state->game.phase == PHASE_GAME_OVER) return;

    state->game.phase = PHASE_GAME_OVER;
    state->game.restartTimer = ER_RESTART_COOLDOWN;

    if (state->game.score > state->game.highScore) {
        state->game.highScore = state->game.score;
    }
}

void GameStateRestart(struct EndlessRunnerState* state) {
    if (!state) return;

    int highScore = state->game.highScore;
    GameStateInit(&state->game);
    state->game.highScore = highScore;

    PlayerReset(&state->player);
    TrackReset(state);
    ObstacleReset(state);
}
```

---

## 6. Phase 3: Collision & Game State

### Step 3.1: Implement Collision Detection
Status: Done.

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
#include <math.h>

#include "collision_handler.h"
#include "game_state.h"
#include "er_utils.h"

static int CheckAABB(float ax, float ay, float az, float aw, float ah, float ad,
                     float bx, float by, float bz, float bw, float bh, float bd) {
    return (fabsf(ax - bx) < (aw + bw) * 0.5f) &&
           (fabsf(ay - by) < (ah + bh) * 0.5f) &&
           (fabsf(az - bz) < (ad + bd) * 0.5f);
}

void CollisionCheck(struct EndlessRunnerState* state) {
    if (!state) return;
    if (state->game.phase != PHASE_PLAYING) return;

    struct PlayerData* player = &state->player;

    float pw = 0.6f;
    float ph = ER_PLAYER_HEIGHT * 0.9f;
    float pd = 0.6f;

    for (int i = 0; i < state->obstacleCount; i++) {
        struct ObstacleData* obs = &state->obstacles[i];
        if (!obs->active) continue;

        float ow = 0.8f;
        float oh = 0.8f;
        float od = 0.8f;

        ErGetObstacleDimensions(obs->type, &ow, &oh, &od);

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
Status: Done.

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
#include <math.h>
#include <stdint.h>
#include <stdio.h>

#include "visual_effects.h"
#include "er_utils.h"
#include "../vulkan.h"
#include "../systems/light_system.h"
#include "../rami.h"

static const struct Vertex ER_CUBE_VERTICES[] = {
    {{-0.5f, -0.5f, -0.5f}, { 0.0f,  0.0f, -1.0f}, { 1.0f, 0.0f, 0.0f, -1.0f}, {0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}},
    {{ 0.5f, -0.5f, -0.5f}, { 0.0f,  0.0f, -1.0f}, { 1.0f, 0.0f, 0.0f, -1.0f}, {1.0f, 0.0f}, {1.0f, 1.0f, 1.0f}},
    {{ 0.5f,  0.5f, -0.5f}, { 0.0f,  0.0f, -1.0f}, { 1.0f, 0.0f, 0.0f, -1.0f}, {1.0f, 1.0f}, {1.0f, 1.0f, 1.0f}},
    {{-0.5f,  0.5f, -0.5f}, { 0.0f,  0.0f, -1.0f}, { 1.0f, 0.0f, 0.0f, -1.0f}, {0.0f, 1.0f}, {1.0f, 1.0f, 1.0f}},
    {{-0.5f, -0.5f,  0.5f}, { 0.0f,  0.0f,  1.0f}, { 1.0f, 0.0f, 0.0f,  1.0f}, {0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}},
    {{ 0.5f, -0.5f,  0.5f}, { 0.0f,  0.0f,  1.0f}, { 1.0f, 0.0f, 0.0f,  1.0f}, {1.0f, 0.0f}, {1.0f, 1.0f, 1.0f}},
    {{ 0.5f,  0.5f,  0.5f}, { 0.0f,  0.0f,  1.0f}, { 1.0f, 0.0f, 0.0f,  1.0f}, {1.0f, 1.0f}, {1.0f, 1.0f, 1.0f}},
    {{-0.5f,  0.5f,  0.5f}, { 0.0f,  0.0f,  1.0f}, { 1.0f, 0.0f, 0.0f,  1.0f}, {0.0f, 1.0f}, {1.0f, 1.0f, 1.0f}},
    {{-0.5f, -0.5f, -0.5f}, {-1.0f,  0.0f,  0.0f}, { 0.0f, 0.0f, 1.0f,  1.0f}, {0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}},
    {{-0.5f, -0.5f,  0.5f}, {-1.0f,  0.0f,  0.0f}, { 0.0f, 0.0f, 1.0f,  1.0f}, {1.0f, 0.0f}, {1.0f, 1.0f, 1.0f}},
    {{-0.5f,  0.5f,  0.5f}, {-1.0f,  0.0f,  0.0f}, { 0.0f, 0.0f, 1.0f,  1.0f}, {1.0f, 1.0f}, {1.0f, 1.0f, 1.0f}},
    {{-0.5f,  0.5f, -0.5f}, {-1.0f,  0.0f,  0.0f}, { 0.0f, 0.0f, 1.0f,  1.0f}, {0.0f, 1.0f}, {1.0f, 1.0f, 1.0f}},
    {{ 0.5f, -0.5f, -0.5f}, { 1.0f,  0.0f,  0.0f}, { 0.0f, 0.0f, 1.0f, -1.0f}, {0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}},
    {{ 0.5f, -0.5f,  0.5f}, { 1.0f,  0.0f,  0.0f}, { 0.0f, 0.0f, 1.0f, -1.0f}, {1.0f, 0.0f}, {1.0f, 1.0f, 1.0f}},
    {{ 0.5f,  0.5f,  0.5f}, { 1.0f,  0.0f,  0.0f}, { 0.0f, 0.0f, 1.0f, -1.0f}, {1.0f, 1.0f}, {1.0f, 1.0f, 1.0f}},
    {{ 0.5f,  0.5f, -0.5f}, { 1.0f,  0.0f,  0.0f}, { 0.0f, 0.0f, 1.0f, -1.0f}, {0.0f, 1.0f}, {1.0f, 1.0f, 1.0f}},
    {{-0.5f, -0.5f, -0.5f}, { 0.0f, -1.0f,  0.0f}, { 1.0f, 0.0f, 0.0f,  1.0f}, {0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}},
    {{ 0.5f, -0.5f, -0.5f}, { 0.0f, -1.0f,  0.0f}, { 1.0f, 0.0f, 0.0f,  1.0f}, {1.0f, 0.0f}, {1.0f, 1.0f, 1.0f}},
    {{ 0.5f, -0.5f,  0.5f}, { 0.0f, -1.0f,  0.0f}, { 1.0f, 0.0f, 0.0f,  1.0f}, {1.0f, 1.0f}, {1.0f, 1.0f, 1.0f}},
    {{-0.5f, -0.5f,  0.5f}, { 0.0f, -1.0f,  0.0f}, { 1.0f, 0.0f, 0.0f,  1.0f}, {0.0f, 1.0f}, {1.0f, 1.0f, 1.0f}},
    {{-0.5f,  0.5f, -0.5f}, { 0.0f,  1.0f,  0.0f}, { 1.0f, 0.0f, 0.0f, -1.0f}, {0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}},
    {{ 0.5f,  0.5f, -0.5f}, { 0.0f,  1.0f,  0.0f}, { 1.0f, 0.0f, 0.0f, -1.0f}, {1.0f, 0.0f}, {1.0f, 1.0f, 1.0f}},
    {{ 0.5f,  0.5f,  0.5f}, { 0.0f,  1.0f,  0.0f}, { 1.0f, 0.0f, 0.0f, -1.0f}, {1.0f, 1.0f}, {1.0f, 1.0f, 1.0f}},
    {{-0.5f,  0.5f,  0.5f}, { 0.0f,  1.0f,  0.0f}, { 1.0f, 0.0f, 0.0f, -1.0f}, {0.0f, 1.0f}, {1.0f, 1.0f, 1.0f}}
};

static const uint32_t ER_CUBE_INDICES[] = {
    0, 1, 2,  2, 3, 0,
    4, 6, 5,  6, 4, 7,
    8, 9, 10,  10, 11, 8,
    12, 14, 13,  14, 12, 15,
    16, 18, 17,  18, 16, 19,
    20, 21, 22,  22, 23, 20
};

static int32_t CreateCubeMeshForMaterial(int32_t materialId) {
    if (materialId < 0) return -1;
    return CreateMesh(ER_CUBE_VERTICES,
                      (uint32_t)(sizeof(ER_CUBE_VERTICES) / sizeof(ER_CUBE_VERTICES[0])),
                      ER_CUBE_INDICES,
                      (uint32_t)(sizeof(ER_CUBE_INDICES) / sizeof(ER_CUBE_INDICES[0])),
                      materialId);
}

void VisualEffectsInit(struct EndlessRunnerState* state) {
    if (!state) return;

    struct VisualState* vis = &state->visuals;

    vis->fovCurrent = 60.0f;
    vis->fovTarget = 60.0f;
    vis->emissivePulse = 1.0f;
    vis->speedLinesIntensity = 0.0f;
    vis->floorMaterialId = -1;
    vis->playerMaterialId = -1;
    vis->edgeMaterialId = -1;
    vis->floorMeshId = -1;
    vis->playerMeshId = -1;
    vis->edgeMeshId = -1;

    for (int i = 0; i < OBSTACLE_COUNT; i++) {
        vis->obstacleMaterialIds[i] = -1;
        vis->obstacleMeshIds[i] = -1;
    }

    if (rami) {
        vis->fovCurrent = rami->camera.fov;
        vis->fovTarget = rami->camera.fov;
    }

    if (!GetVulkanContext()) return;

    static const float ER_BASE_COLOR[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    static const float ER_FLOOR_EMISSIVE[3] = {0.0f, 0.15f, 0.15f};
    static const float ER_OBSTACLE_EMISSIVE[OBSTACLE_COUNT][3] = {
        {2.0f, 0.6f, 0.0f},
        {2.0f, 0.0f, 0.4f},
        {2.5f, 0.0f, 0.0f}
    };
    static const float ER_PLAYER_EMISSIVE[3] = {0.2f, 0.8f, 0.9f};
    static const float ER_EDGE_EMISSIVE[3] = {2.0f, 0.0f, 2.0f};

    vis->floorMaterialId = CreatePBRMaterial(-1, -1, -1, -1, -1,
                                             ER_BASE_COLOR, ER_FLOOR_EMISSIVE,
                                             0.7f, 0.4f, 1.0f, 0, 0.5f);
    vis->floorMeshId = CreateCubeMeshForMaterial(vis->floorMaterialId);

    for (int i = 0; i < OBSTACLE_COUNT; i++) {
        vis->obstacleMaterialIds[i] = CreatePBRMaterial(-1, -1, -1, -1, -1,
                                                        ER_BASE_COLOR, ER_OBSTACLE_EMISSIVE[i],
                                                        0.85f, 0.15f, 1.0f, 0, 0.5f);
        vis->obstacleMeshIds[i] = CreateCubeMeshForMaterial(vis->obstacleMaterialIds[i]);
    }

    vis->playerMaterialId = CreatePBRMaterial(-1, -1, -1, -1, -1,
                                              ER_BASE_COLOR, ER_PLAYER_EMISSIVE,
                                              0.95f, 0.1f, 1.0f, 0, 0.5f);
    vis->playerMeshId = CreateCubeMeshForMaterial(vis->playerMaterialId);

    vis->edgeMaterialId = CreatePBRMaterial(-1, -1, -1, -1, -1,
                                            ER_BASE_COLOR, ER_EDGE_EMISSIVE,
                                            0.9f, 0.2f, 1.0f, 0, 0.5f);
    vis->edgeMeshId = CreateCubeMeshForMaterial(vis->edgeMaterialId);

    g_light_system.ambient_color[0] = 0.05f;
    g_light_system.ambient_color[1] = 0.02f;
    g_light_system.ambient_color[2] = 0.08f;
    g_light_system.ambient_intensity = 0.15f;

    g_light_system.ibl_intensity = 0.8f;
    g_light_system.ibl_diffuse_scale = 0.3f;
    g_light_system.ibl_specular_scale = 1.2f;
    g_light_system.emissive_multiplier = 1.5f;
    g_light_system.dirty = 1;

    if (!SetEnvironmentPrefilteredFromDirectory("assets/env/synthwave")) {
        fprintf(stderr, "Endless Runner: Failed to load synthwave IBL assets\n");
    }
}

void VisualEffectsUpdate(struct EndlessRunnerState* state, float dt) {
    if (!state) return;
    if (dt <= 0.0f) return;

    struct VisualState* vis = &state->visuals;

    float speedFactor = 0.0f;
    float speedRange = ER_MAX_SPEED - ER_BASE_SPEED;
    if (speedRange > 0.0f) {
        speedFactor = (state->game.speed - ER_BASE_SPEED) / speedRange;
    }
    speedFactor = ErClamp(speedFactor, 0.0f, 1.0f);

    vis->fovTarget = 60.0f + 15.0f * ErSmoothStep(0.0f, 1.0f, speedFactor);
    vis->fovCurrent = ErLerp(vis->fovCurrent, vis->fovTarget, dt * 3.0f);

    vis->emissivePulse = sinf(state->game.timeElapsed * 2.0f) * 0.2f + 1.0f;

    float emissiveBoost = 1.0f + speedFactor * 0.5f;
    g_light_system.emissive_multiplier = 1.5f * emissiveBoost * vis->emissivePulse;
    g_light_system.dirty = 1;

    vis->speedLinesIntensity = ErSmoothStep(0.3f, 0.8f, speedFactor);

    if (rami) {
        rami->camera.fov = vis->fovCurrent;
    }
}

void VisualEffectsCleanup(struct EndlessRunnerState* state) {
    if (!state) return;

    struct VisualState* vis = &state->visuals;

    if (vis->floorMeshId >= 0) {
        DestroyMesh(vis->floorMeshId);
        vis->floorMeshId = -1;
    }

    for (int i = 0; i < OBSTACLE_COUNT; i++) {
        if (vis->obstacleMeshIds[i] >= 0) {
            DestroyMesh(vis->obstacleMeshIds[i]);
            vis->obstacleMeshIds[i] = -1;
        }
    }

    if (vis->playerMeshId >= 0) {
        DestroyMesh(vis->playerMeshId);
        vis->playerMeshId = -1;
    }

    if (vis->edgeMeshId >= 0) {
        DestroyMesh(vis->edgeMeshId);
        vis->edgeMeshId = -1;
    }

    if (vis->floorMaterialId >= 0) {
        DestroyMaterial(vis->floorMaterialId);
        vis->floorMaterialId = -1;
    }

    for (int i = 0; i < OBSTACLE_COUNT; i++) {
        if (vis->obstacleMaterialIds[i] >= 0) {
            DestroyMaterial(vis->obstacleMaterialIds[i]);
            vis->obstacleMaterialIds[i] = -1;
        }
    }

    if (vis->playerMaterialId >= 0) {
        DestroyMaterial(vis->playerMaterialId);
        vis->playerMaterialId = -1;
    }

    if (vis->edgeMaterialId >= 0) {
        DestroyMaterial(vis->edgeMaterialId);
        vis->edgeMaterialId = -1;
    }

    ResetEnvironmentPrefiltered();
}
```

Note: instanced rendering batches by mesh index, so the visual system creates cube meshes per material and stores mesh IDs in `VisualState`.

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
float bloomThreshold = 0.8;
vec3 bloomColor = vec3(0.0);

// Emissive always contributes to bloom
bloomColor += emissive * 0.4;

// Bright areas above threshold contribute
float brightness = dot(color, vec3(0.2126, 0.7152, 0.0722));
if (brightness > bloomThreshold) {
    vec3 excess = color * (brightness - bloomThreshold) / brightness;
    bloomColor += excess * 0.3;
}

// Soft bloom blend (fake blur by desaturating slightly)
float bloomLum = dot(bloomColor, vec3(0.2126, 0.7152, 0.0722));
vec3 bloomSoft = mix(bloomColor, vec3(bloomLum), 0.4);
color += bloomSoft * 0.5;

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
for (int i = 0; i < state->segmentCount; i++) {
    struct TrackSegment* seg = &state->segments[i];
    if (!seg->active) continue;

    float z = seg->positionZ + ER_SEGMENT_LENGTH / 2.0f;

    // Left edge
    {
        mat4 model;
        Mat4Identity(model);
        Mat4Translate(model, -ER_TRACK_WIDTH / 2.0f - 0.1f, 0.3f, z);
        Mat4Scale(model, 0.1f, 0.6f, ER_SEGMENT_LENGTH);

        float edgeColor[4] = {1.0f, 0.0f, 1.0f, 1.0f};
        AddInstance(model, edgeColor, state->visuals.edgeMaterialId);
    }

    // Right edge
    {
        mat4 model;
        Mat4Identity(model);
        Mat4Translate(model, ER_TRACK_WIDTH / 2.0f + 0.1f, 0.3f, z);
        Mat4Scale(model, 0.1f, 0.6f, ER_SEGMENT_LENGTH);

        float edgeColor[4] = {1.0f, 0.0f, 1.0f, 1.0f};
        AddInstance(model, edgeColor, state->visuals.edgeMaterialId);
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
float fadeStart = ER_VISIBLE_DISTANCE * 0.6f;
float fadeEnd = ER_VISIBLE_DISTANCE;
float alpha = 1.0f - ErSmoothStep(fadeStart, fadeEnd, obs->position[2]);
obsColor[3] = alpha;
```

### Step 6.2: Add Screen Shake

```c
// In visual_effects.h, add to VisualState:
float screenShakeIntensity;
float screenShakeTimer;

// In collision_handler.cpp, when collision detected:
state->visuals.screenShakeIntensity = 0.3f;
state->visuals.screenShakeTimer = 0.2f;

// In visual_effects.cpp update:
if (vis->screenShakeTimer > 0.0f) {
    vis->screenShakeTimer -= dt;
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
    int segmentCount;
    float nextSegmentZ;

    struct ObstacleData obstacles[ER_MAX_OBSTACLES];
    int obstacleCount;

    int32_t cubeMeshIndex;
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
