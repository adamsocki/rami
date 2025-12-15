#ifndef BUILTIN_SCRIPTS_H
#define BUILTIN_SCRIPTS_H

#include "script_registry.h"

#ifdef __cplusplus
extern "C" {
#endif

// Register all built-in scripts
void RegisterBuiltinScripts(void);

// ============================================================================
// Rotator Script - Rotates an entity continuously
// ============================================================================
// Params:
//   0: speed_x - rotation speed around X axis (degrees/sec)
//   1: speed_y - rotation speed around Y axis (degrees/sec)
//   2: speed_z - rotation speed around Z axis (degrees/sec)
void RotatorScript_Init(struct LEEntity* self, struct LevelData* level);
void RotatorScript_Update(struct LEEntity* self, struct LevelData* level, float dt);

// ============================================================================
// Oscillator Script - Moves entity back and forth
// ============================================================================
// Params:
//   0: amplitude_x - movement amplitude X
//   1: amplitude_y - movement amplitude Y
//   2: amplitude_z - movement amplitude Z
//   3: frequency - oscillation frequency (Hz)
//   4: phase - initial phase offset
struct OscillatorData {
    float start_position[3];
    float time;
};

void OscillatorScript_Init(struct LEEntity* self, struct LevelData* level);
void OscillatorScript_Update(struct LEEntity* self, struct LevelData* level, float dt);

// ============================================================================
// Player Controller Script - Basic player movement
// ============================================================================
// Params:
//   0: move_speed - movement speed
//   1: jump_force - jump force
//   2: gravity - gravity strength
struct PlayerData {
    float velocity[3];
    int grounded;
};

void PlayerScript_Init(struct LEEntity* self, struct LevelData* level);
void PlayerScript_Update(struct LEEntity* self, struct LevelData* level, float dt);

// ============================================================================
// Look At Script - Makes entity look at a target
// ============================================================================
// Params:
//   0,1,2: target_position (vec3)
//   3: smooth_speed - rotation smoothing

void LookAtScript_Update(struct LEEntity* self, struct LevelData* level, float dt);

// ============================================================================
// Trigger Zone Script - Logs when entities enter/exit
// ============================================================================
// Demonstrates trigger callbacks

void TriggerZoneScript_TriggerEnter(struct LEEntity* self, struct LEEntity* other, struct LevelData* level);
void TriggerZoneScript_TriggerExit(struct LEEntity* self, struct LEEntity* other, struct LevelData* level);

#ifdef __cplusplus
}
#endif

#endif // BUILTIN_SCRIPTS_H

