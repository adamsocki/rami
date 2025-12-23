#include "builtin_scripts.h"
#include "../level/level_data.h"
#include "../core/le_entity.h"
#include "../core/component.h"
#include "../log.h"
#include "../rami.h"
#include <GLFW/glfw3.h>
#include <math.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ============================================================================
// ROTATOR SCRIPT
// ============================================================================

void RotatorScript_Init(struct LEEntity* self, struct LevelData* level) {
    (void)level;  // unused
    LOG_SYSTEM("Rotator script initialized for entity '%s'\n", self->name);
}

void RotatorScript_Update(struct LEEntity* self, struct LevelData* level, float dt) {
    // Get transform component
    struct LEEntityHandle handle = MakeLEEntityHandle(self->index, self->generation);
    struct TransformComponent* transform = GetLETransform(&level->entity_table, &level->components, handle);
    if (!transform) return;
    
    // Get script component for params
    struct ScriptComponent* script = GetLEScript(&level->entity_table, &level->components, handle);
    if (!script || script->instance_count == 0) return;
    
    // Use first instance for params (legacy compatibility)
    float speed_x = script->instances[0].params[0];
    float speed_y = script->instances[0].params[1];
    float speed_z = script->instances[0].params[2];

    float x = transform->rotation[0];
    
    // Convert degrees to radians and apply rotation
    float deg_to_rad = (float)(M_PI / 180.0);
    transform->rotation[0] += speed_x * deg_to_rad * dt;
    transform->rotation[1] += speed_y * deg_to_rad * dt;
    transform->rotation[2] += speed_z * deg_to_rad * dt;
    
    // Wrap rotation values
    float two_pi = (float)(2.0 * M_PI);
    while (transform->rotation[0] > two_pi) transform->rotation[0] -= two_pi;
    while (transform->rotation[0] < 0) transform->rotation[0] += two_pi;
    while (transform->rotation[1] > two_pi) transform->rotation[1] -= two_pi;
    while (transform->rotation[1] < 0) transform->rotation[1] += two_pi;
    while (transform->rotation[2] > two_pi) transform->rotation[2] -= two_pi;
    while (transform->rotation[2] < 0) transform->rotation[2] += two_pi;
}

// ============================================================================
// OSCILLATOR SCRIPT
// ============================================================================

void OscillatorScript_Init(struct LEEntity* self, struct LevelData* level) {
    struct LEEntityHandle handle = MakeLEEntityHandle(self->index, self->generation);
    struct ScriptComponent* script = GetLEScript(&level->entity_table, &level->components, handle);
    struct TransformComponent* transform = GetLETransform(&level->entity_table, &level->components, handle);
    
    if (!script || !transform || script->instance_count == 0) return;
    
    // Allocate and store start position
    struct OscillatorData* data = (struct OscillatorData*)script->instances[0].script_data;
    if (data) {
        data->start_position[0] = transform->position[0];
        data->start_position[1] = transform->position[1];
        data->start_position[2] = transform->position[2];
        data->time = 0.0f;
    }
    
    LOG_SYSTEM("Oscillator script initialized for entity '%s'\n", self->name);
}

void OscillatorScript_Update(struct LEEntity* self, struct LevelData* level, float dt) {
    struct LEEntityHandle handle = MakeLEEntityHandle(self->index, self->generation);
    struct ScriptComponent* script = GetLEScript(&level->entity_table, &level->components, handle);
    struct TransformComponent* transform = GetLETransform(&level->entity_table, &level->components, handle);
    
    if (!script || !transform || script->instance_count == 0) return;
    
    struct OscillatorData* data = (struct OscillatorData*)script->instances[0].script_data;
    if (!data) return;
    
    float amp_x = script->instances[0].params[0];
    float amp_y = script->instances[0].params[1];
    float amp_z = script->instances[0].params[2];
    float freq = script->instances[0].params[3];
    float phase = script->instances[0].params[4];
    
    data->time += dt;
    float wave = sinf(data->time * freq * 2.0f * (float)M_PI + phase);
    
    transform->position[0] = data->start_position[0] + amp_x * wave;
    transform->position[1] = data->start_position[1] + amp_y * wave;
    transform->position[2] = data->start_position[2] + amp_z * wave;
}

// ============================================================================
// PLAYER CONTROLLER SCRIPT
// ============================================================================

