#include <math.h>
#include <string.h>

#include "imgui.h"
#include "math_util.h"

#include "editor/debug_render.h"
#include "level/level_data.h"
#include "collision_avoidance.h"

#define COLLISION_AVOIDANCE_PARAM_COUNT 5
#define COLLISION_AVOIDANCE_EPSILON 0.0001f

struct CollisionAvoidanceModule {
    float avoidanceDistance;
    float raycastLength;
    float cameraRadius;
    float maxPushSpeed;
    int debugDraw;
};

struct CollisionAvoidanceContext {
    struct LevelData* level;
    struct CollisionAvoidanceModule* module;
    float cameraPosition[3];
    float push[3];
};

static float ClampFloat(float value, float minValue, float maxValue) {
    if (value < minValue) return minValue;
    if (value > maxValue) return maxValue;
    return value;
}

static void ClampVectorLength(float* vec, float maxLength) {
    if (!vec) return;
    if (maxLength <= 0.0f) return;

    float length = Vec3Length(vec);
    if (length > maxLength && length > 0.0f) {
        float scale = maxLength / length;
        vec[0] *= scale;
        vec[1] *= scale;
        vec[2] *= scale;
    }
}

static int ComputeSpherePush(const float* center, float radius, const float* cameraPos,
                             float cameraRadius, float avoidanceDistance, float* pushOut) {
    float toCamera[3];
    toCamera[0] = cameraPos[0] - center[0];
    toCamera[1] = cameraPos[1] - center[1];
    toCamera[2] = cameraPos[2] - center[2];

    float distance = Vec3Length(toCamera);
    float minDistance = radius + cameraRadius + avoidanceDistance;
    if (distance >= minDistance) return 0;

    float pushDistance = minDistance - distance;
    if (distance > COLLISION_AVOIDANCE_EPSILON) {
        float scale = pushDistance / distance;
        pushOut[0] = toCamera[0] * scale;
        pushOut[1] = toCamera[1] * scale;
        pushOut[2] = toCamera[2] * scale;
    } else {
        pushOut[0] = 0.0f;
        pushOut[1] = pushDistance;
        pushOut[2] = 0.0f;
    }

    return 1;
}

static int ComputeBoxPush(const float* center, const float* halfExtents, const float* cameraPos,
                          float cameraRadius, float avoidanceDistance, float* pushOut) {
    float closest[3];
    closest[0] = ClampFloat(cameraPos[0], center[0] - halfExtents[0], center[0] + halfExtents[0]);
    closest[1] = ClampFloat(cameraPos[1], center[1] - halfExtents[1], center[1] + halfExtents[1]);
    closest[2] = ClampFloat(cameraPos[2], center[2] - halfExtents[2], center[2] + halfExtents[2]);

    float toCamera[3];
    toCamera[0] = cameraPos[0] - closest[0];
    toCamera[1] = cameraPos[1] - closest[1];
    toCamera[2] = cameraPos[2] - closest[2];

    float distance = Vec3Length(toCamera);
    float minDistance = cameraRadius + avoidanceDistance;
    if (distance >= minDistance) return 0;

    float pushDistance = minDistance - distance;
    if (distance > COLLISION_AVOIDANCE_EPSILON) {
        float scale = pushDistance / distance;
        pushOut[0] = toCamera[0] * scale;
        pushOut[1] = toCamera[1] * scale;
        pushOut[2] = toCamera[2] * scale;
    } else {
        pushOut[0] = 0.0f;
        pushOut[1] = pushDistance;
        pushOut[2] = 0.0f;
    }

    return 1;
}

