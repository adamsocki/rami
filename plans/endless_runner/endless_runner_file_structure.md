# Endless Runner File Structure and Dependencies

## Overview
This document details the complete file structure for the endless runner implementation and shows all dependencies between files and systems.

## File Structure

```
src/
├── cartridges/
│   └── endless_runner_cartridge.cpp          # Main cartridge implementation
│
└── endless_runner/                            # Game-specific modules
    ├── endless_runner.h                       # Main header file
    ├── endless_runner.cpp                     # Main implementation
    ├── player_system.h                        # Player system header
    ├── player_system.cpp                      # Player movement and controls
    ├── track_system.h                         # Track system header
    ├── track_system.cpp                       # Track generation and management
    ├── obstacle_system.h                      # Obstacle system header
    ├── obstacle_system.cpp                    # Obstacle generation and movement
    ├── rendering_system.h                     # Rendering system header
    ├── rendering_system.cpp                   # Instanced rendering implementation
    ├── game_state.h                           # Game state header
    ├── game_state.cpp                         # Game state management
    ├── collision_system.h                     # Collision system header
    ├── collision_system.cpp                   # Collision handling
    ├── ui_system.h                            # UI system header
    ├── ui_system.cpp                          # UI implementation
    ├── visual_effects.h                       # Visual effects header
    ├── visual_effects.cpp                     # Visual effects implementation
    ├── utils.h                                # Utility functions header
    └── utils.cpp                              # Utility functions implementation
```

## Header File Dependencies

### Main Cartridge Header
```c
// endless_runner.h
#ifndef ENDLESS_RUNNER_H
#define ENDLESS_RUNNER_H

#include "../core/game_manager.h"
#include "../core/le_entity.h"
#include "../core/component.h"
#include "../level/level_data.h"
#include "../systems/physics_system.h"
#include "../systems/event_system.h"
#include "../vulkan.h"
#include "../math_util.h"

// Forward declarations
struct EndlessRunnerState;
struct PlayerData;
struct TrackSegment;
struct ObstacleData;
struct GameState;

// Main functions
void RegisterEndlessRunnerCartridge(struct CartridgeManager* manager);

// System functions
struct EndlessRunnerState* GetEndlessRunnerState(void);
void InitEndlessRunnerState(struct EndlessRunnerState* state);
void CleanupEndlessRunnerState(struct EndlessRunnerState* state);

#endif // ENDLESS_RUNNER_H
```

### Player System Header
```c
// player_system.h
#ifndef PLAYER_SYSTEM_H
#define PLAYER_SYSTEM_H

#include "endless_runner.h"

// Player data structure
struct PlayerData {
    struct LEEntityHandle entity_handle;
    float position[3];
    float velocity[3];
    int current_lane;
    int target_lane;
    int grounded;
    int can_double_jump;
    float jump_cooldown;
    float lane_change_progress;
};

// Player system functions
void InitPlayerSystem(struct EndlessRunnerState* state);
void CleanupPlayerSystem(struct EndlessRunnerState* state);
void UpdatePlayerSystem(struct EndlessRunnerState* state, float dt);
void HandlePlayerInput(struct EndlessRunnerState* state);
void MovePlayerLeft(struct EndlessRunnerState* state);
void MovePlayerRight(struct EndlessRunnerState* state);
void HandlePlayerJump(struct EndlessRunnerState* state);

#endif // PLAYER_SYSTEM_H
```

### Track System Header
```c
// track_system.h
#ifndef TRACK_SYSTEM_H
#define TRACK_SYSTEM_H

#include "endless_runner.h"

#define MAX_TRACK_SEGMENTS 100
#define LANE_COUNT 3
#define LANE_WIDTH 2.0f

// Track segment structure
struct TrackSegment {
    float position_z;
    int type;
    int obstacle_lane[LANE_COUNT];
    int obstacle_type[LANE_COUNT];
    int active;
};

// Track system functions
void InitTrackSystem(struct EndlessRunnerState* state);
void CleanupTrackSystem(struct EndlessRunnerState* state);
void UpdateTrackSystem(struct EndlessRunnerState* state, float dt);
void GenerateTrackSegment(struct EndlessRunnerState* state);
void RemoveOldTrackSegments(struct EndlessRunnerState* state);

#endif // TRACK_SYSTEM_H
```

