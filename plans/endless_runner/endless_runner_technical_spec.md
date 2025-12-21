# Endless Runner Technical Specification

## System Overview

This document provides detailed technical specifications for implementing the endless runner game, focusing on the integration with existing engine systems and the implementation of advanced features.

## 1. Cartridge Implementation

### 1.1 Cartridge Structure
The endless runner will be implemented as a cartridge following the existing pattern:

```c
// Lifecycle functions
static void EndlessRunnerInit(void);
static void EndlessRunnerCleanup(void);
static void EndlessRunnerInput(void);
static void EndlessRunnerUpdate(void);
static void EndlessRunnerRender(void);

// Registration function
void RegisterEndlessRunnerCartridge(struct CartridgeManager* manager) {
    RegisterCartridge(manager,
                     "Endless Runner",
                     EndlessRunnerInit,
                     EndlessRunnerUpdate,
                     EndlessRunnerRender,
                     EndlessRunnerInput,
                     EndlessRunnerCleanup);
}
```

### 1.2 State Management
The cartridge will maintain its state through a dedicated structure:

```c
struct EndlessRunnerState {
    // Player data
    struct PlayerData player;
    
    // Track data
    struct TrackSegment track_segments[MAX_TRACK_SEGMENTS];
    int active_segment_count;
    
    // Obstacle data
    struct ObstacleData obstacles[MAX_OBSTACLES];
    int active_obstacle_count;
    
    // Game state
    struct GameState game_state;
    
    // Rendering data
    struct InstanceData* instances;
    int instance_count;
    int instance_capacity;
    
    // Asset handles
    int player_model_index;
    int floor_model_index;
    int obstacle_model_indices[MAX_OBSTACLE_TYPES];
    
    // Timing
    float last_update_time;
    float speed_increase_timer;
};
```

## 2. Player System Implementation

### 2.1 Player Entity Setup
The player will be created with the following components:
- TransformComponent: Position, rotation, scale
- RenderComponent: Model, material, color
- ColliderComponent: Capsule collider for accurate collision
- ScriptComponent: For custom behavior (optional)

### 2.2 Movement Implementation
Track-based movement with smooth lane transitions:

```c
void UpdatePlayerMovement(struct PlayerData* player, float dt) {
    // Handle lane changing
    if (player->current_lane != player->target_lane) {
        // Smooth interpolation between lanes
        float lane_distance = (player->target_lane - player->current_lane) * LANE_WIDTH;
        float move_speed = LANE_CHANGE_SPEED * dt;
        
        if (fabsf(lane_distance) <= move_speed) {
            player->position[0] = player->target_lane * LANE_WIDTH;
            player->current_lane = player->target_lane;
        } else {
            player->position[0] += (lane_distance > 0 ? 1 : -1) * move_speed;
        }
    }
    
    // Handle jumping
    if (!player->grounded) {
        player->velocity[1] -= GRAVITY * dt;
        player->position[1] += player->velocity[1] * dt;
        
        // Ground collision
        if (player->position[1] <= GROUND_HEIGHT) {
            player->position[1] = GROUND_HEIGHT;
            player->velocity[1] = 0;
            player->grounded = 1;
            player->can_double_jump = 1;
        }
    }
}
```

### 2.3 Jump Mechanics
Implementation of single and double jump:

```c
void HandlePlayerJump(struct PlayerData* player) {
    if (player->grounded) {
        // First jump
        player->velocity[1] = JUMP_FORCE;
        player->grounded = 0;
    } else if (player->can_double_jump) {
        // Double jump
        player->velocity[1] = DOUBLE_JUMP_FORCE;
        player->can_double_jump = 0;
    }
}
```

## 3. Track System Implementation

### 3.1 Track Generation
Procedural generation of track segments ahead of the player:

```c
void GenerateTrackSegment(struct EndlessRunnerState* state) {
    struct TrackSegment* segment = &state->track_segments[state->active_segment_count];
    
    // Position segment ahead of player
    segment->position_z = state->game_state.distance + TRACK_SEGMENT_LENGTH;
    
    // Randomize segment properties
    segment->type = rand() % SEGMENT_TYPE_COUNT;
    
    // Generate obstacles
    for (int i = 0; i < LANE_COUNT; i++) {
        segment->obstacle_lane[i] = -1; // No obstacle
        segment->obstacle_type[i] = -1;
        
        // Random obstacle generation based on difficulty
        if ((rand() / (float)RAND_MAX) < OBSTACLE_SPAWN_CHANCE) {
            segment->obstacle_lane[i] = i;
            segment->obstacle_type[i] = rand() % MAX_OBSTACLE_TYPES;
        }
    }
    
    segment->active = 1;
    state->active_segment_count++;
}
```

### 3.2 Track Movement
Moving track segments toward the player:

```c
void UpdateTrackSegments(struct EndlessRunnerState* state, float dt) {
    float movement = state->game_state.speed * dt;
    
    for (int i = 0; i < state->active_segment_count; i++) {
        struct TrackSegment* segment = &state->track_segments[i];
        segment->position_z -= movement;
        
        // Remove segments that have passed the player
        if (segment->position_z < -TRACK_SEGMENT_LENGTH) {
            // Shift remaining segments
            for (int j = i; j < state->active_segment_count - 1; j++) {
                state->track_segments[j] = state->track_segments[j + 1];
            }
            state->active_segment_count--;
            i--; // Recheck current index
        }
    }
}
```

