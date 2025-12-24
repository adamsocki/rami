#define GL_SILENCE_DEPRECATION

#include <math.h>

#include "../script_base.h"
#include "../script_entity_ref.h"
#include "../../level/level_data.h"
#include "../../log.h"

struct FollowTargetScript {
    SCRIPT_BASE_FIELDS;
};

static void FollowTargetScriptRegisterParams(struct ScriptInfo* info) {
    // Entity reference parameter - target entity to follow (must have Transform)
    AddScriptParamEntityRef(info, "Target", Component_Transform, 1, "Entity to follow");

    // Follow speed
    AddScriptParamFloat(info, "Speed", 2.0f, 0.0f, 20.0f, "Follow speed");

    // Minimum distance to maintain
    AddScriptParamFloat(info, "MinDistance", 1.0f, 0.0f, 10.0f, "Stop distance from target");
}

static void FollowTargetScriptOnInit(void* script_data, struct ScriptInstance* instance, struct LEEntity* self, struct LevelData* level) {
    (void)script_data;
    (void)instance;
    (void)self;
    (void)level;

    LOG_SYSTEM("FollowTarget script initialized for entity '%s'\n", self->name);
}

static void FollowTargetScriptOnUpdate(void* script_data, struct ScriptInstance* instance, struct LEEntity* self, struct LevelData* level, float dt) {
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
    float speed = GetInstanceParamFloat(instance, 2);
    float minDistance = GetInstanceParamFloat(instance, 3);

    // Calculate direction to target
    float dx = targetTransform->position[0] - selfTransform->position[0];
    float dy = targetTransform->position[1] - selfTransform->position[1];
    float dz = targetTransform->position[2] - selfTransform->position[2];

    // Calculate distance
    float distanceSq = dx*dx + dy*dy + dz*dz;
    float distance = sqrtf(distanceSq);

    // If we're already close enough, don't move
    if (distance <= minDistance) return;

    // Normalize direction
    if (distance > 0.0001f) {
        dx /= distance;
        dy /= distance;
        dz /= distance;
    }

    // Move towards target
    float moveDistance = speed * dt;
    if (moveDistance > distance - minDistance) {
        moveDistance = distance - minDistance;
    }

    selfTransform->position[0] += dx * moveDistance;
    selfTransform->position[1] += dy * moveDistance;
    selfTransform->position[2] += dz * moveDistance;
}

static const struct ScriptHooks followTargetScriptHooks = {
    FollowTargetScriptOnInit,
    FollowTargetScriptOnUpdate,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};

REGISTER_SCRIPT(FollowTargetScript, "Follow a target entity with configurable speed", FollowTargetScriptRegisterParams, &followTargetScriptHooks);