void PlayerScript_Init(struct LEEntity* self, struct LevelData* level) {
    struct LEEntityHandle handle = MakeLEEntityHandle(self->index, self->generation);
    struct ScriptComponent* script = GetLEScript(&level->entity_table, &level->components, handle);
    
    if (!script || script->instance_count == 0) return;
    
    struct PlayerData* data = (struct PlayerData*)script->instances[0].script_data;
    if (!data) return;
    
    memset(data, 0, sizeof(struct PlayerData));
    data->grounded = 1;  // Start grounded
    data->velocity[0] = 0.0f;
    data->velocity[1] = 0.0f;
    data->velocity[2] = 0.0f;
    
    LOG_SYSTEM("Player controller initialized for entity '%s'\n", self->name);
}

void PlayerScript_Update(struct LEEntity* self, struct LevelData* level, float dt) {
    struct LEEntityHandle handle = MakeLEEntityHandle(self->index, self->generation);
    struct ScriptComponent* script = GetLEScript(&level->entity_table, &level->components, handle);
    struct TransformComponent* transform = GetLETransform(&level->entity_table, &level->components, handle);
    
    if (!script || !transform || script->instance_count == 0) return;
    if (!rami || !rami->window) return;
    
    struct PlayerData* data = (struct PlayerData*)script->instances[0].script_data;
    if (!data) return;
    
    float move_speed = script->instances[0].params[0];
    float jump_force = script->instances[0].params[1];
    float gravity = script->instances[0].params[2];
    
    if (move_speed <= 0) move_speed = 5.0f;
    if (gravity <= 0) gravity = 20.0f;

    
    
    // Input
    float move_x = 0.0f;
    float move_z = 0.0f;
    
    if (glfwGetKey(rami->window, GLFW_KEY_W) == GLFW_PRESS) move_z -= 1.0f;
    if (glfwGetKey(rami->window, GLFW_KEY_S) == GLFW_PRESS) move_z += 1.0f;
    if (glfwGetKey(rami->window, GLFW_KEY_A) == GLFW_PRESS) move_x -= 1.0f;
    if (glfwGetKey(rami->window, GLFW_KEY_D) == GLFW_PRESS) move_x += 1.0f;
    
    // Normalize diagonal movement
    float len = sqrtf(move_x * move_x + move_z * move_z);
    if (len > 0.0f) {
        move_x /= len;
        move_z /= len;
    }
    
    // Apply movement
    data->velocity[0] = move_x * move_speed;
    data->velocity[2] = move_z * move_speed;
    
    // Jump
    if (data->grounded && glfwGetKey(rami->window, GLFW_KEY_SPACE) == GLFW_PRESS) {
        data->velocity[1] = jump_force;
        data->grounded = 0;
    }
    
    // Apply gravity
    if (!data->grounded) {
        data->velocity[1] -= gravity * dt;
    }
    
    // Update position
    transform->position[0] += data->velocity[0] * dt;
    transform->position[1] += data->velocity[1] * dt;
    transform->position[2] += data->velocity[2] * dt;
    
    // Simple ground check (y = 0)
    if (transform->position[1] < 0.0f) {
        transform->position[1] = 0.0f;
        data->velocity[1] = 0.0f;
        data->grounded = 1;
    }
}

// ============================================================================
// LOOK AT SCRIPT
// ============================================================================

void LookAtScript_Update(struct LEEntity* self, struct LevelData* level, float dt) {
    struct LEEntityHandle handle = MakeLEEntityHandle(self->index, self->generation);
    struct ScriptComponent* script = GetLEScript(&level->entity_table, &level->components, handle);
    struct TransformComponent* transform = GetLETransform(&level->entity_table, &level->components, handle);
    
    if (!script || !transform || script->instance_count == 0) return;
    
    float target_x = script->instances[0].params[0];
    float target_y = script->instances[0].params[1];
    float target_z = script->instances[0].params[2];
    
    // Calculate direction to target
    float dx = target_x - transform->position[0];
    float dy = target_y - transform->position[1];
    float dz = target_z - transform->position[2];
    
    float dist_xz = sqrtf(dx * dx + dz * dz);
    
    // Calculate yaw (rotation around Y)
    float target_yaw = atan2f(dx, dz);
    
    // Calculate pitch (rotation around X)
    float target_pitch = -atan2f(dy, dist_xz);
    
    // Apply rotation (could add smoothing using params[3])
    transform->rotation[0] = target_pitch;
    transform->rotation[1] = target_yaw;
}

