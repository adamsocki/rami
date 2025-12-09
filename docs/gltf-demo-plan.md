# glTF Interactive Rendering Demo - Implementation Plan

## Goal
Create an interactive demo that tests the glTF loading system by allowing users to spawn and control multiple instances of a loaded 3D model with orbital motion.

## Demo Concept: "Orbital Particle Spawner"
- **Left-click**: Spawn entities that orbit around the origin
- **Right-click**: Clear all spawned entities
- **WASD + Mouse**: Camera controls (already working)
- **Visual**: Each entity has randomized orbit radius, height, speed, and color tint
- **Performance test**: Support up to 200 instances to demonstrate instanced rendering

## Asset Setup

### 1. Download Test Model
Use the **Duck** model from Khronos glTF official samples:
- Source: https://github.com/KhronosGroup/glTF-Sample-Models/tree/master/2.0/Duck
- File: `Duck.glb` (binary glTF, ~50KB, single file with embedded textures)
- Alternative: DamagedHelmet.glb for better PBR material showcase

### 2. Create Directory Structure
```bash
mkdir -p /Users/adamsocki/dev/cpp/rami/assets/models
# Download Duck.glb to assets/models/
```

File path for loading: `../assets/models/Duck.glb` (relative to build directory)

## Code Changes

### File: `src/game.cpp` (Primary Changes)

#### Add Static Variables (top of file)
```c
// glTF model state
static struct GLTFModel duckModel;
static int modelLoaded = 0;

// Spawned entities
#define MAX_SPAWNED_ENTITIES 200
static struct EntityHandle spawnedEntities[MAX_SPAWNED_ENTITIES];
static int spawnedCount = 0;

// Orbit parameters
struct OrbitData {
    float radius;
    float speed;
    float height;
    float angle;
    float color_tint[3];
};
static struct OrbitData orbitData[MAX_SPAWNED_ENTITIES];

// Spawn cooldown
static double lastSpawnTime = 0.0;
static const double SPAWN_COOLDOWN = 0.1;
```

#### Modify `GameInit()` (lines 7-62)
Replace test entity creation with glTF loading:
```c
void GameInit() {
    if (!entitiesInitialized) {
        LOG_SYSTEM("Initializing game entities...\n");

        if (!rami) {
            LOG_SYSTEM("ERROR: rami is NULL\n");
            return;
        }

        // Load glTF model
        LOG_SYSTEM("Loading Duck model...\n");
        const char* modelPath = "../assets/models/Duck.glb";

        if (LoadGLTF(modelPath, &duckModel)) {
            LOG_SYSTEM("Duck model loaded successfully!\n");
            LOG_SYSTEM("  Meshes: %u\n", duckModel.mesh_count);
            LOG_SYSTEM("  Materials: %u\n", duckModel.material_count);
            LOG_SYSTEM("  Textures: %u\n", duckModel.texture_count);
            modelLoaded = 1;
        } else {
            LOG_ERROR("Failed to load Duck model from %s\n", modelPath);
            LOG_ERROR("Download from: https://github.com/KhronosGroup/glTF-Sample-Models\n");
            modelLoaded = 0;
        }

        spawnedCount = 0;
        lastSpawnTime = 0.0;
        entitiesInitialized = 1;
    }
}
```

#### Modify `GameInput()` (lines 73-89)
Add mouse click spawning:
```c
void GameInput() {
    if (!rami) return;

    // WASD camera movement (keep existing)
    int forward = glfwGetKey(rami->window, GLFW_KEY_W) == GLFW_PRESS;
    int backward = glfwGetKey(rami->window, GLFW_KEY_S) == GLFW_PRESS;
    int left = glfwGetKey(rami->window, GLFW_KEY_A) == GLFW_PRESS;
    int right = glfwGetKey(rami->window, GLFW_KEY_D) == GLFW_PRESS;
    int up = glfwGetKey(rami->window, GLFW_KEY_SPACE) == GLFW_PRESS;
    int down = glfwGetKey(rami->window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;

    ProcessCameraMovement(&rami->camera, forward, backward, left, right, up, down, rami->deltaTime);

    // Left-click to spawn entity
    if (rami->mouseButtonLeft && modelLoaded && spawnedCount < MAX_SPAWNED_ENTITIES) {
        double currentTime = glfwGetTime();
        if (currentTime - lastSpawnTime > SPAWN_COOLDOWN) {
            SpawnOrbitingEntity();
            lastSpawnTime = currentTime;
        }
    }

    // Right-click to clear all
    if (rami->mouseButtonRight) {
        ClearAllSpawned();
    }
}
```