## 4. Obstacle System Implementation

### 4.1 Obstacle Generation
Creating obstacles within track segments:

```c
void SpawnObstacles(struct EndlessRunnerState* state, struct TrackSegment* segment) {
    for (int lane = 0; lane < LANE_COUNT; lane++) {
        if (segment->obstacle_lane[lane] != -1) {
            struct ObstacleData* obstacle = &state->obstacles[state->active_obstacle_count];
            
            // Position obstacle
            obstacle->position[0] = lane * LANE_WIDTH;
            obstacle->position[1] = OBSTACLE_HEIGHT;
            obstacle->position[2] = segment->position_z;
            
            // Set obstacle properties
            obstacle->type = segment->obstacle_type[lane];
            obstacle->active = 1;
            
            state->active_obstacle_count++;
            
            // Limit to maximum obstacles
            if (state->active_obstacle_count >= MAX_OBSTACLES) {
                break;
            }
        }
    }
}
```

### 4.2 Obstacle Movement
Moving obstacles toward the player:

```c
void UpdateObstacles(struct EndlessRunnerState* state, float dt) {
    float movement = state->game_state.speed * dt;
    
    for (int i = 0; i < state->active_obstacle_count; i++) {
        struct ObstacleData* obstacle = &state->obstacles[i];
        obstacle->position[2] -= movement;
        
        // Remove obstacles that have passed the player
        if (obstacle->position[2] < -OBSTACLE_REMOVE_DISTANCE) {
            // Shift remaining obstacles
            for (int j = i; j < state->active_obstacle_count - 1; j++) {
                state->obstacles[j] = state->obstacles[j + 1];
            }
            state->active_obstacle_count--;
            i--; // Recheck current index
        }
    }
}
```

## 5. Instanced Rendering Implementation

### 5.1 Instance Data Management
Efficient management of instance data for rendering:

```c
void UpdateInstanceData(struct EndlessRunnerState* state) {
    // Reset instance count
    state->instance_count = 0;
    
    // Add floor tiles
    for (int i = 0; i < state->active_segment_count; i++) {
        AddFloorInstance(state, &state->track_segments[i]);
    }
    
    // Add obstacles
    for (int i = 0; i < state->active_obstacle_count; i++) {
        AddObstacleInstance(state, &state->obstacles[i]);
    }
    
    // Add player
    AddPlayerInstance(state);
}
```

### 5.2 Instance Buffer Updates
Updating the GPU instance buffer:

```c
void UpdateInstanceBuffer(struct EndlessRunnerState* state) {
    if (state->instance_count == 0) return;
    
    // Map instance buffer
    struct InstanceData* mapped_data = MapInstanceBuffer();
    
    // Copy instance data
    memcpy(mapped_data, state->instances, sizeof(struct InstanceData) * state->instance_count);
    
    // Unmap buffer
    UnmapInstanceBuffer();
}
```

### 5.3 Rendering Pipeline
Integration with existing rendering system:

```c
void RenderInstances(struct EndlessRunnerState* state) {
    // Sort instances by material for batching
    SortInstancesByMaterial(state->instances, state->instance_count);
    
    // Render batches
    int start = 0;
    while (start < state->instance_count) {
        int material_id = state->instances[start].material_id;
        int count = 1;
        
        // Count consecutive instances with same material
        while (start + count < state->instance_count && 
               state->instances[start + count].material_id == material_id) {
            count++;
        }
        
        // Render batch
        RenderInstanceBatch(material_id, start, count);
        
        start += count;
    }
}
```

## 6. Collision Detection Integration

### 6.1 Collider Setup
Setting up colliders for game entities:

```c
void SetupPlayerCollider(struct LEEntity* player_entity, struct ComponentArrays* components) {
    struct ColliderComponent* collider = GetLECollider(/* entity table */, components, player_handle);
    if (collider) {
        collider->type = Collider_Capsule;
        collider->shape.capsule.radius = PLAYER_COLLIDER_RADIUS;
        collider->shape.capsule.height = PLAYER_COLLIDER_HEIGHT;
        collider->offset[0] = 0.0f;
        collider->offset[1] = PLAYER_COLLIDER_HEIGHT / 2.0f;
        collider->offset[2] = 0.0f;
    }
}
```

### 6.2 Collision Event Handling
Processing collision events in the update loop:

```c
void HandleCollisionEvents(struct EndlessRunnerState* state, struct GameManager* gm) {
    struct Event event;
    while (DequeueEvent(gm, &event)) {
        if (event.type == Event_Collision) {
            // Check if this is player collision
            if (event.entity_a == state->player.entity_id || 
                event.entity_b == state->player.entity_id) {
                HandlePlayerCollision(state, &event);
            }
        }
    }
}

void HandlePlayerCollision(struct EndlessRunnerState* state, struct Event* event) {
    // Game over logic
    state->game_state.game_over = 1;
    
    // Update high score if needed
    if (state->game_state.score > state->game_state.high_score) {
        state->game_state.high_score = state->game_state.score;
    }
    
    // Queue restart cooldown
    state->game_state.restart_cooldown = RESTART_COOLDOWN_TIME;
}
```