### Obstacle System Header
```c
// obstacle_system.h
#ifndef OBSTACLE_SYSTEM_H
#define OBSTACLE_SYSTEM_H

#include "endless_runner.h"

#define MAX_OBSTACLES 500
#define MAX_OBSTACLE_TYPES 5

// Obstacle data structure
struct ObstacleData {
    struct LEEntityHandle entity_handle;
    float position[3];
    int type;
    int active;
    float speed_multiplier;
};

// Obstacle system functions
void InitObstacleSystem(struct EndlessRunnerState* state);
void CleanupObstacleSystem(struct EndlessRunnerState* state);
void UpdateObstacleSystem(struct EndlessRunnerState* state, float dt);
void SpawnObstacles(struct EndlessRunnerState* state, struct TrackSegment* segment);
void RemoveOldObstacles(struct EndlessRunnerState* state);

#endif // OBSTACLE_SYSTEM_H
```

### Rendering System Header
```c
// rendering_system.h
#ifndef RENDERING_SYSTEM_H
#define RENDERING_SYSTEM_H

#include "endless_runner.h"

#define MAX_INSTANCES 20000

// Instance data structure
struct InstanceData {
    mat4 model_matrix;
    vec4 color;
    int material_id;
    int type;
    float padding[2];
};

// Rendering system functions
void InitRenderingSystem(struct EndlessRunnerState* state);
void CleanupRenderingSystem(struct EndlessRunnerState* state);
void UpdateInstanceData(struct EndlessRunnerState* state);
void UpdateInstanceBuffer(struct EndlessRunnerState* state);
void RenderInstances(struct EndlessRunnerState* state);
void AddFloorInstance(struct EndlessRunnerState* state, struct TrackSegment* segment);
void AddObstacleInstance(struct EndlessRunnerState* state, struct ObstacleData* obstacle);
void AddPlayerInstance(struct EndlessRunnerState* state);

#endif // RENDERING_SYSTEM_H
```

### Game State Header
```c
// game_state.h
#ifndef GAME_STATE_H
#define GAME_STATE_H

#include "endless_runner.h"

#define SPEED_INCREASE_INTERVAL 10.0f
#define SPEED_INCREASE_AMOUNT 0.1f
#define RESTART_COOLDOWN_TIME 2.0f

// Game state structure
struct GameState {
    float speed;
    float base_speed;
    float speed_multiplier;
    float distance;
    float time_elapsed;
    int score;
    int high_score;
    int game_over;
    float restart_cooldown;
    float last_speed_increase;
    int initialized;
};

// Game state functions
void InitGameState(struct EndlessRunnerState* state);
void CleanupGameState(struct EndlessRunnerState* state);
void UpdateGameState(struct EndlessRunnerState* state, float dt);
void UpdateGameSpeed(struct EndlessRunnerState* state, float dt);
void UpdateScore(struct EndlessRunnerState* state, float dt);
void HandleGameStateInput(struct EndlessRunnerState* state);
void RestartGame(struct EndlessRunnerState* state);

#endif // GAME_STATE_H
```

### Collision System Header
```c
// collision_system.h
#ifndef COLLISION_SYSTEM_H
#define COLLISION_SYSTEM_H

#include "endless_runner.h"

#define EVENT_SPEED_INCREASE 1001
#define EVENT_GAME_OVER 1002

// Collision system functions
void InitCollisionSystem(struct EndlessRunnerState* state);
void CleanupCollisionSystem(struct EndlessRunnerState* state);
void HandleCollisionEvents(struct EndlessRunnerState* state);
void HandlePlayerCollision(struct EndlessRunnerState* state, struct Event* event);
void SetupPlayerCollider(struct EndlessRunnerState* state);

#endif // COLLISION_SYSTEM_H
```