static int ComputeColliderPush(struct CollisionAvoidanceModule* module, struct ColliderComponent* collider,
                               struct TransformComponent* transform, const float* cameraPos,
                               float* pushOut) {
    if (!module || !collider || !transform || !cameraPos || !pushOut) return 0;

    float center[3];
    center[0] = transform->position[0] + collider->offset[0];
    center[1] = transform->position[1] + collider->offset[1];
    center[2] = transform->position[2] + collider->offset[2];

    float maxRange = module->raycastLength;
    if (maxRange > 0.0f) {
        float toCenter[3];
        toCenter[0] = center[0] - cameraPos[0];
        toCenter[1] = center[1] - cameraPos[1];
        toCenter[2] = center[2] - cameraPos[2];
        float distance = Vec3Length(toCenter);
        if (distance > maxRange + module->cameraRadius + module->avoidanceDistance) {
            return 0;
        }
    }

    switch (collider->type) {
        case Collider_Box:
            return ComputeBoxPush(center, collider->shape.box.half_extents, cameraPos,
                                  module->cameraRadius, module->avoidanceDistance, pushOut);
        case Collider_Sphere:
            return ComputeSpherePush(center, collider->shape.sphere.radius, cameraPos,
                                     module->cameraRadius, module->avoidanceDistance, pushOut);
        case Collider_Capsule: {
            float approxRadius = collider->shape.capsule.radius + (collider->shape.capsule.height * 0.5f);
            return ComputeSpherePush(center, approxRadius, cameraPos,
                                     module->cameraRadius, module->avoidanceDistance, pushOut);
        }
        default:
            return 0;
    }
}

static void CollisionAvoidanceIter(struct LEEntity* entity, struct LEEntityHandle handle, void* userData) {
    struct CollisionAvoidanceContext* context = (struct CollisionAvoidanceContext*)userData;
    if (!context || !context->level || !context->module) return;
    if (!entity || !entity->active) return;

    struct ColliderComponent* collider = GetLECollider(&context->level->entity_table,
                                                       &context->level->components, handle);
    struct TransformComponent* transform = GetLETransform(&context->level->entity_table,
                                                          &context->level->components, handle);
    if (!collider || !transform) return;
    if (!collider->header.enabled) return;
    if (collider->is_trigger) return;

    float push[3] = {0.0f, 0.0f, 0.0f};
    if (ComputeColliderPush(context->module, collider, transform, context->cameraPosition, push)) {
        context->push[0] += push[0];
        context->push[1] += push[1];
        context->push[2] += push[2];
    }
}

static void CollisionAvoidanceModuleInit(void* moduleData) {
    struct CollisionAvoidanceModule* module = (struct CollisionAvoidanceModule*)moduleData;
    if (!module) return;

    module->avoidanceDistance = 0.25f;
    module->raycastLength = 8.0f;
    module->cameraRadius = 0.5f;
    module->maxPushSpeed = 0.0f;
    module->debugDraw = 0;
}

static void CollisionAvoidanceModuleUpdate(void* moduleData, struct CameraRigComponent* rig,
                                           struct LevelData* level, float dt) {
    struct CollisionAvoidanceModule* module = (struct CollisionAvoidanceModule*)moduleData;
    if (!module || !rig || !level) return;
    if (level->components.colliders.count == 0) return;

    struct CollisionAvoidanceContext context;
    context.level = level;
    context.module = module;
    context.cameraPosition[0] = rig->actualPosition[0];
    context.cameraPosition[1] = rig->actualPosition[1];
    context.cameraPosition[2] = rig->actualPosition[2];
    context.push[0] = 0.0f;
    context.push[1] = 0.0f;
    context.push[2] = 0.0f;

    IterateLEEntitiesWithComponent(&level->entity_table, Component_Collider,
                                   CollisionAvoidanceIter, &context);

    float pushLength = Vec3Length(context.push);
    if (pushLength > 0.0f) {
        float push[3] = {context.push[0], context.push[1], context.push[2]};
        if (module->maxPushSpeed > 0.0f && dt > 0.0f) {
            ClampVectorLength(push, module->maxPushSpeed * dt);
        }

        float before[3] = {rig->actualPosition[0], rig->actualPosition[1], rig->actualPosition[2]};
        rig->actualPosition[0] += push[0];
        rig->actualPosition[1] += push[1];
        rig->actualPosition[2] += push[2];

        float pushDir[3] = {push[0], push[1], push[2]};
        float pushDirLength = Vec3Length(pushDir);
        if (pushDirLength > COLLISION_AVOIDANCE_EPSILON) {
            float invLen = 1.0f / pushDirLength;
            pushDir[0] *= invLen;
            pushDir[1] *= invLen;
            pushDir[2] *= invLen;

            float velDot = Vec3Dot(rig->velocity, pushDir);
            if (velDot < 0.0f) {
                rig->velocity[0] -= pushDir[0] * velDot;
                rig->velocity[1] -= pushDir[1] * velDot;
                rig->velocity[2] -= pushDir[2] * velDot;
            }
        }

        if (module->debugDraw && IsDebugRendererInitialized()) {
            float color[3] = {0.9f, 0.6f, 0.2f};
            AddDebugLine(before, rig->actualPosition, color);
        }
    }
}