#### Modify `GameUpdate()` (lines 91-104)
Replace enemy bouncing with orbital motion:
```c
void GameUpdate() {
    if (!entitiesInitialized || !modelLoaded) return;

    // Update orbital motion for all spawned entities
    for (int i = 0; i < spawnedCount; i++) {
        struct GameObject* obj = GetGameObject(&rami->entityManager, spawnedEntities[i]);
        if (obj) {
            // Update orbital angle
            orbitData[i].angle += orbitData[i].speed * rami->deltaTime;

            // Calculate orbital position
            obj->position.x = cosf(orbitData[i].angle) * orbitData[i].radius;
            obj->position.z = sinf(orbitData[i].angle) * orbitData[i].radius;
            obj->position.y = orbitData[i].height;
        }
    }
}
```

#### Add Helper Functions (end of file)
```c
#include <math.h>

// Random float between min and max
static float RandomFloat(float min, float max) {
    return min + ((float)rand() / RAND_MAX) * (max - min);
}

// Spawn a new orbiting entity
static void SpawnOrbitingEntity() {
    if (spawnedCount >= MAX_SPAWNED_ENTITIES) {
        LOG_SYSTEM("Max entities reached (%d)\n", MAX_SPAWNED_ENTITIES);
        return;
    }

    // Create GameObject entity
    struct EntityHandle handle = AddEntity(&rami->entityManager, EntityType_GameObject);
    if (handle.indexInInfo == -1) {
        LOG_ERROR("Failed to create entity\n");
        return;
    }

    struct GameObject* obj = GetGameObject(&rami->entityManager, handle);
    if (!obj) {
        LOG_ERROR("Failed to get GameObject\n");
        return;
    }

    // Set up orbit parameters
    int index = spawnedCount;
    orbitData[index].radius = RandomFloat(3.0f, 8.0f);
    orbitData[index].speed = RandomFloat(0.5f, 2.0f);
    orbitData[index].height = RandomFloat(-2.0f, 2.0f);
    orbitData[index].angle = RandomFloat(0.0f, 6.28318f);
    orbitData[index].color_tint[0] = RandomFloat(0.7f, 1.0f);
    orbitData[index].color_tint[1] = RandomFloat(0.7f, 1.0f);
    orbitData[index].color_tint[2] = RandomFloat(0.7f, 1.0f);

    // Set initial position
    obj->position.x = cosf(orbitData[index].angle) * orbitData[index].radius;
    obj->position.z = sinf(orbitData[index].angle) * orbitData[index].radius;
    obj->position.y = orbitData[index].height;

    // Zero velocity
    obj->velocity.vx = 0.0f;
    obj->velocity.vy = 0.0f;
    obj->velocity.vz = 0.0f;

    // Set render properties
    obj->render.r = orbitData[index].color_tint[0];
    obj->render.g = orbitData[index].color_tint[1];
    obj->render.b = orbitData[index].color_tint[2];
    obj->render.a = 1.0f;
    obj->render.size = 0.01f;  // Scale down (glTF models are often large)

    // Use first mesh and material from loaded model
    if (duckModel.mesh_count > 0) {
        obj->render.mesh_index = duckModel.mesh_indices[0];
    } else {
        obj->render.mesh_index = -1;
    }

    if (duckModel.material_count > 0) {
        obj->render.material_index = duckModel.material_indices[0];
    } else {
        obj->render.material_index = -1;
    }

    spawnedEntities[index] = handle;
    spawnedCount++;

    LOG_SYSTEM("Spawned entity %d (total: %d/%d)\n",
               index + 1, spawnedCount, MAX_SPAWNED_ENTITIES);
}

// Clear all spawned entities
static void ClearAllSpawned() {
    for (int i = 0; i < spawnedCount; i++) {
        DeleteEntity(&rami->entityManager, spawnedEntities[i]);
    }
    LOG_SYSTEM("Cleared %d entities\n", spawnedCount);
    spawnedCount = 0;
}

// Cleanup glTF resources
void GameCleanup() {
    if (modelLoaded) {
        LOG_SYSTEM("Cleaning up glTF model resources...\n");
        DestroyGLTFModel(&duckModel);
        FreeGLTFModel(&duckModel);
        modelLoaded = 0;
    }
}
```

### File: `src/rami.h` (lines 46-50)

Add GameCleanup declaration after GameInput:
```c
void GameInit();
void GameUpdate();
void GameRender();
void GameInput();
void GameCleanup();  // NEW
```

