#ifndef SCRIPT_REGISTRY_H
#define SCRIPT_REGISTRY_H

#include "../core/le_entity.h"
#include "../core/component.h"
#include "../core/entity_reference.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_SCRIPTS 128
#define SCRIPT_NAME_LEN 64
#define MAX_SCRIPT_PARAMS 16
#define PARAM_NAME_LEN 32

// Forward declarations
struct LevelData;
struct Event;
struct CollisionInfo;

// Script callback function types
typedef void (*ScriptInitFunc)(struct LEEntity* self, struct LevelData* level);
typedef void (*ScriptUpdateFunc)(struct LEEntity* self, struct LevelData* level, float dt);
typedef void (*ScriptCleanupFunc)(struct LEEntity* self, struct LevelData* level);
typedef void (*ScriptTriggerFunc)(struct LEEntity* self, struct LEEntity* other, struct LevelData* level);
typedef void (*ScriptCollisionFunc)(struct LEEntity* self, struct LEEntity* other, struct CollisionInfo* info, struct LevelData* level);
typedef void (*ScriptEventFunc)(struct LEEntity* self, struct Event* event, struct LevelData* level);

// State persistence callbacks for hot-reload
typedef void (*ScriptSaveStateFunc)(struct ScriptInstance* instance, char* buffer, int buffer_size);
typedef void (*ScriptRestoreStateFunc)(struct ScriptInstance* instance, const char* buffer, int buffer_size);

// State persistence callbacks for hot-reload
typedef void (*ScriptSaveStateFunc)(struct ScriptInstance* instance, char* buffer, int buffer_size);
typedef void (*ScriptRestoreStateFunc)(struct ScriptInstance* instance, const char* buffer, int buffer_size);

// Collision info passed to collision callbacks
struct CollisionInfo {
    float contact_point[3];
    float contact_normal[3];
    float penetration_depth;
};

// Script parameter types for editor
enum ScriptParamType {
    ParamType_Float,
    ParamType_Int,
    ParamType_Bool,
    ParamType_Vec3,
    ParamType_String,

    // Entity reference types
    ParamType_EntityRef,           // Any entity
    ParamType_EntityRefTransform,  // Entity with Transform
    ParamType_EntityRefRender,     // Entity with Render component
    ParamType_EntityRefScript,     // Entity with Script component
    ParamType_EntityRefCollider,   // Entity with Collider component
    ParamType_EntityRefCamera      // Entity with Camera component
};

// Script parameter definition for editor
struct ScriptParamDef {
    char name[PARAM_NAME_LEN];
    enum ScriptParamType type;
    float default_value;         // For float/int/bool
    float min_value;             // For numeric types
    float max_value;             // For numeric types
    char description[64];        // Tooltip for editor

    // Entity reference fields
    enum ComponentType component_filter;  // Required component for ref types
    int allow_none;                       // Allow "None" selection
};

// Script info - defines a script type
struct ScriptInfo {
    char name[SCRIPT_NAME_LEN];
    char description[128];       // For editor tooltip
    
    // Lifecycle callbacks
    ScriptInitFunc init;
    ScriptUpdateFunc update;
    ScriptCleanupFunc cleanup;
    
    // Direct callbacks (common events - called by physics system)
    ScriptTriggerFunc on_trigger_enter;
    ScriptTriggerFunc on_trigger_exit;
    ScriptTriggerFunc on_trigger_stay;
    ScriptCollisionFunc on_collision;
    
    // Generic event handler (for custom events)
    ScriptEventFunc on_event;
    
    // State persistence callbacks for hot-reload
    ScriptSaveStateFunc save_state;
    ScriptRestoreStateFunc restore_state;
    
    // Editor metadata for parameters
    struct ScriptParamDef params[MAX_SCRIPT_PARAMS];
    int param_count;
    
    // Script data size (for runtime allocation)
    int script_data_size;
};

// Script registry
struct ScriptRegistry {
    struct ScriptInfo scripts[MAX_SCRIPTS];
    int script_count;
};

// Global script registry
extern struct ScriptRegistry g_script_registry;

// Registry management
void InitScriptRegistry(void);
void ClearScriptRegistry(void);

// Active script instance (set by script system for per-instance callbacks)
void SetActiveScriptInstance(struct ScriptInstance* instance);
struct ScriptInstance* GetActiveScriptInstance(void);

// Script registration
int RegisterScript(struct ScriptInfo* info);
struct ScriptInfo* FindScript(const char* name);
int GetScriptIndex(const char* name);

// Get all registered scripts (for editor dropdown)
int GetRegisteredScriptCount(void);
struct ScriptInfo* GetScriptByIndex(int index);

// Helper to create a basic ScriptInfo
struct ScriptInfo CreateScriptInfo(const char* name, const char* description);

// Add parameter to script info
void AddScriptParamFloat(struct ScriptInfo* info, const char* name, float default_val, float min_val, float max_val, const char* desc);
void AddScriptParamInt(struct ScriptInfo* info, const char* name, int default_val, int min_val, int max_val, const char* desc);
void AddScriptParamBool(struct ScriptInfo* info, const char* name, int default_val, const char* desc);
void AddScriptParamVec3(struct ScriptInfo* info, const char* name, const char* desc);
void AddScriptParamEntityRef(struct ScriptInfo* info, const char* name, enum ComponentType component_filter, int allow_none, const char* desc);

// Get parameter value from script component (legacy - works with first instance)
float GetScriptParamFloat(struct ScriptComponent* script, int param_index);
int GetScriptParamInt(struct ScriptComponent* script, int param_index);
int GetScriptParamBool(struct ScriptComponent* script, int param_index);
void GetScriptParamVec3(struct ScriptComponent* script, int param_index, float* out_vec);
void SetScriptParamFloat(struct ScriptComponent* script, int param_index, float value);
void SetScriptParamVec3(struct ScriptComponent* script, int param_index, float x, float y, float z);

// Get parameter value from script instance (new - works with specific instance)
float GetInstanceParamFloat(struct ScriptInstance* instance, int param_index);
int GetInstanceParamInt(struct ScriptInstance* instance, int param_index);
int GetInstanceParamBool(struct ScriptInstance* instance, int param_index);
void GetInstanceParamVec3(struct ScriptInstance* instance, int param_index, float* out_vec);
void SetInstanceParamFloat(struct ScriptInstance* instance, int param_index, float value);
void SetInstanceParamVec3(struct ScriptInstance* instance, int param_index, float x, float y, float z);

// Entity reference encoding/decoding (uses 2 param slots)
void EncodeEntityReferenceInParams(struct ScriptInstance* instance, int param_index, const struct EntityReference* ref);
struct EntityReference DecodeEntityReferenceFromParams(const struct ScriptInstance* instance, int param_index, enum ComponentType component_filter);

// Allocate script runtime data
void* AllocateScriptData(struct ScriptComponent* script, struct ScriptInfo* info);
void FreeScriptData(struct ScriptComponent* script);
void* AllocateInstanceData(struct ScriptInstance* instance, struct ScriptInfo* info);
void FreeInstanceData(struct ScriptInstance* instance);

// Register all built-in scripts
void RegisterBuiltinScripts(void);

#ifdef __cplusplus
}
#endif

#endif // SCRIPT_REGISTRY_H