### UI System Header
```c
// ui_system.h
#ifndef UI_SYSTEM_H
#define UI_SYSTEM_H

#include "endless_runner.h"

// UI system functions
void RenderGameUI(struct EndlessRunnerState* state);
void RenderGameStats(struct EndlessRunnerState* state);
void RenderGameOverScreen(struct EndlessRunnerState* state);

#endif // UI_SYSTEM_H
```

### Visual Effects Header
```c
// visual_effects.h
#ifndef VISUAL_EFFECTS_H
#define VISUAL_EFFECTS_H

#include "endless_runner.h"

// Visual effects functions
void InitVisualEffects(struct EndlessRunnerState* state);
void CleanupVisualEffects(struct EndlessRunnerState* state);
void UpdateVisualEffects(struct EndlessRunnerState* state, float dt);
void RenderVisualEffects(struct EndlessRunnerState* state);

#endif // VISUAL_EFFECTS_H
```

### Utilities Header
```c
// utils.h
#ifndef ENDLESS_RUNNER_UTILS_H
#define ENDLESS_RUNNER_UTILS_H

#include "endless_runner.h"

// Utility functions
float RandomFloat(float min, float max);
int RandomInt(int min, int max);
void CreateTransformMatrix(mat4 matrix, float x, float y, float z, float scale);
void CreateRotationMatrix(mat4 matrix, float rx, float ry, float rz);
void CreateTranslationMatrix(mat4 matrix, float x, float y, float z);

#endif // ENDLESS_RUNNER_UTILS_H
```

## Implementation Dependencies

### Cartridge Implementation Dependencies
```c
// endless_runner_cartridge.cpp dependencies:
#include "endless_runner.h"
#include "player_system.h"
#include "track_system.h"
#include "obstacle_system.h"
#include "rendering_system.h"
#include "game_state.h"
#include "collision_system.h"
#include "ui_system.h"
#include "utils.h"

// Engine dependencies:
#include "../core/game_manager.h"
#include "../core/le_entity.h"
#include "../core/component.h"
#include "../level/level_data.h"
#include "../systems/physics_system.h"
#include "../systems/event_system.h"
#include "../vulkan.h"
#include "../math_util.h"
#include "../imgui_integration.h"
```

### Player System Dependencies
```c
// player_system.cpp dependencies:
#include "player_system.h"
#include "utils.h"
#include "game_state.h"

// Engine dependencies:
#include "../core/le_entity.h"
#include "../core/component.h"
#include "../math_util.h"
#include "../rami.h"
#include <GLFW/glfw3.h>
```

### Track System Dependencies
```c
// track_system.cpp dependencies:
#include "track_system.h"
#include "utils.h"

// Engine dependencies:
#include "../core/le_entity.h"
#include "../core/component.h"
#include "../math_util.h"
```

### Obstacle System Dependencies
```c
// obstacle_system.cpp dependencies:
#include "obstacle_system.h"
#include "utils.h"
#include "track_system.h"

// Engine dependencies:
#include "../core/le_entity.h"
#include "../core/component.h"
#include "../math_util.h"
```

### Rendering System Dependencies
```c
// rendering_system.cpp dependencies:
#include "rendering_system.h"
#include "player_system.h"
#include "track_system.h"
#include "obstacle_system.h"

// Engine dependencies:
#include "../vulkan.h"
#include "../math_util.h"
#include "../core/le_entity.h"
```

### Game State Dependencies
```c
// game_state.cpp dependencies:
#include "game_state.h"
#include "player_system.h"
#include "track_system.h"
#include "obstacle_system.h"

// Engine dependencies:
#include "../rami.h"
```

### Collision System Dependencies
```c
// collision_system.cpp dependencies:
#include "collision_system.h"
#include "game_state.h"
#include "player_system.h"

// Engine dependencies:
#include "../core/event.h"
#include "../systems/physics_system.h"
```

### UI System Dependencies
```c
// ui_system.cpp dependencies:
#include "ui_system.h"
#include "game_state.h"

// Engine dependencies:
#include "../imgui_integration.h"
#include "../rami.h"
```