### File: `src/rami.cpp` (RamiCleanup function)

Add GameCleanup() call before entity manager cleanup:
```c
void RamiCleanup() {
    LOG_SYSTEM("Starting cleanup...\n");

    if (rami) {
        GameCleanup();  // NEW - cleanup game resources first

        LOG_SYSTEM("Cleaning up entity manager...\n");
        CleanupEntityManager(&rami->entityManager);

        // ... rest of cleanup
    }
}
```

## Testing Plan

### Phase 1: Asset Setup (5 min)
1. Create assets directory: `mkdir -p assets/models`
2. Download Duck.glb from Khronos repository
3. Verify file: `ls -lh assets/models/Duck.glb` (should be ~50KB)

### Phase 2: Build and Load Test (10 min)
1. Build with debug logs: `./build_mac.sh` (or add `-DDEBUG_SYSTEM=ON`)
2. Run application
3. Check logs for:
   - "Loading Duck model..."
   - "Duck model loaded successfully!"
   - Mesh/material/texture counts
4. If loading fails: verify file path and existence

### Phase 3: Interaction Test (10 min)
1. Left-click to spawn entities
2. Verify entities appear and orbit around origin
3. Check logs: "Spawned entity X (total: Y/200)"
4. Spawn 10-20 entities to observe motion
5. Verify different speeds, radii, heights, colors
6. Right-click to clear all entities
7. Verify entities are deleted

### Phase 4: Stress Test (5 min)
1. Hold left-click to spawn many entities (100+)
2. Monitor FPS (should maintain 60 FPS with Vulkan instancing)
3. Verify max limit at 200 entities
4. Check performance with large entity count

### Phase 5: Visual Verification (5 min)
1. Verify glTF model renders correctly (Duck texture visible)
2. Check PBR materials and lighting
3. Test camera controls (WASD, mouse look, Space/Shift)
4. Verify smooth orbital motion

## Error Handling

### Missing Model File
- If LoadGLTF fails, log error with download URL
- Set `modelLoaded = 0` to prevent spawning
- Application continues running (camera still works)

### Entity Limits
- Max 200 spawned entities (configurable via MAX_SPAWNED_ENTITIES)
- Spawn attempts beyond limit log message
- Cooldown prevents accidental spam (100ms between spawns)

### Cleanup
- GameCleanup() destroys GPU resources (meshes, materials, textures)
- FreeGLTFModel() frees CPU memory (index arrays)
- Called before entity manager cleanup to ensure proper order

## Critical Files Summary

**Primary Implementation:**
- `/Users/adamsocki/dev/cpp/rami/src/game.cpp` - All spawning, orbital motion, and demo logic

**API Changes:**
- `/Users/adamsocki/dev/cpp/rami/src/rami.h` - Add GameCleanup() declaration
- `/Users/adamsocki/dev/cpp/rami/src/rami.cpp` - Call GameCleanup() in RamiCleanup()

**Assets:**
- `/Users/adamsocki/dev/cpp/rami/assets/models/Duck.glb` - Downloaded glTF model

**Dependencies (already implemented):**
- `src/gltf_loader.h/.cpp` - LoadGLTF(), DestroyGLTFModel(), FreeGLTFModel()
- `src/entity.h/.cpp` - Entity system with GameObject type
- `src/vulkan.h/.cpp` - Rendering system with instancing

## Implementation Checklist

- [ ] Create `assets/models/` directory
- [ ] Download Duck.glb from Khronos samples
- [ ] Add static variables to game.cpp
- [ ] Modify GameInit() for glTF loading
- [ ] Modify GameInput() for mouse spawning
- [ ] Modify GameUpdate() for orbital motion
- [ ] Add SpawnOrbitingEntity() function
- [ ] Add ClearAllSpawned() function
- [ ] Add RandomFloat() helper
- [ ] Add GameCleanup() function
- [ ] Add GameCleanup() to rami.h
- [ ] Call GameCleanup() from RamiCleanup()
- [ ] Build and test model loading
- [ ] Test spawning and orbital motion
- [ ] Stress test with 100+ entities
- [ ] Verify cleanup on exit

## Expected Result

An interactive demo where:
- Clicking spawns Duck models that orbit the origin
- Each instance has unique speed, radius, height, and color
- Up to 200 instances render smoothly via Vulkan instancing
- Right-click clears all entities
- Camera controls allow full 3D navigation
- Demonstrates glTF loading, PBR materials, and entity system

**Estimated implementation time:** 60-90 minutes