## 7. Game State Management

### 7.1 Speed Progression
Implementing increasing difficulty:

```c
void UpdateGameSpeed(struct EndlessRunnerState* state, float dt) {
    state->game_state.time_elapsed += dt;
    
    // Increase speed every 10 seconds
    if (state->game_state.time_elapsed - state->game_state.last_speed_increase >= SPEED_INCREASE_INTERVAL) {
        state->game_state.speed_multiplier += SPEED_INCREASE_AMOUNT;
        state->game_state.last_speed_increase = state->game_state.time_elapsed;
        
        // Queue speed increase event
        struct Event speed_event = CreateCustomEvent(EVENT_SPEED_INCREASE, 0);
        speed_event.data[0] = state->game_state.speed_multiplier;
        QueueEvent(state->game_manager, &speed_event);
    }
    
    // Calculate current speed
    state->game_state.speed = state->game_state.base_speed * state->game_state.speed_multiplier;
}
```

### 7.2 Scoring System
Distance-based scoring:

```c
void UpdateScore(struct EndlessRunnerState* state, float dt) {
    if (!state->game_state.game_over) {
        state->game_state.distance += state->game_state.speed * dt;
        state->game_state.score = (int)state->game_state.distance;
    }
}
```

## 8. Performance Optimization

### 8.1 Object Pooling
Reusing game objects to reduce allocation:

```c
struct ObjectPool {
    void* objects;
    int* free_indices;
    int free_count;
    int capacity;
};

void* AllocateFromPool(struct ObjectPool* pool) {
    if (pool->free_count > 0) {
        int index = pool->free_indices[--pool->free_count];
        return (char*)pool->objects + index * OBJECT_SIZE;
    }
    return NULL; // Pool exhausted
}

void ReturnToPool(struct ObjectPool* pool, void* object) {
    if (pool->free_count < pool->capacity) {
        int index = ((char*)object - (char*)pool->objects) / OBJECT_SIZE;
        pool->free_indices[pool->free_count++] = index;
    }
}
```

### 8.2 Level of Detail
Reducing complexity for distant objects:

```c
int GetLODLevel(float distance) {
    if (distance < LOD_NEAR_DISTANCE) {
        return LOD_HIGH;
    } else if (distance < LOD_MEDIUM_DISTANCE) {
        return LOD_MEDIUM;
    } else {
        return LOD_LOW;
    }
}
```

### 8.3 Frustum Culling
Skipping rendering of off-screen objects:

```c
int IsInFrustum(vec3 position, float radius, mat4 view_proj) {
    // Transform to clip space
    vec4 clip_pos;
    // ... transformation code ...
    
    // Check against frustum planes
    // ... culling code ...
    
    return 1; // Visible
}
```

## 9. Integration with Existing Systems

### 9.1 Event System Usage
Leveraging the existing event system:

```c
// Collision events from physics system
// Custom events for game logic
// Script events for extensibility

void BroadcastGameEvent(int event_type, float param1, float param2) {
    struct Event event = CreateCustomEvent(event_type, 0);
    event.data[0] = param1;
    event.data[1] = param2;
    QueueEvent(state->game_manager, &event);
}
```

### 9.2 Physics System Integration
Using existing collision detection:

```c
// Collider components automatically handled by physics system
// Collision events generated by physics system
// Trigger events for special interactions
```

### 9.3 Script System Compatibility
Supporting script components:

```c
// Entities can have script components
// Scripts can receive collision events
// Scripts can modify game behavior
```

## 10. UI Implementation

### 10.1 ImGui Integration
Using existing ImGui integration:

```c
void RenderGameUI(struct EndlessRunnerState* state) {
    if (state->game_state.game_over) {
        // Game over screen
        ImGui::SetNextWindowPos(ImVec2(ImGui::GetIO().DisplaySize.x * 0.5f, 
                                      ImGui::GetIO().DisplaySize.y * 0.5f),
                               ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        if (ImGui::Begin("Game Over", NULL, ImGuiWindowFlags_NoDecoration)) {
            ImGui::Text("Game Over!");
            ImGui::Text("Score: %d", state->game_state.score);
            ImGui::Text("High Score: %d", state->game_state.high_score);
            if (ImGui::Button("Restart")) {
                RestartGame(state);
            }
            ImGui::End();
        }
    } else {
        // In-game UI
        ImGui::SetNextWindowPos(ImVec2(10, 10));
        if (ImGui::Begin("Game Stats", NULL, ImGuiWindowFlags_NoDecoration)) {
            ImGui::Text("Score: %d", state->game_state.score);
            ImGui::Text("Speed: %.1f", state->game_state.speed);
            ImGui::Text("Distance: %.1f", state->game_state.distance);
            ImGui::End();
        }
    }
}
```

This technical specification provides detailed implementation guidance for all major systems in the endless runner game, ensuring proper integration with existing engine capabilities.