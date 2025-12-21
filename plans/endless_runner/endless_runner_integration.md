# Endless Runner Integration Plan

## Overview
This document details how the endless runner cartridge will integrate with the existing engine systems, following the established patterns and conventions.

## Cartridge System Integration

### Registration Process
The endless runner cartridge will be registered in `src/rami.cpp` alongside other cartridges:

```c
// In InitRami() function
RegisterEndlessRunnerCartridge(&rami->cartridgeManager);
```

### Cartridge Interface Implementation
The cartridge will implement the standard interface:

```c
struct Cartridge {
    const char* name;           // Display name
    const char* description;    // Tooltip description
    
    // Lifecycle callbacks
    void (*Init)(void);
    void (*Cleanup)(void);
    void (*Input)(void);
    void (*Update)(void);
    void (*Render)(void);
    
    void* state;               // Cartridge-specific data
    int state_initialized;
};
```

### Lifecycle Functions

#### Init Function
```c
static void EndlessRunnerInit() {
    // Allocate and initialize state
    struct EndlessRunnerState* state = (struct EndlessRunnerState*)malloc(sizeof(struct EndlessRunnerState));
    memset(state, 0, sizeof(struct EndlessRunnerState));
    
    // Initialize game systems
    InitPlayerSystem(state);
    InitTrackSystem(state);
    InitObstacleSystem(state);
    InitRenderingSystem(state);
    InitGameState(state);
    
    // Load assets
    LoadGameAssets(state);
    
    // Store state in cartridge
    struct Cartridge* cartridge = GetCurrentCartridge(&rami->cartridgeManager);
    if (cartridge) {
        cartridge->state = state;
    }
}
```

#### Cleanup Function
```c
static void EndlessRunnerCleanup() {
    struct EndlessRunnerState* state = GetState();
    if (!state) return;
    
    // Cleanup game systems
    CleanupPlayerSystem(state);
    CleanupTrackSystem(state);
    CleanupObstacleSystem(state);
    CleanupRenderingSystem(state);
    CleanupGameState(state);
    
    // Free assets
    UnloadGameAssets(state);
    
    // Free state
    free(state);
    
    // Clear state pointer
    struct Cartridge* cartridge = GetCurrentCartridge(&rami->cartridgeManager);
    if (cartridge) {
        cartridge->state = NULL;
    }
}
```

#### Input Function
```c
static void EndlessRunnerInput() {
    struct EndlessRunnerState* state = GetState();
    if (!state || !rami) return;
    
    // Handle player input
    HandlePlayerInput(state);
    
    // Handle game state input (restart, etc.)
    HandleGameStateInput(state);
}
```

#### Update Function
```c
static void EndlessRunnerUpdate() {
    struct EndlessRunnerState* state = GetState();
    if (!state) return;
    
    // Update game time
    float dt = (float)rami->deltaTime;
    
    // Update game systems
    UpdatePlayerSystem(state, dt);
    UpdateTrackSystem(state, dt);
    UpdateObstacleSystem(state, dt);
    UpdateGameState(state, dt);
    
    // Handle events
    HandleGameEvents(state);
    
    // Update instance data for rendering
    UpdateInstanceData(state);
}
```

#### Render Function
```c
static void EndlessRunnerRender() {
    struct EndlessRunnerState* state = GetState();
    if (!state) return;
    
    // Set background color
    rami->backgroundColor[0] = 0.1f;
    rami->backgroundColor[1] = 0.1f;
    rami->backgroundColor[2] = 0.15f;
    
    // Update instance buffer
    UpdateInstanceBuffer(state);
    
    // Render instances
    RenderInstances(state);
    
    // Render UI
    RenderGameUI(state);
}
```

## Entity Component System Integration

### Entity Creation
The game will use the existing LE entity system:

```c
// Create player entity
struct LEEntityHandle player_handle = CreateLEEntity(&level->entity_table, Role_Character, "Player");

// Add components
int transform_idx = AllocateTransform(&level->components);
int render_idx = AllocateRender(&level->components);
int collider_idx = AllocateCollider(&level->components);

// Configure components
struct TransformComponent* transform = &level->components.transforms[transform_idx];
transform->position[0] = 0.0f;
transform->position[1] = 0.0f;
transform->position[2] = 0.0f;

struct LERenderComponent* render = &level->components.renders[render_idx];
render->mesh_index = state->player_model_index;
render->material_index = 0;

struct ColliderComponent* collider = &level->components.colliders[collider_idx];
collider->type = Collider_Capsule;
collider->shape.capsule.radius = 0.5f;
collider->shape.capsule.height = 1.8f;
```

