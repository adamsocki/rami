#include <math.h>
#include <string.h>

#include "imgui.h"
#include "math_util.h"

#include "editor/debug_render.h"
#include "spring_damper.h"

#define SPRING_DAMPER_PARAM_COUNT 11

struct SpringDamperModule {
    float spring;
    float damping;
    float mass;
    float maxDisplacement;
    float maxVelocity;
    float angularSpring;
    float angularDamping;
    float angularMass;
    float maxAngularDisplacement;
    float maxAngularVelocity;
    int debugDraw;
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

static void ApplySpring(const float* target, float* actual, float* velocity,
                        float spring, float damping, float mass,
                        float maxDisplacement, float maxVelocity, float dt) {
    if (!target || !actual || !velocity) return;
    if (dt <= 0.0f) return;

    float displacement[3];
    Vec3Sub(target, actual, displacement);

    if (maxDisplacement > 0.0f) {
        ClampVectorLength(displacement, maxDisplacement);
    }

    float force[3];
    Vec3Scale(displacement, spring, force);

    float dampingForce[3];
    Vec3Scale(velocity, damping, dampingForce);

    force[0] -= dampingForce[0];
    force[1] -= dampingForce[1];
    force[2] -= dampingForce[2];

    float safeMass = mass <= 0.0f ? 0.0001f : mass;
    float acceleration[3];
    Vec3Scale(force, 1.0f / safeMass, acceleration);

    velocity[0] += acceleration[0] * dt;
    velocity[1] += acceleration[1] * dt;
    velocity[2] += acceleration[2] * dt;

    if (maxVelocity > 0.0f) {
        ClampVectorLength(velocity, maxVelocity);
    }

    actual[0] += velocity[0] * dt;
    actual[1] += velocity[1] * dt;
    actual[2] += velocity[2] * dt;
}

static void SpringDamperModuleInit(void* moduleData) {
    struct SpringDamperModule* module = (struct SpringDamperModule*)moduleData;
    if (!module) return;

    module->spring = 60.0f;
    module->damping = 12.0f;
    module->mass = 1.0f;
    module->maxDisplacement = 0.0f;
    module->maxVelocity = 0.0f;
    module->angularSpring = 50.0f;
    module->angularDamping = 10.0f;
    module->angularMass = 1.0f;
    module->maxAngularDisplacement = 0.0f;
    module->maxAngularVelocity = 0.0f;
    module->debugDraw = 0;
}

static void SpringDamperModuleUpdate(void* moduleData, struct CameraRigComponent* rig,
                                     struct LevelData* level, float dt) {
    (void)level;
    struct SpringDamperModule* module = (struct SpringDamperModule*)moduleData;
    if (!module || !rig) return;

    ApplySpring(rig->targetPosition, rig->actualPosition, rig->velocity, module->spring,
                module->damping, module->mass, module->maxDisplacement, module->maxVelocity, dt);

    ApplySpring(rig->targetRotation, rig->actualRotation, rig->angularVelocity, module->angularSpring,
                module->angularDamping, module->angularMass, module->maxAngularDisplacement,
                module->maxAngularVelocity, dt);

