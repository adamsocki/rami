#include "rami.h"
#include "gltf_loader.h"
#include <math.h>
#include "../external/imgui/imgui.h"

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

static int entitiesInitialized = 0;

// Forward declarations
static float RandomFloat(float min, float max);
static void SpawnOrbitingEntity();
static void ClearAllSpawned();

void GameInit() {
    // Delegate to current cartridge if one is active
    struct Cartridge* current = GetCurrentCartridge(&rami->cartridgeManager);
    if (current && current->init) {
        current->init();
        return;
    }

    // Default behavior (legacy Duck demo)
    if (!entitiesInitialized) {
        LOG_SYSTEM("Initializing game entities...\n");

        if (!rami) {
            LOG_SYSTEM("ERROR: rami is NULL\n");
            return;
        }

        // Load glTF model
        LOG_SYSTEM("Loading Duck model...\n");
        const char* modelPath = "../assets/models/Duck.glb";
        int loaded = LoadGLTF(modelPath, &duckModel);
        if (!loaded) {
            modelPath = "assets/models/Duck.glb";
            loaded = LoadGLTF(modelPath, &duckModel);
        }
        
        if (loaded) {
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

void GameRender() {
    // Delegate to current cartridge if one is active
    struct Cartridge* current = GetCurrentCartridge(&rami->cartridgeManager);
    if (current && current->render) {
        current->render();
        return;
    }

    // Default behavior (legacy Duck demo)
    rami->backgroundColor[0] = 0.1f;
    rami->backgroundColor[1] = 0.5f;
    rami->backgroundColor[2] = 0.2f;

    // Initialize entities on first render
    GameInit();

    // Test ImGui window
    if (rami->imguiInitialized) {
        ImGui::Begin("Test Window");
        ImGui::Text("ImGui is working!");
        ImGui::Text("Spawned Ducks: %d", spawnedCount);
        ImGui::Text("FPS: %.1f", 1.0 / rami->deltaTime);
        ImGui::End();
    }
}

void GameInput() {
    if (!rami) return;

    // Delegate to current cartridge if one is active
    struct Cartridge* current = GetCurrentCartridge(&rami->cartridgeManager);
    if (current && current->input) {
        current->input();
        return;
    }

    // Default behavior (legacy Duck demo)
    // WASD camera movement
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

void GameUpdate() {
    // Delegate to current cartridge if one is active
    struct Cartridge* current = GetCurrentCartridge(&rami->cartridgeManager);
    if (current && current->update) {
        current->update();
        return;
    }

    // Default behavior (legacy Duck demo)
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
    obj->render.size = 0.03f;  // Scale for visibility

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

    LOG_SYSTEM("Spawned entity %d (total: %d/%d) - mesh_index=%d, material_index=%d\n",
               index + 1, spawnedCount, MAX_SPAWNED_ENTITIES,
               obj->render.mesh_index, obj->render.material_index);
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
    // Cleanup current cartridge if one is active
    if (rami && rami->cartridgeManager.current_cartridge_index != -1) {
        struct Cartridge* current = GetCurrentCartridge(&rami->cartridgeManager);
        if (current && current->cleanup) {
            current->cleanup();
        }
    }

    // Default cleanup (legacy Duck demo)
    if (modelLoaded) {
        LOG_SYSTEM("Cleaning up glTF model resources...\n");
        DestroyGLTFModel(&duckModel);
        FreeGLTFModel(&duckModel);
        modelLoaded = 0;
    }
}