### Component Access
Accessing components through helper functions:

```c
struct TransformComponent* GetPlayerTransform(struct EndlessRunnerState* state) {
    return GetLETransform(&state->level->entity_table, &state->level->components, state->player_handle);
}

struct ColliderComponent* GetPlayerCollider(struct EndlessRunnerState* state) {
    return GetLECollider(&state->level->entity_table, &state->level->components, state->player_handle);
}
```

## Physics System Integration

### Collider Setup
Using the existing collider component system:

```c
void SetupPlayerCollider(struct EndlessRunnerState* state) {
    struct ColliderComponent* collider = GetPlayerCollider(state);
    if (collider) {
        collider->type = Collider_Capsule;
        collider->is_trigger = 0;
        collider->offset[0] = 0.0f;
        collider->offset[1] = 0.9f;  // Half height
        collider->offset[2] = 0.0f;
        collider->shape.capsule.radius = 0.3f;
        collider->shape.capsule.height = 1.8f;
    }
}
```

### Collision Event Handling
Processing collision events from the physics system:

```c
void HandleCollisionEvents(struct EndlessRunnerState* state) {
    // Events are processed by the event system and dispatched to scripts
    // The endless runner will handle collisions through script callbacks
}
```

## Event System Integration

### Custom Event Types
Defining game-specific event types:

```c
#define EVENT_SPEED_INCREASE 1001
#define EVENT_OBSTACLE_SPAWN 1002
#define EVENT_SCORE_UPDATE   1003
#define EVENT_GAME_OVER      1004
```

### Event Broadcasting
Using the existing event system:

```c
void BroadcastSpeedIncrease(struct EndlessRunnerState* state) {
    struct Event event;
    event.type = Event_Custom;
    event.custom_type = EVENT_SPEED_INCREASE;
    event.entity_a = 0;
    event.entity_b = 0;
    event.data[0] = state->game_state.speed_multiplier;
    
    QueueEvent(state->game_manager, &event);
}
```

### Script Event Handling
Integrating with the script system for custom behavior:

```c
void OnSpeedIncrease(struct LEEntity* self, struct Event* event, struct LevelData* level) {
    // Handle speed increase in script components
    // This allows for extensible game behavior
}
```

## Rendering System Integration

### Instanced Rendering Pipeline
Integrating with the existing Vulkan rendering system:

```c
// Using the existing instance buffer system
void UpdateInstanceBuffer(struct EndlessRunnerState* state) {
    BeginInstanceBatch();
    
    // Add all instances
    for (int i = 0; i < state->instance_count; i++) {
        struct InstanceData* instance = &state->instances[i];
        AddInstance(instance->model_matrix, instance->color, instance->material_id);
    }
    
    EndInstanceBatch();
}
```

### Material Management
Using the existing material system:

```c
int CreateGameMaterials(struct EndlessRunnerState* state) {
    // Create materials for different game objects
    state->player_material = CreatePBRMaterial(/* parameters */);
    state->floor_material = CreatePBRMaterial(/* parameters */);
    state->obstacle_material = CreatePBRMaterial(/* parameters */);
    
    return 1; // Success
}
```

## Asset Management Integration

### Model Loading
Using the existing glTF loader:

```c
int LoadGameAssets(struct EndlessRunnerState* state) {
    // Load player model
    if (LoadGLTF("../assets/models/player.glb", &state->player_model)) {
        state->player_model_loaded = 1;
    }
    
    // Load floor tile model
    if (LoadGLTF("../assets/models/floor_tile.glb", &state->floor_model)) {
        state->floor_model_loaded = 1;
    }
    
    // Load obstacle models
    for (int i = 0; i < MAX_OBSTACLE_TYPES; i++) {
        char path[256];
        snprintf(path, sizeof(path), "../assets/models/obstacle_%d.glb", i);
        if (LoadGLTF(path, &state->obstacle_models[i])) {
            state->obstacle_model_loaded[i] = 1;
        }
    }
    
    return 1; // Success
}
```

### Texture Management
Using the existing texture system:

