#include <math.h>
#include <string.h>
#include <time.h>

#include "imgui.h"
#include "math_util.h"

#include "smooth_movement.h"

#define SMOOTH_MOVEMENT_PARAM_COUNT 5
#define SMOOTH_MOVEMENT_EPSILON 0.0001f

struct SmoothMovementModule {
    float acceleration;
    float deceleration;
    float maxSpeed;
    float damping;
    float smoothingFactor;
#ifdef CAMERA_MODULE_PROFILE
    float lastUpdateMs;
#endif
};

static float ClampFloat(float value, float minValue, float maxValue) {
    if (value < minValue) return minValue;
    if (value > maxValue) return maxValue;
    return value;
}

static void ApplyDamping(float* velocity, float damping, float dt) {
    if (!velocity) return;
    if (damping <= 0.0f) return;
    if (dt <= 0.0f) return;

    float factor = 1.0f - (damping * dt);
    if (factor < 0.0f) factor = 0.0f;
    velocity[0] *= factor;
    velocity[1] *= factor;
    velocity[2] *= factor;
}

static void UpdateSmoothVector(const float* target, float* actual, float* velocity, float dt,
                               float acceleration, float deceleration, float maxSpeed,
                               float damping, float smoothingFactor) {
    if (!target || !actual || !velocity) return;
    if (dt <= 0.0f) return;

    float toTarget[3];
    Vec3Sub(target, actual, toTarget);
    float distance = Vec3Length(toTarget);

    if (distance < SMOOTH_MOVEMENT_EPSILON) {
        if (Vec3Length(velocity) < SMOOTH_MOVEMENT_EPSILON) {
            return;
        }
        ApplyDamping(velocity, damping, dt);
        actual[0] += velocity[0] * dt;
        actual[1] += velocity[1] * dt;
        actual[2] += velocity[2] * dt;
        return;
    }

    float desiredSpeed = distance * smoothingFactor;
    if (maxSpeed > 0.0f && desiredSpeed > maxSpeed) {
        desiredSpeed = maxSpeed;
    }

    float desiredVelocity[3];
    float invDistance = 1.0f / distance;
    desiredVelocity[0] = toTarget[0] * invDistance * desiredSpeed;
    desiredVelocity[1] = toTarget[1] * invDistance * desiredSpeed;
    desiredVelocity[2] = toTarget[2] * invDistance * desiredSpeed;

    float deltaV[3];
    Vec3Sub(desiredVelocity, velocity, deltaV);

    float deltaVLength = Vec3Length(deltaV);
    float currentSpeed = Vec3Length(velocity);
    float targetSpeed = Vec3Length(desiredVelocity);
    float accel = currentSpeed < targetSpeed ? acceleration : deceleration;
    if (accel < 0.0f) accel = 0.0f;

    float maxDelta = accel * dt;
    if (deltaVLength > maxDelta && deltaVLength > 0.0f) {
        float scale = maxDelta / deltaVLength;
        deltaV[0] *= scale;
        deltaV[1] *= scale;
        deltaV[2] *= scale;
    }

    velocity[0] += deltaV[0];
    velocity[1] += deltaV[1];
    velocity[2] += deltaV[2];

    ApplyDamping(velocity, damping, dt);

    actual[0] += velocity[0] * dt;
    actual[1] += velocity[1] * dt;
    actual[2] += velocity[2] * dt;
}

static void SmoothMovementModuleInit(void* moduleData) {
    struct SmoothMovementModule* module = (struct SmoothMovementModule*)moduleData;
    if (!module) return;

    module->acceleration = 25.0f;
    module->deceleration = 30.0f;
    module->maxSpeed = 12.0f;
    module->damping = 0.15f;
    module->smoothingFactor = 6.0f;
#ifdef CAMERA_MODULE_PROFILE
    module->lastUpdateMs = 0.0f;
#endif
}

