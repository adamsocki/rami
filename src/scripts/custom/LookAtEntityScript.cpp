#define GL_SILENCE_DEPRECATION

#include <math.h>

#include "../script_base.h"
#include "../script_entity_ref.h"
#include "../../level/level_data.h"
#include "../../log.h"

struct LookAtEntityScript {
    SCRIPT_BASE_FIELDS;
};

static void LookAtEntityScriptRegisterParams(struct ScriptInfo* info) {
    // Entity reference parameter - target entity to look at (must have Transform)
    AddScriptParamEntityRef(info, "Target", Component_Transform, 1, "Entity to look at");

    // Smoothing factor (0 = instant, higher = smoother)
    AddScriptParamFloat(info, "Smoothing", 5.0f, 0.0f, 20.0f, "Rotation smoothing (0=instant)");
}

static void LookAtEntityScriptOnInit(void* script_data, struct ScriptInstance* instance, struct LEEntity* self, struct LevelData* level) {
    (void)script_data;
    (void)instance;
    (void)self;
    (void)level;

    LOG_SYSTEM("LookAtEntity script initialized for entity '%s'\n", self->name);
}

static void LookAtEntityScriptOnUpdate(void* script_data, struct ScriptInstance* instance, struct LEEntity* self, struct LevelData* level, float dt) {
    (void)script_data;
    if (!instance || !self || !level) return;

    // Get target entity's transform using entity reference helper
    // Param index 0 is the entity reference (uses 2 param slots internally)
    struct TransformComponent* targetTransform = GetScriptEntityRefTransform(level, instance, 0);

    // If target is invalid or deleted, do nothing
    if (!targetTransform) return;

    // Get our own transform
    struct LEEntityHandle handle = MakeLEEntityHandle(self->index, self->generation);
    struct TransformComponent* selfTransform = GetLETransform(&level->entity_table, &level->components, handle);
    if (!selfTransform) return;

    // Get parameters
    // Param index 2 because entity ref uses slots 0 and 1
    float smoothing = GetInstanceParamFloat(instance, 2);

    // Calculate direction to target
    float dx = targetTransform->position[0] - selfTransform->position[0];
    float dy = targetTransform->position[1] - selfTransform->position[1];
    float dz = targetTransform->position[2] - selfTransform->position[2];

    // Calculate distance
    float distanceSq = dx*dx + dy*dy + dz*dz;
    if (distanceSq < 0.0001f) return; // Too close or same position

    // Calculate target yaw (rotation around Y axis)
    float targetYaw = atan2f(dx, dz);

    // Calculate target pitch (rotation around X axis)
    float horizontalDistance = sqrtf(dx*dx + dz*dz);
    float targetPitch = atan2f(-dy, horizontalDistance);

    // Apply smoothing if enabled
    float currentYaw = selfTransform->rotation[1];
    float currentPitch = selfTransform->rotation[0];

    if (smoothing > 0.0f) {
        // Smooth interpolation
        float t = 1.0f - expf(-smoothing * dt);

        // Handle wrap-around for yaw (0 to 2*PI)
        float yawDiff = targetYaw - currentYaw;
        if (yawDiff > 3.14159265f) yawDiff -= 2.0f * 3.14159265f;
        if (yawDiff < -3.14159265f) yawDiff += 2.0f * 3.14159265f;

        selfTransform->rotation[1] = currentYaw + yawDiff * t;
        selfTransform->rotation[0] = currentPitch + (targetPitch - currentPitch) * t;
    } else {
        // Instant rotation
        selfTransform->rotation[1] = targetYaw;
        selfTransform->rotation[0] = targetPitch;
    }

    // Keep roll unchanged
    // selfTransform->rotation[2] stays as is
}

static const struct ScriptHooks lookAtEntityScriptHooks = {
    LookAtEntityScriptOnInit,
    LookAtEntityScriptOnUpdate,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};

REGISTER_SCRIPT(LookAtEntityScript, "Rotate to look at a target entity", LookAtEntityScriptRegisterParams, &lookAtEntityScriptHooks);
