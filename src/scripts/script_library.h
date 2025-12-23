#ifndef SCRIPT_LIBRARY_H
#define SCRIPT_LIBRARY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Forward declarations
struct LEEntity;
struct LevelData;
struct ScriptInfo;
struct ScriptInstance;
struct CollisionInfo;

// Script lifecycle callbacks
typedef void (*ScriptInitFunc)(struct LEEntity* self, struct LevelData* level);
typedef void (*ScriptUpdateFunc)(struct LEEntity* self, struct LevelData* level, float dt);
typedef void (*ScriptCleanupFunc)(struct LEEntity* self, struct LevelData* level);
typedef void (*ScriptTriggerFunc)(struct LEEntity* self, struct LEEntity* other, struct LevelData* level);
typedef void (*ScriptCollisionFunc)(struct LEEntity* self, struct LEEntity* other, struct CollisionInfo* info, struct LevelData* level);
typedef void (*ScriptEventFunc)(struct LEEntity* self, struct Event* event, struct LevelData* level);

// State persistence callbacks for hot-reload
typedef void (*ScriptSaveStateFunc)(struct ScriptInstance* instance, char* buffer, int buffer_size);
typedef void (*ScriptRestoreStateFunc)(struct ScriptInstance* instance, const char* buffer, int buffer_size);

// Script function table (vtable proxy)
struct ScriptFunctionTable {
    ScriptInitFunc init;
    ScriptUpdateFunc update;
    ScriptCleanupFunc cleanup;
    ScriptTriggerFunc on_trigger_enter;
    ScriptTriggerFunc on_trigger_exit;
    ScriptTriggerFunc on_trigger_stay;
    ScriptCollisionFunc on_collision;
    ScriptEventFunc on_event;
    ScriptSaveStateFunc save_state;
    ScriptRestoreStateFunc restore_state;
};

// Library management functions
typedef int (*RegisterScriptsFunc)(struct ScriptInfo* registry, int max_scripts);
typedef int (*GetScriptCountFunc)(void);
typedef const char* (*GetScriptNameFunc)(int index);

// Hot-reload interface
struct ScriptLibrary {
    void* handle;  // dlopen handle
    int script_count;
    int is_loaded;
};

// Library management API
int LoadScriptLibrary(const char* path);
int UnloadScriptLibrary(void);
int ReloadScriptLibrary(void);
struct ScriptFunctionTable* GetScriptFunctions(const char* script_name);

// State persistence for hot-reload
struct ScriptStateRegistry {
    struct ScriptInstance** instances;
    char* script_states;  // Serialized state buffer
    int instance_count;
    int state_stride;
};

// State registry management
void BuildScriptStateRegistry(struct LevelData* level);
void SaveAllScriptStates(void);
void RestoreAllScriptStates(void);
void ClearScriptStateRegistry(void);

// Reload request flag (set by editor, checked by main loop)
extern int g_reload_requested;

// Process script reload (called from main loop)
void ProcessScriptReload(struct GameManager* gm, struct LevelData* level);

#ifdef __cplusplus
}
#endif

#endif // SCRIPT_LIBRARY_H
