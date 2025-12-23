#ifndef SCRIPT_SYSTEM_H
#define SCRIPT_SYSTEM_H

#include "../core/game_manager.h"
#include "../core/le_entity.h"
#include "../level/level_data.h"

#ifdef __cplusplus
extern "C" {
#endif

// Script system state
struct ScriptSystemState {
    struct LevelData* level;
    int initialized;
    int scripts_initialized;  // Have all script init() been called?
};

// Global script system state
extern struct ScriptSystemState g_script_system;

// System registration
void RegisterScriptSystem(struct GameManager* gm);

// System callbacks
void ScriptSystemInit(struct GameManager* gm);
void ScriptSystemUpdate(struct GameManager* gm, float dt);
void ScriptSystemCleanup(struct GameManager* gm);

// Manual control (for level loading)
void InitializeAllScripts(struct LevelData* level);
void CleanupAllScripts(struct LevelData* level);

// Initialize a single entity's script (call after adding script component)
void InitializeEntityScript(struct LevelData* level, struct LEEntityHandle handle);
void CleanupEntityScript(struct LevelData* level, struct LEEntityHandle handle);

// Trigger callbacks (called by physics system)
void CallScriptTriggerEnter(struct LevelData* level, struct LEEntityHandle entity_a, struct LEEntityHandle entity_b);
void CallScriptTriggerExit(struct LevelData* level, struct LEEntityHandle entity_a, struct LEEntityHandle entity_b);
void CallScriptTriggerStay(struct LevelData* level, struct LEEntityHandle entity_a, struct LEEntityHandle entity_b);

// Collision callback (called by physics system)
struct CollisionInfo;
void CallScriptCollision(struct LevelData* level, struct LEEntityHandle entity_a, struct LEEntityHandle entity_b, struct CollisionInfo* info);

// Generic event callback
void CallScriptEvent(struct LevelData* level, struct LEEntityHandle entity, struct Event* event);

// Hot-reload support
void ProcessScriptReload(struct GameManager* gm, struct LevelData* level);

#ifdef __cplusplus
}
#endif

#endif // SCRIPT_SYSTEM_H