    if (module->debugDraw && IsDebugRendererInitialized()) {
        float color[3] = {0.2f, 0.9f, 0.2f};
        AddDebugLine(rig->actualPosition, rig->targetPosition, color);
    }
}

static void SpringDamperModuleCleanup(void* moduleData) {
    (void)moduleData;
}

static void SpringDamperModuleGetParameters(void* moduleData, struct ModuleParameter* params, int* count) {
    struct SpringDamperModule* module = (struct SpringDamperModule*)moduleData;
    if (!module || !params || !count) return;

    int idx = 0;
    struct ModuleParameter* param = NULL;

    param = &params[idx++];
    strncpy(param->name, "Spring", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->spring;
    param->minValue = 0.0f;
    param->maxValue = 200.0f;

    param = &params[idx++];
    strncpy(param->name, "Damping", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->damping;
    param->minValue = 0.0f;
    param->maxValue = 50.0f;

    param = &params[idx++];
    strncpy(param->name, "Mass", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->mass;
    param->minValue = 0.1f;
    param->maxValue = 10.0f;

    param = &params[idx++];
    strncpy(param->name, "MaxDisplacement", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->maxDisplacement;
    param->minValue = 0.0f;
    param->maxValue = 100.0f;

    param = &params[idx++];
    strncpy(param->name, "MaxVelocity", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->maxVelocity;
    param->minValue = 0.0f;
    param->maxValue = 100.0f;

    param = &params[idx++];
    strncpy(param->name, "AngularSpring", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->angularSpring;
    param->minValue = 0.0f;
    param->maxValue = 200.0f;

    param = &params[idx++];
    strncpy(param->name, "AngularDamping", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->angularDamping;
    param->minValue = 0.0f;
    param->maxValue = 50.0f;

    param = &params[idx++];
    strncpy(param->name, "AngularMass", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->angularMass;
    param->minValue = 0.1f;
    param->maxValue = 10.0f;

    param = &params[idx++];
    strncpy(param->name, "MaxAngularDisplacement", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->maxAngularDisplacement;
    param->minValue = 0.0f;
    param->maxValue = 10.0f;

    param = &params[idx++];
    strncpy(param->name, "MaxAngularVelocity", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->maxAngularVelocity;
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

static void SpringDamperModuleSetParameter(void* moduleData, const char* paramName, float value) {
    struct SpringDamperModule* module = (struct SpringDamperModule*)moduleData;
    if (!module || !paramName) return;

    if (strcmp(paramName, "Spring") == 0) {
        module->spring = ClampFloat(value, 0.0f, 200.0f);
    } else if (strcmp(paramName, "Damping") == 0) {
        module->damping = ClampFloat(value, 0.0f, 50.0f);
    } else if (strcmp(paramName, "Mass") == 0) {
        module->mass = ClampFloat(value, 0.1f, 10.0f);
    } else if (strcmp(paramName, "MaxDisplacement") == 0) {
        module->maxDisplacement = ClampFloat(value, 0.0f, 100.0f);
    } else if (strcmp(paramName, "MaxVelocity") == 0) {
        module->maxVelocity = ClampFloat(value, 0.0f, 100.0f);
    } else if (strcmp(paramName, "AngularSpring") == 0) {
        module->angularSpring = ClampFloat(value, 0.0f, 200.0f);
    } else if (strcmp(paramName, "AngularDamping") == 0) {
        module->angularDamping = ClampFloat(value, 0.0f, 50.0f);
    } else if (strcmp(paramName, "AngularMass") == 0) {
        module->angularMass = ClampFloat(value, 0.1f, 10.0f);
    } else if (strcmp(paramName, "MaxAngularDisplacement") == 0) {
        module->maxAngularDisplacement = ClampFloat(value, 0.0f, 10.0f);
    } else if (strcmp(paramName, "MaxAngularVelocity") == 0) {
        module->maxAngularVelocity = ClampFloat(value, 0.0f, 50.0f);
    } else if (strcmp(paramName, "DebugDraw") == 0) {
        module->debugDraw = value >= 0.5f ? 1 : 0;
    }
}

static void SpringDamperModuleDrawEditorUI(void* moduleData) {
    struct SpringDamperModule* module = (struct SpringDamperModule*)moduleData;
    if (!module) return;

    ImGui::SliderFloat("Spring", &module->spring, 0.0f, 200.0f);
    ImGui::SliderFloat("Damping", &module->damping, 0.0f, 50.0f);
    ImGui::SliderFloat("Mass", &module->mass, 0.1f, 10.0f);
    ImGui::SliderFloat("Max Displacement", &module->maxDisplacement, 0.0f, 100.0f);
    ImGui::SliderFloat("Max Velocity", &module->maxVelocity, 0.0f, 100.0f);
    ImGui::SliderFloat("Angular Spring", &module->angularSpring, 0.0f, 200.0f);
    ImGui::SliderFloat("Angular Damping", &module->angularDamping, 0.0f, 50.0f);
    ImGui::SliderFloat("Angular Mass", &module->angularMass, 0.1f, 10.0f);
    ImGui::SliderFloat("Max Angular Displacement", &module->maxAngularDisplacement, 0.0f, 10.0f);
    ImGui::SliderFloat("Max Angular Velocity", &module->maxAngularVelocity, 0.0f, 50.0f);

    bool debugDraw = module->debugDraw != 0;
    if (ImGui::Checkbox("Debug Draw", &debugDraw)) {
        module->debugDraw = debugDraw ? 1 : 0;
    }
}

static struct CameraModuleInterface g_springDamperModuleInterface = {
    Module_SpringDamper,
    "Spring Damper",
    sizeof(struct SpringDamperModule),
    SpringDamperModuleInit,
    SpringDamperModuleUpdate,
    SpringDamperModuleCleanup,
    SpringDamperModuleGetParameters,
    SpringDamperModuleSetParameter,
    SpringDamperModuleDrawEditorUI
};

extern "C" void RegisterSpringDamperModule(void) {
    RegisterCameraModule(&g_springDamperModuleInterface);
}