// ============================================================================
// TRIGGER ZONE SCRIPT
// ============================================================================

void TriggerZoneScript_TriggerEnter(struct LEEntity* self, struct LEEntity* other, struct LevelData* level) {
    LOG_SYSTEM("TriggerZone '%s': Entity '%s' entered\n", self->name, other->name);
}

void TriggerZoneScript_TriggerExit(struct LEEntity* self, struct LEEntity* other, struct LevelData* level) {
    LOG_SYSTEM("TriggerZone '%s': Entity '%s' exited\n", self->name, other->name);
}

// ============================================================================
// REGISTRATION
// ============================================================================

void RegisterBuiltinScripts(void) {
    LOG_SYSTEM("Registering built-in scripts...\n");
    
    // Rotator script
    {
        struct ScriptInfo info = CreateScriptInfo("Rotator", "Rotates entity continuously");
        AddScriptParamFloat(&info, "speed_x", 0.0f, -360.0f, 360.0f, "Rotation speed X (deg/sec)");
        AddScriptParamFloat(&info, "speed_y", 45.0f, -360.0f, 360.0f, "Rotation speed Y (deg/sec)");
        AddScriptParamFloat(&info, "speed_z", 0.0f, -360.0f, 360.0f, "Rotation speed Z (deg/sec)");
        info.init = RotatorScript_Init;
        info.update = RotatorScript_Update;
        RegisterScript(&info);
    }
    
    // Oscillator script
    {
        struct ScriptInfo info = CreateScriptInfo("Oscillator", "Moves entity back and forth");
        AddScriptParamFloat(&info, "amplitude_x", 0.0f, 0.0f, 100.0f, "Movement amplitude X");
        AddScriptParamFloat(&info, "amplitude_y", 1.0f, 0.0f, 100.0f, "Movement amplitude Y");
        AddScriptParamFloat(&info, "amplitude_z", 0.0f, 0.0f, 100.0f, "Movement amplitude Z");
        AddScriptParamFloat(&info, "frequency", 1.0f, 0.01f, 10.0f, "Oscillation frequency (Hz)");
        AddScriptParamFloat(&info, "phase", 0.0f, 0.0f, 6.28f, "Initial phase offset");
        info.init = OscillatorScript_Init;
        info.update = OscillatorScript_Update;
        info.script_data_size = sizeof(struct OscillatorData);
        RegisterScript(&info);
    }
    
    // Player controller script
    {
        struct ScriptInfo info = CreateScriptInfo("PlayerController", "Basic WASD + jump player movement");
        AddScriptParamFloat(&info, "move_speed", 5.0f, 0.0f, 50.0f, "Movement speed");
        AddScriptParamFloat(&info, "jump_force", 10.0f, 0.0f, 50.0f, "Jump force");
        AddScriptParamFloat(&info, "gravity", 10.0f, 0.0f, 100.0f, "Gravity strength");
        info.init = PlayerScript_Init;
        info.update = PlayerScript_Update;
        info.script_data_size = sizeof(struct PlayerData);
        RegisterScript(&info);
    }
    
    // Look at script
    {
        struct ScriptInfo info = CreateScriptInfo("LookAt", "Makes entity look at a target position");
        AddScriptParamFloat(&info, "target_x", 0.0f, -1000.0f, 1000.0f, "Target X position");
        AddScriptParamFloat(&info, "target_y", 0.0f, -1000.0f, 1000.0f, "Target Y position");
        AddScriptParamFloat(&info, "target_z", 0.0f, -1000.0f, 1000.0f, "Target Z position");
        AddScriptParamFloat(&info, "smooth_speed", 5.0f, 0.0f, 20.0f, "Rotation smoothing");
        info.update = LookAtScript_Update;
        RegisterScript(&info);
    }
    
    // Trigger zone script
    {
        struct ScriptInfo info = CreateScriptInfo("TriggerZone", "Logs when entities enter/exit trigger");
        info.on_trigger_enter = TriggerZoneScript_TriggerEnter;
        info.on_trigger_exit = TriggerZoneScript_TriggerExit;
        RegisterScript(&info);
    }
    
    LOG_SYSTEM("Registered %d built-in scripts\n", GetRegisteredScriptCount());
}

