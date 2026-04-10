#include <math.h>
#include <string.h>

#include "imgui.h"
#include "math_util.h"

#include "level/level_data.h"
#include "constraints.h"

#define CONSTRAINTS_PARAM_COUNT 20
#define CONSTRAINTS_EPSILON 0.0001f

struct ConstraintsModule {
    int useWorldBounds;
    float minBounds[3];
    float maxBounds[3];
    int useAngleConstraints;
    float pitchMin;
    float pitchMax;
    float yawMin;
    float yawMax;
    int useDistanceConstraints;
    float minDistance;
    float maxDistance;
    float pivotPosition[3];
    int useCollisionConstraints;
    float collisionRadius;
    int debugDraw;
};

struct ConstraintsCollisionContext {
    struct LevelData* level;
    struct ConstraintsModule* module;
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

static void ClampPositionToBounds(float* position, const float* minBounds, const float* maxBounds) {
    if (!position || !minBounds || !maxBounds) return;

    position[0] = ClampFloat(position[0], minBounds[0], maxBounds[0]);
    position[1] = ClampFloat(position[1], minBounds[1], maxBounds[1]);
    position[2] = ClampFloat(position[2], minBounds[2], maxBounds[2]);
}

static void ClampRotationToAngles(float* rotation, float pitchMin, float pitchMax,
                                  float yawMin, float yawMax) {
    if (!rotation) return;

    if (pitchMin < pitchMax) {
        rotation[0] = ClampFloat(rotation[0], pitchMin, pitchMax);
    }
    if (yawMin < yawMax) {
        rotation[1] = ClampFloat(rotation[1], yawMin, yawMax);
    }
}

static void ClampDistanceToPivot(float* position, const float* pivot, float minDistance, float maxDistance) {
    if (!position || !pivot) return;
    if (minDistance <= 0.0f && maxDistance <= 0.0f) return;

    float offset[3];
    Vec3Sub(position, pivot, offset);
    float distance = Vec3Length(offset);

    float clampedDistance = distance;
    if (maxDistance > 0.0f && distance > maxDistance) {
        clampedDistance = maxDistance;
    }
    if (minDistance > 0.0f && distance < minDistance) {
        clampedDistance = minDistance;
    }

    if (distance > CONSTRAINTS_EPSILON) {
        float scale = clampedDistance / distance;
        offset[0] *= scale;
        offset[1] *= scale;
        offset[2] *= scale;
    } else {
        offset[0] = 0.0f;
        offset[1] = 0.0f;
        offset[2] = clampedDistance;
    }

    position[0] = pivot[0] + offset[0];
    position[1] = pivot[1] + offset[1];
    position[2] = pivot[2] + offset[2];
}

static int ComputeSpherePush(const float* center, float radius, const float* cameraPos,
                             float cameraRadius, float* pushOut) {
    float toCamera[3];
    toCamera[0] = cameraPos[0] - center[0];
    toCamera[1] = cameraPos[1] - center[1];
    toCamera[2] = cameraPos[2] - center[2];

    float distance = Vec3Length(toCamera);
    float minDistance = radius + cameraRadius;
    if (distance >= minDistance) return 0;

    float pushDistance = minDistance - distance;
    if (distance > CONSTRAINTS_EPSILON) {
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
                          float cameraRadius, float* pushOut) {
    float closest[3];
    closest[0] = ClampFloat(cameraPos[0], center[0] - halfExtents[0], center[0] + halfExtents[0]);
    closest[1] = ClampFloat(cameraPos[1], center[1] - halfExtents[1], center[1] + halfExtents[1]);
    closest[2] = ClampFloat(cameraPos[2], center[2] - halfExtents[2], center[2] + halfExtents[2]);

    float toCamera[3];
    toCamera[0] = cameraPos[0] - closest[0];
    toCamera[1] = cameraPos[1] - closest[1];
    toCamera[2] = cameraPos[2] - closest[2];

    float distance = Vec3Length(toCamera);
    float minDistance = cameraRadius;
    if (distance >= minDistance) return 0;

    float pushDistance = minDistance - distance;
    if (distance > CONSTRAINTS_EPSILON) {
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

static int ComputeColliderPush(struct ConstraintsModule* module, struct ColliderComponent* collider,
                               struct TransformComponent* transform, const float* cameraPos,
                               float* pushOut) {
    if (!module || !collider || !transform || !cameraPos || !pushOut) return 0;

    float center[3];
    center[0] = transform->position[0] + collider->offset[0];
    center[1] = transform->position[1] + collider->offset[1];
    center[2] = transform->position[2] + collider->offset[2];

    switch (collider->type) {
        case Collider_Box:
            return ComputeBoxPush(center, collider->shape.box.half_extents, cameraPos,
                                  module->collisionRadius, pushOut);
        case Collider_Sphere:
            return ComputeSpherePush(center, collider->shape.sphere.radius, cameraPos,
                                     module->collisionRadius, pushOut);
        case Collider_Capsule: {
            float approxRadius = collider->shape.capsule.radius + (collider->shape.capsule.height * 0.5f);
            return ComputeSpherePush(center, approxRadius, cameraPos,
                                     module->collisionRadius, pushOut);
        }
        default:
            return 0;
    }
}

static void ConstraintsCollisionIter(struct LEEntity* entity, struct LEEntityHandle handle, void* userData) {
    struct ConstraintsCollisionContext* context = (struct ConstraintsCollisionContext*)userData;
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

static void ConstraintsModuleInit(void* moduleData) {
    struct ConstraintsModule* module = (struct ConstraintsModule*)moduleData;
    if (!module) return;

    module->useWorldBounds = 0;
    module->minBounds[0] = -1000.0f;
    module->minBounds[1] = -1000.0f;
    module->minBounds[2] = -1000.0f;
    module->maxBounds[0] = 1000.0f;
    module->maxBounds[1] = 1000.0f;
    module->maxBounds[2] = 1000.0f;
    module->useAngleConstraints = 0;
    module->pitchMin = -1.5f;
    module->pitchMax = 1.5f;
    module->yawMin = -3.14159f;
    module->yawMax = 3.14159f;
    module->useDistanceConstraints = 0;
    module->minDistance = 0.0f;
    module->maxDistance = 0.0f;
    module->pivotPosition[0] = 0.0f;
    module->pivotPosition[1] = 0.0f;
    module->pivotPosition[2] = 0.0f;
    module->useCollisionConstraints = 0;
    module->collisionRadius = 0.5f;
    module->debugDraw = 0;
}

static void ConstraintsModuleUpdate(void* moduleData, struct CameraRigComponent* rig,
                                    struct LevelData* level, float dt) {
    (void)dt;
    struct ConstraintsModule* module = (struct ConstraintsModule*)moduleData;
    if (!module || !rig) return;

    if (module->useWorldBounds) {
        ClampPositionToBounds(rig->targetPosition, module->minBounds, module->maxBounds);
        ClampPositionToBounds(rig->actualPosition, module->minBounds, module->maxBounds);
    }

    if (module->useAngleConstraints) {
        ClampRotationToAngles(rig->targetRotation, module->pitchMin, module->pitchMax,
                              module->yawMin, module->yawMax);
        ClampRotationToAngles(rig->actualRotation, module->pitchMin, module->pitchMax,
                              module->yawMin, module->yawMax);
    }

    if (module->useDistanceConstraints) {
        ClampDistanceToPivot(rig->targetPosition, module->pivotPosition,
                             module->minDistance, module->maxDistance);
        ClampDistanceToPivot(rig->actualPosition, module->pivotPosition,
                             module->minDistance, module->maxDistance);
    }

    if (module->useCollisionConstraints && level) {
        if (level->components.colliders.count == 0) return;
        struct ConstraintsCollisionContext context;
        context.level = level;
        context.module = module;
        context.cameraPosition[0] = rig->actualPosition[0];
        context.cameraPosition[1] = rig->actualPosition[1];
        context.cameraPosition[2] = rig->actualPosition[2];
        context.push[0] = 0.0f;
        context.push[1] = 0.0f;
        context.push[2] = 0.0f;

        IterateLEEntitiesWithComponent(&level->entity_table, Component_Collider,
                                       ConstraintsCollisionIter, &context);

        float pushLength = Vec3Length(context.push);
        if (pushLength > 0.0f) {
            float push[3] = {context.push[0], context.push[1], context.push[2]};
            rig->actualPosition[0] += push[0];
            rig->actualPosition[1] += push[1];
            rig->actualPosition[2] += push[2];

            float pushDir[3] = {push[0], push[1], push[2]};
            ClampVectorLength(pushDir, 1.0f);
            float velDot = Vec3Dot(rig->velocity, pushDir);
            if (velDot < 0.0f) {
                rig->velocity[0] -= pushDir[0] * velDot;
                rig->velocity[1] -= pushDir[1] * velDot;
                rig->velocity[2] -= pushDir[2] * velDot;
            }
        }
    }
}

static void ConstraintsModuleCleanup(void* moduleData) {
    (void)moduleData;
}

static void ConstraintsModuleGetParameters(void* moduleData, struct ModuleParameter* params, int* count) {
    struct ConstraintsModule* module = (struct ConstraintsModule*)moduleData;
    if (!module || !params || !count) return;

    int idx = 0;
    struct ModuleParameter* param = NULL;

    param = &params[idx++];
    strncpy(param->name, "UseWorldBounds", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = (float)module->useWorldBounds;
    param->minValue = 0.0f;
    param->maxValue = 1.0f;

    param = &params[idx++];
    strncpy(param->name, "MinX", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->minBounds[0];
    param->minValue = -10000.0f;
    param->maxValue = 0.0f;

    param = &params[idx++];
    strncpy(param->name, "MinY", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->minBounds[1];
    param->minValue = -10000.0f;
    param->maxValue = 0.0f;

    param = &params[idx++];
    strncpy(param->name, "MinZ", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->minBounds[2];
    param->minValue = -10000.0f;
    param->maxValue = 0.0f;

    param = &params[idx++];
    strncpy(param->name, "MaxX", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->maxBounds[0];
    param->minValue = 0.0f;
    param->maxValue = 10000.0f;

    param = &params[idx++];
    strncpy(param->name, "MaxY", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->maxBounds[1];
    param->minValue = 0.0f;
    param->maxValue = 10000.0f;

    param = &params[idx++];
    strncpy(param->name, "MaxZ", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->maxBounds[2];
    param->minValue = 0.0f;
    param->maxValue = 10000.0f;

    param = &params[idx++];
    strncpy(param->name, "UseAngleConstraints", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = (float)module->useAngleConstraints;
    param->minValue = 0.0f;
    param->maxValue = 1.0f;

    param = &params[idx++];
    strncpy(param->name, "PitchMin", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->pitchMin;
    param->minValue = -3.14159f;
    param->maxValue = 0.0f;

    param = &params[idx++];
    strncpy(param->name, "PitchMax", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->pitchMax;
    param->minValue = 0.0f;
    param->maxValue = 3.14159f;

    param = &params[idx++];
    strncpy(param->name, "YawMin", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->yawMin;
    param->minValue = -6.28318f;
    param->maxValue = 0.0f;

    param = &params[idx++];
    strncpy(param->name, "YawMax", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->yawMax;
    param->minValue = 0.0f;
    param->maxValue = 6.28318f;

    param = &params[idx++];
    strncpy(param->name, "UseDistanceConstraints", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = (float)module->useDistanceConstraints;
    param->minValue = 0.0f;
    param->maxValue = 1.0f;

    param = &params[idx++];
    strncpy(param->name, "MinDistance", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->minDistance;
    param->minValue = 0.0f;
    param->maxValue = 1000.0f;

    param = &params[idx++];
    strncpy(param->name, "MaxDistance", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->maxDistance;
    param->minValue = 0.0f;
    param->maxValue = 1000.0f;

    param = &params[idx++];
    strncpy(param->name, "PivotX", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->pivotPosition[0];
    param->minValue = -10000.0f;
    param->maxValue = 10000.0f;

    param = &params[idx++];
    strncpy(param->name, "PivotY", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->pivotPosition[1];
    param->minValue = -10000.0f;
    param->maxValue = 10000.0f;

    param = &params[idx++];
    strncpy(param->name, "PivotZ", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->pivotPosition[2];
    param->minValue = -10000.0f;
    param->maxValue = 10000.0f;

    param = &params[idx++];
    strncpy(param->name, "UseCollisionConstraints", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = (float)module->useCollisionConstraints;
    param->minValue = 0.0f;
    param->maxValue = 1.0f;

    param = &params[idx++];
    strncpy(param->name, "CollisionRadius", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->collisionRadius;
    param->minValue = 0.0f;
    param->maxValue = 5.0f;

    param = &params[idx++];
    strncpy(param->name, "DebugDraw", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = (float)module->debugDraw;
    param->minValue = 0.0f;
    param->maxValue = 1.0f;

    *count = idx;
}

static void ConstraintsModuleSetParameter(void* moduleData, const char* paramName, float value) {
    struct ConstraintsModule* module = (struct ConstraintsModule*)moduleData;
    if (!module || !paramName) return;

    if (strcmp(paramName, "UseWorldBounds") == 0) {
        module->useWorldBounds = value >= 0.5f ? 1 : 0;
    } else if (strcmp(paramName, "MinX") == 0) {
        module->minBounds[0] = ClampFloat(value, -10000.0f, 0.0f);
    } else if (strcmp(paramName, "MinY") == 0) {
        module->minBounds[1] = ClampFloat(value, -10000.0f, 0.0f);
    } else if (strcmp(paramName, "MinZ") == 0) {
        module->minBounds[2] = ClampFloat(value, -10000.0f, 0.0f);
    } else if (strcmp(paramName, "MaxX") == 0) {
        module->maxBounds[0] = ClampFloat(value, 0.0f, 10000.0f);
    } else if (strcmp(paramName, "MaxY") == 0) {
        module->maxBounds[1] = ClampFloat(value, 0.0f, 10000.0f);
    } else if (strcmp(paramName, "MaxZ") == 0) {
        module->maxBounds[2] = ClampFloat(value, 0.0f, 10000.0f);
    } else if (strcmp(paramName, "UseAngleConstraints") == 0) {
        module->useAngleConstraints = value >= 0.5f ? 1 : 0;
    } else if (strcmp(paramName, "PitchMin") == 0) {
        module->pitchMin = ClampFloat(value, -3.14159f, 0.0f);
    } else if (strcmp(paramName, "PitchMax") == 0) {
        module->pitchMax = ClampFloat(value, 0.0f, 3.14159f);
    } else if (strcmp(paramName, "YawMin") == 0) {
        module->yawMin = ClampFloat(value, -6.28318f, 0.0f);
    } else if (strcmp(paramName, "YawMax") == 0) {
        module->yawMax = ClampFloat(value, 0.0f, 6.28318f);
    } else if (strcmp(paramName, "UseDistanceConstraints") == 0) {
        module->useDistanceConstraints = value >= 0.5f ? 1 : 0;
    } else if (strcmp(paramName, "MinDistance") == 0) {
        module->minDistance = ClampFloat(value, 0.0f, 1000.0f);
    } else if (strcmp(paramName, "MaxDistance") == 0) {
        module->maxDistance = ClampFloat(value, 0.0f, 1000.0f);
    } else if (strcmp(paramName, "PivotX") == 0) {
        module->pivotPosition[0] = ClampFloat(value, -10000.0f, 10000.0f);
    } else if (strcmp(paramName, "PivotY") == 0) {
        module->pivotPosition[1] = ClampFloat(value, -10000.0f, 10000.0f);
    } else if (strcmp(paramName, "PivotZ") == 0) {
        module->pivotPosition[2] = ClampFloat(value, -10000.0f, 10000.0f);
    } else if (strcmp(paramName, "UseCollisionConstraints") == 0) {
        module->useCollisionConstraints = value >= 0.5f ? 1 : 0;
    } else if (strcmp(paramName, "CollisionRadius") == 0) {
        module->collisionRadius = ClampFloat(value, 0.0f, 5.0f);
    } else if (strcmp(paramName, "DebugDraw") == 0) {
        module->debugDraw = value >= 0.5f ? 1 : 0;
    }
}

static void ConstraintsModuleDrawEditorUI(void* moduleData) {
    struct ConstraintsModule* module = (struct ConstraintsModule*)moduleData;
    if (!module) return;

    bool useWorldBounds = module->useWorldBounds != 0;
    if (ImGui::Checkbox("Use World Bounds", &useWorldBounds)) {
        module->useWorldBounds = useWorldBounds ? 1 : 0;
    }
    ImGui::DragFloat3("Min Bounds", module->minBounds, 0.1f);
    ImGui::DragFloat3("Max Bounds", module->maxBounds, 0.1f);

    bool useAngles = module->useAngleConstraints != 0;
    if (ImGui::Checkbox("Use Angle Constraints", &useAngles)) {
        module->useAngleConstraints = useAngles ? 1 : 0;
    }
    ImGui::SliderFloat("Pitch Min", &module->pitchMin, -3.14159f, 0.0f);
    ImGui::SliderFloat("Pitch Max", &module->pitchMax, 0.0f, 3.14159f);
    ImGui::SliderFloat("Yaw Min", &module->yawMin, -6.28318f, 0.0f);
    ImGui::SliderFloat("Yaw Max", &module->yawMax, 0.0f, 6.28318f);

    bool useDistance = module->useDistanceConstraints != 0;
    if (ImGui::Checkbox("Use Distance Constraints", &useDistance)) {
        module->useDistanceConstraints = useDistance ? 1 : 0;
    }
    ImGui::SliderFloat("Min Distance", &module->minDistance, 0.0f, 1000.0f);
    ImGui::SliderFloat("Max Distance", &module->maxDistance, 0.0f, 1000.0f);
    ImGui::DragFloat3("Pivot Position", module->pivotPosition, 0.1f);

    bool useCollision = module->useCollisionConstraints != 0;
    if (ImGui::Checkbox("Use Collision Constraints", &useCollision)) {
        module->useCollisionConstraints = useCollision ? 1 : 0;
    }
    ImGui::SliderFloat("Collision Radius", &module->collisionRadius, 0.0f, 5.0f);

    bool debugDraw = module->debugDraw != 0;
    if (ImGui::Checkbox("Debug Draw", &debugDraw)) {
        module->debugDraw = debugDraw ? 1 : 0;
    }
}

static struct CameraModuleInterface g_constraintsModuleInterface = {
    Module_Constraints,
    "Constraints",
    sizeof(struct ConstraintsModule),
    ConstraintsModuleInit,
    ConstraintsModuleUpdate,
    ConstraintsModuleCleanup,
    ConstraintsModuleGetParameters,
    ConstraintsModuleSetParameter,
    ConstraintsModuleDrawEditorUI
};

extern "C" void RegisterConstraintsModule(void) {
    RegisterCameraModule(&g_constraintsModuleInterface);
}