### Visual Effects Dependencies
```c
// visual_effects.cpp dependencies:
#include "visual_effects.h"
#include "game_state.h"

// Engine dependencies:
#include "../vulkan.h"
#include "../math_util.h"
```

### Utilities Dependencies
```c
// utils.cpp dependencies:
#include "utils.h"

// Engine dependencies:
#include "../math_util.h"
#include <stdlib.h>
```

## Integration Points with Engine Systems

### Cartridge System Integration
- `RegisterEndlessRunnerCartridge()` - Registers with cartridge manager
- Lifecycle functions (`Init`, `Cleanup`, `Update`, `Render`, `Input`) - Called by cartridge system

### Entity Component System Integration
- `LEEntityHandle` - References to game entities
- `ComponentArrays` - Storage for component data
- `GetLE*` functions - Access to entity components

### Physics System Integration
- `ColliderComponent` - Collision shapes for entities
- `QueueCollisionEvent()` - Collision event generation
- `TestCollision()` - Collision detection functions

### Event System Integration
- `QueueEvent()` - Event generation
- `DequeueEvent()` - Event processing
- `Event_Collision` - Collision event handling
- Custom events - Game-specific event types

### Rendering System Integration
- `InstanceData` - Instanced rendering data
- `BeginInstanceBatch()` / `EndInstanceBatch()` - Instance buffer management
- `AddInstance()` - Adding instances to render
- `GetInstanceCount()` - Performance monitoring

### Input System Integration
- `glfwGetKey()` - Keyboard input
- `rami->deltaTime` - Time-based updates
- `rami->window` - Window context

### UI System Integration
- `ImGui::Begin()` / `ImGui::End()` - UI rendering
- `rami->imguiInitialized` - UI system status

## Asset Dependencies

### Model Assets
```
assets/models/
├── player.glb                 # Player character model
├── floor_tile.glb             # Floor tile model
├── obstacle_0.glb             # Box obstacle
├── obstacle_1.glb             # Sphere obstacle
├── obstacle_2.glb             # Cylinder obstacle
└── obstacle_3.glb             # Complex obstacle
```

### Texture Assets
```
assets/textures/
├── player.png                 # Player texture
├── floor.png                  # Floor tile texture
├── obstacle_0.png             # Box obstacle texture
├── obstacle_1.png             # Sphere obstacle texture
└── particle.png               # Particle effect texture
```

### Shader Assets
```
shaders/
├── instanced_vert.glsl        # Instanced vertex shader
└── instanced_frag.glsl        # Instanced fragment shader
```

## Build System Integration

### CMakeLists.txt Modifications
```cmake
# Add endless runner sources
set(ENDLESS_RUNNER_SOURCES
    src/cartridges/endless_runner_cartridge.cpp
    src/endless_runner/endless_runner.cpp
    src/endless_runner/player_system.cpp
    src/endless_runner/track_system.cpp
    src/endless_runner/obstacle_system.cpp
    src/endless_runner/rendering_system.cpp
    src/endless_runner/game_state.cpp
    src/endless_runner/collision_system.cpp
    src/endless_runner/ui_system.cpp
    src/endless_runner/visual_effects.cpp
    src/endless_runner/utils.cpp
)

# Add to main sources
set(SOURCES
    # ... existing sources ...
    ${ENDLESS_RUNNER_SOURCES}
)
```

### Header Include Paths
```cmake
# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE
    # ... existing includes ...
    src/endless_runner
)
```

## Testing Dependencies

### Unit Test Files
```
tests/
└── endless_runner/
    ├── test_player_system.cpp
    ├── test_track_system.cpp
    ├── test_obstacle_system.cpp
    ├── test_rendering_system.cpp
    └── test_game_state.cpp
```

### Test Dependencies
```c
// Test framework dependencies:
#include <gtest/gtest.h>
#include "endless_runner.h"
#include "player_system.h"
#include "track_system.h"
// ... other headers
```

This comprehensive file structure and dependency map ensures that the endless runner implementation will be well-organized, maintainable, and properly integrated with all existing engine systems.