```c
int CreateGameTextures(struct EndlessRunnerState* state) {
    // Create or load textures for game objects
    state->player_texture = CreateTextureFromFile("../assets/textures/player.png");
    state->floor_texture = CreateTextureFromFile("../assets/textures/floor.png");
    // ... etc
    
    return 1; // Success
}
```

## Game State Integration

### Level Data
Using the existing level system:

```c
void InitializeLevel(struct EndlessRunnerState* state) {
    // Create a level for the game
    InitLevelData(&state->level_data);
    
    // Set level properties
    SetLevelName(&state->level_data, "EndlessRunner");
    SetLevelMode(&state->level_data, LevelMode_3D);
    
    // Add scene entities (lights, camera, etc.)
    CreateSceneEntities(&state->level_data);
}
```

### System Registration
Registering game-specific systems:

```c
void RegisterGameSystems(struct GameManager* gm) {
    // The game will primarily use existing systems
    // But can register custom systems if needed
}
```

## Input System Integration

### GLFW Input Handling
Using the existing GLFW integration:

```c
void HandlePlayerInput(struct EndlessRunnerState* state) {
    if (!rami || !rami->window) return;
    
    // Lane changing
    if (glfwGetKey(rami->window, GLFW_KEY_A) == GLFW_PRESS || 
        glfwGetKey(rami->window, GLFW_KEY_LEFT) == GLFW_PRESS) {
        MovePlayerLeft(state);
    }
    
    if (glfwGetKey(rami->window, GLFW_KEY_D) == GLFW_PRESS || 
        glfwGetKey(rami->window, GLFW_KEY_RIGHT) == GLFW_PRESS) {
        MovePlayerRight(state);
    }
    
    // Jumping
    if (glfwGetKey(rami->window, GLFW_KEY_SPACE) == GLFW_PRESS || 
        glfwGetKey(rami->window, GLFW_KEY_W) == GLFW_PRESS ||
        glfwGetKey(rami->window, GLFW_KEY_UP) == GLFW_PRESS) {
        HandlePlayerJump(state);
    }
}
```

## UI Integration

### ImGui Usage
Using the existing ImGui integration:

```c
void RenderGameUI(struct EndlessRunnerState* state) {
    if (rami->imguiInitialized) {
        // Game stats
        ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Game Stats")) {
            ImGui::Text("Score: %d", state->game_state.score);
            ImGui::Text("Speed: %.2f", state->game_state.speed);
            ImGui::Text("Distance: %.2f", state->game_state.distance);
            ImGui::Text("High Score: %d", state->game_state.high_score);
            ImGui::End();
        }
        
        // Game over screen
        if (state->game_state.game_over) {
            ImGui::SetNextWindowPos(ImVec2(ImGui::GetIO().DisplaySize.x * 0.5f, 
                                          ImGui::GetIO().DisplaySize.y * 0.5f),
                                   ImGuiCond_Always, ImVec2(0.5f, 0.5f));
            if (ImGui::Begin("Game Over", NULL, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize)) {
                ImGui::Text("Game Over!");
                ImGui::Text("Final Score: %d", state->game_state.score);
                if (state->game_state.score == state->game_state.high_score) {
                    ImGui::Text("New High Score!");
                }
                ImGui::Text("Press R to restart");
                ImGui::End();
            }
        }
    }
}
```

## Performance Integration

### Profiling Integration
Using existing profiling hooks:

```c
void UpdateWithProfiling(struct EndlessRunnerState* state, float dt) {
    // PROFILE_BEGIN("PlayerUpdate");
    UpdatePlayerSystem(state, dt);
    // PROFILE_END("PlayerUpdate");
    
    // PROFILE_BEGIN("TrackUpdate");
    UpdateTrackSystem(state, dt);
    // PROFILE_END("TrackUpdate");
    
    // PROFILE_BEGIN("ObstacleUpdate");
    UpdateObstacleSystem(state, dt);
    // PROFILE_END("ObstacleUpdate");
}
```

## Error Handling Integration

### Logging Integration
Using the existing logging system:

```c
void LogGameEvent(const char* format, ...) {
    va_list args;
    va_start(args, format);
    LOG_SYSTEM("EndlessRunner: ");
    vfprintf(stdout, format, args);
    va_end(args);
}
```

This integration plan ensures that the endless runner cartridge will seamlessly integrate with all existing engine systems while following established patterns and conventions.