static void SmoothMovementModuleUpdate(void* moduleData, struct CameraRigComponent* rig,
                                       struct LevelData* level, float dt) {
    (void)level;
    struct SmoothMovementModule* module = (struct SmoothMovementModule*)moduleData;
    if (!module || !rig) return;

#ifdef CAMERA_MODULE_PROFILE
    clock_t startTicks = clock();
#endif

    UpdateSmoothVector(rig->targetPosition, rig->actualPosition, rig->velocity, dt,
                       module->acceleration, module->deceleration, module->maxSpeed,
                       module->damping, module->smoothingFactor);

    UpdateSmoothVector(rig->targetRotation, rig->actualRotation, rig->angularVelocity, dt,
                       module->acceleration, module->deceleration, module->maxSpeed,
                       module->damping, module->smoothingFactor);

#ifdef CAMERA_MODULE_PROFILE
    clock_t endTicks = clock();
    module->lastUpdateMs = ((float)(endTicks - startTicks) * 1000.0f) / (float)CLOCKS_PER_SEC;
#endif
}

static void SmoothMovementModuleCleanup(void* moduleData) {
    (void)moduleData;
}

static void SmoothMovementModuleGetParameters(void* moduleData, struct ModuleParameter* params, int* count) {
    struct SmoothMovementModule* module = (struct SmoothMovementModule*)moduleData;
    if (!module || !params || !count) return;

    int idx = 0;
    struct ModuleParameter* param = NULL;

    param = &params[idx++];
    strncpy(param->name, "Acceleration", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->acceleration;
    param->minValue = 0.0f;
    param->maxValue = 200.0f;

    param = &params[idx++];
    strncpy(param->name, "Deceleration", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->deceleration;
    param->minValue = 0.0f;
    param->maxValue = 200.0f;

    param = &params[idx++];
    strncpy(param->name, "MaxSpeed", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->maxSpeed;
    param->minValue = 0.0f;
    param->maxValue = 100.0f;

    param = &params[idx++];
    strncpy(param->name, "Damping", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->damping;
    param->minValue = 0.0f;
    param->maxValue = 5.0f;

    param = &params[idx++];
    strncpy(param->name, "SmoothingFactor", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->smoothingFactor;
    param->minValue = 0.0f;
    param->maxValue = 20.0f;

    *count = idx;
}

static void SmoothMovementModuleSetParameter(void* moduleData, const char* paramName, float value) {
    struct SmoothMovementModule* module = (struct SmoothMovementModule*)moduleData;
    if (!module || !paramName) return;

    if (strcmp(paramName, "Acceleration") == 0) {
        module->acceleration = ClampFloat(value, 0.0f, 200.0f);
    } else if (strcmp(paramName, "Deceleration") == 0) {
        module->deceleration = ClampFloat(value, 0.0f, 200.0f);
    } else if (strcmp(paramName, "MaxSpeed") == 0) {
        module->maxSpeed = ClampFloat(value, 0.0f, 100.0f);
    } else if (strcmp(paramName, "Damping") == 0) {
        module->damping = ClampFloat(value, 0.0f, 5.0f);
    } else if (strcmp(paramName, "SmoothingFactor") == 0) {
        module->smoothingFactor = ClampFloat(value, 0.0f, 20.0f);
    }
}

static void SmoothMovementModuleDrawEditorUI(void* moduleData) {
    struct SmoothMovementModule* module = (struct SmoothMovementModule*)moduleData;
    if (!module) return;

    ImGui::SliderFloat("Acceleration", &module->acceleration, 0.0f, 200.0f);
    ImGui::SliderFloat("Deceleration", &module->deceleration, 0.0f, 200.0f);
    ImGui::SliderFloat("Max Speed", &module->maxSpeed, 0.0f, 100.0f);
    ImGui::SliderFloat("Damping", &module->damping, 0.0f, 5.0f);
    ImGui::SliderFloat("Smoothing Factor", &module->smoothingFactor, 0.0f, 20.0f);

#ifdef CAMERA_MODULE_PROFILE
    ImGui::Text("Last Update: %.3f ms", module->lastUpdateMs);
#endif
}

static struct CameraModuleInterface g_smoothMovementModuleInterface = {
    Module_SmoothMovement,
    "Smooth Movement",
    sizeof(struct SmoothMovementModule),
    SmoothMovementModuleInit,
    SmoothMovementModuleUpdate,
    SmoothMovementModuleCleanup,
    SmoothMovementModuleGetParameters,
    SmoothMovementModuleSetParameter,
    SmoothMovementModuleDrawEditorUI
};

extern "C" void RegisterSmoothMovementModule(void) {
    RegisterCameraModule(&g_smoothMovementModuleInterface);
}
