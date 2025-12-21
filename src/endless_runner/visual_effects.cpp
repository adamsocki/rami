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
        const float RAD_TO_DEG = 180.0f / 3.14159265f;
        float fovDegrees = rami->camera.fov * RAD_TO_DEG;
        vis->fovCurrent = fovDegrees;
        vis->fovTarget = fovDegrees;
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
        const float DEG_TO_RAD = 3.14159265f / 180.0f;
        rami->camera.fov = vis->fovCurrent * DEG_TO_RAD;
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