static void CollisionAvoidanceModuleCleanup(void* moduleData) {
    (void)moduleData;
}

static void CollisionAvoidanceModuleGetParameters(void* moduleData, struct ModuleParameter* params, int* count) {
    struct CollisionAvoidanceModule* module = (struct CollisionAvoidanceModule*)moduleData;
    if (!module || !params || !count) return;

    int idx = 0;
    struct ModuleParameter* param = NULL;

    param = &params[idx++];
    strncpy(param->name, "AvoidanceDistance", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->avoidanceDistance;
    param->minValue = 0.0f;
    param->maxValue = 5.0f;

    param = &params[idx++];
    strncpy(param->name, "RaycastLength", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->raycastLength;
    param->minValue = 0.0f;
    param->maxValue = 100.0f;

    param = &params[idx++];
    strncpy(param->name, "CameraRadius", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->cameraRadius;
    param->minValue = 0.0f;
    param->maxValue = 5.0f;

    param = &params[idx++];
    strncpy(param->name, "MaxPushSpeed", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->maxPushSpeed;
    param->minValue = 0.0f;
    param->maxValue = 50.0f;

    param = &params[idx++];
    strncpy(param->name, "DebugDraw", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = (float)module->debugDraw;
    param->minValue = 0.0f;
    param->maxValue = 1.0f;

    *count = idx;
}

static void CollisionAvoidanceModuleSetParameter(void* moduleData, const char* paramName, float value) {
    struct CollisionAvoidanceModule* module = (struct CollisionAvoidanceModule*)moduleData;
    if (!module || !paramName) return;

    if (strcmp(paramName, "AvoidanceDistance") == 0) {
        module->avoidanceDistance = ClampFloat(value, 0.0f, 5.0f);
    } else if (strcmp(paramName, "RaycastLength") == 0) {
        module->raycastLength = ClampFloat(value, 0.0f, 100.0f);
    } else if (strcmp(paramName, "CameraRadius") == 0) {
        module->cameraRadius = ClampFloat(value, 0.0f, 5.0f);
    } else if (strcmp(paramName, "MaxPushSpeed") == 0) {
        module->maxPushSpeed = ClampFloat(value, 0.0f, 50.0f);
    } else if (strcmp(paramName, "DebugDraw") == 0) {
        module->debugDraw = value >= 0.5f ? 1 : 0;
    }
}

static void CollisionAvoidanceModuleDrawEditorUI(void* moduleData) {
    struct CollisionAvoidanceModule* module = (struct CollisionAvoidanceModule*)moduleData;
    if (!module) return;

    ImGui::SliderFloat("Avoidance Distance", &module->avoidanceDistance, 0.0f, 5.0f);
    ImGui::SliderFloat("Raycast Length", &module->raycastLength, 0.0f, 100.0f);
    ImGui::SliderFloat("Camera Radius", &module->cameraRadius, 0.0f, 5.0f);
    ImGui::SliderFloat("Max Push Speed", &module->maxPushSpeed, 0.0f, 50.0f);

    bool debugDraw = module->debugDraw != 0;
    if (ImGui::Checkbox("Debug Draw", &debugDraw)) {
        module->debugDraw = debugDraw ? 1 : 0;
    }
}

static struct CameraModuleInterface g_collisionAvoidanceModuleInterface = {
    Module_CollisionAvoidance,
    "Collision Avoidance",
    sizeof(struct CollisionAvoidanceModule),
    CollisionAvoidanceModuleInit,
    CollisionAvoidanceModuleUpdate,
    CollisionAvoidanceModuleCleanup,
    CollisionAvoidanceModuleGetParameters,
    CollisionAvoidanceModuleSetParameter,
    CollisionAvoidanceModuleDrawEditorUI
};

extern "C" void RegisterCollisionAvoidanceModule(void) {
    RegisterCameraModule(&g_collisionAvoidanceModuleInterface);
}
