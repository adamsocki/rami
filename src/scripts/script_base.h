#ifndef SCRIPT_BASE_H
#define SCRIPT_BASE_H

#define GL_SILENCE_DEPRECATION

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "script_registry.h"

// Script structs are expected to embed this as their first field.
struct ScriptBase {
    struct ScriptInstance* instance;
    struct LEEntity* entity;
    struct LevelData* level;
};

typedef void (*ScriptInitTyped)(void* script_data, struct ScriptInstance* instance, struct LEEntity* self, struct LevelData* level);
typedef void (*ScriptUpdateTyped)(void* script_data, struct ScriptInstance* instance, struct LEEntity* self, struct LevelData* level, float dt);
typedef void (*ScriptCleanupTyped)(void* script_data, struct ScriptInstance* instance, struct LEEntity* self, struct LevelData* level);
typedef void (*ScriptTriggerTyped)(void* script_data, struct ScriptInstance* instance, struct LEEntity* self, struct LEEntity* other, struct LevelData* level);
typedef void (*ScriptCollisionTyped)(void* script_data, struct ScriptInstance* instance, struct LEEntity* self, struct LEEntity* other, struct CollisionInfo* info, struct LevelData* level);
typedef void (*ScriptEventTyped)(void* script_data, struct ScriptInstance* instance, struct LEEntity* self, struct Event* event, struct LevelData* level);

struct ScriptHooks {
    ScriptInitTyped on_init;
    ScriptUpdateTyped on_update;
    ScriptCleanupTyped on_cleanup;
    ScriptTriggerTyped on_trigger_enter;
    ScriptTriggerTyped on_trigger_exit;
    ScriptTriggerTyped on_trigger_stay;
    ScriptCollisionTyped on_collision;
    ScriptEventTyped on_event;
};

static void ScriptBase_Bind(struct ScriptBase* base, struct ScriptInstance* instance, struct LEEntity* self, struct LevelData* level) {
    if (!base) return;
    base->instance = instance;
    base->entity = self;
    base->level = level;
}

static void* ScriptBase_GetInstanceData(struct ScriptInstance* instance, size_t size) {
    if (!instance || size == 0) return NULL;
    if (!instance->script_data) {
        instance->script_data = malloc(size);
        if (instance->script_data) {
            memset(instance->script_data, 0, size);
        }
    }
    return instance->script_data;
}

#define SCRIPT_BASE_FIELDS struct ScriptBase base
// REGISTER_SCRIPT assumes SCRIPT_TYPE begins with SCRIPT_BASE_FIELDS.

#define REGISTER_SCRIPT(SCRIPT_TYPE, DESCRIPTION, PARAMS_FN, HOOKS_PTR) \
    static void SCRIPT_TYPE##_InitBridge(struct LEEntity* self, struct LevelData* level) { \
        struct ScriptInstance* instance = GetActiveScriptInstance(); \
        struct SCRIPT_TYPE* script = (struct SCRIPT_TYPE*)ScriptBase_GetInstanceData(instance, sizeof(struct SCRIPT_TYPE)); \
        if (!script) return; \
        ScriptBase_Bind(&script->base, instance, self, level); \
        if ((HOOKS_PTR) && (HOOKS_PTR)->on_init) { \
            (HOOKS_PTR)->on_init(script, instance, self, level); \
        } \
    } \
    static void SCRIPT_TYPE##_UpdateBridge(struct LEEntity* self, struct LevelData* level, float dt) { \
        struct ScriptInstance* instance = GetActiveScriptInstance(); \
        struct SCRIPT_TYPE* script = (struct SCRIPT_TYPE*)ScriptBase_GetInstanceData(instance, sizeof(struct SCRIPT_TYPE)); \
        if (!script) return; \
        ScriptBase_Bind(&script->base, instance, self, level); \
        if ((HOOKS_PTR) && (HOOKS_PTR)->on_update) { \
            (HOOKS_PTR)->on_update(script, instance, self, level, dt); \
        } \
    } \
    static void SCRIPT_TYPE##_CleanupBridge(struct LEEntity* self, struct LevelData* level) { \
        struct ScriptInstance* instance = GetActiveScriptInstance(); \
        struct SCRIPT_TYPE* script = (struct SCRIPT_TYPE*)ScriptBase_GetInstanceData(instance, sizeof(struct SCRIPT_TYPE)); \
        if (!script) return; \
        ScriptBase_Bind(&script->base, instance, self, level); \
        if ((HOOKS_PTR) && (HOOKS_PTR)->on_cleanup) { \
            (HOOKS_PTR)->on_cleanup(script, instance, self, level); \
        } \
    } \
    static void SCRIPT_TYPE##_TriggerEnterBridge(struct LEEntity* self, struct LEEntity* other, struct LevelData* level) { \
        struct ScriptInstance* instance = GetActiveScriptInstance(); \
        struct SCRIPT_TYPE* script = (struct SCRIPT_TYPE*)ScriptBase_GetInstanceData(instance, sizeof(struct SCRIPT_TYPE)); \
        if (!script) return; \
        ScriptBase_Bind(&script->base, instance, self, level); \
        if ((HOOKS_PTR) && (HOOKS_PTR)->on_trigger_enter) { \
            (HOOKS_PTR)->on_trigger_enter(script, instance, self, other, level); \
        } \
    } \
    static void SCRIPT_TYPE##_TriggerExitBridge(struct LEEntity* self, struct LEEntity* other, struct LevelData* level) { \
        struct ScriptInstance* instance = GetActiveScriptInstance(); \
        struct SCRIPT_TYPE* script = (struct SCRIPT_TYPE*)ScriptBase_GetInstanceData(instance, sizeof(struct SCRIPT_TYPE)); \
        if (!script) return; \
        ScriptBase_Bind(&script->base, instance, self, level); \
        if ((HOOKS_PTR) && (HOOKS_PTR)->on_trigger_exit) { \
            (HOOKS_PTR)->on_trigger_exit(script, instance, self, other, level); \
        } \
    } \
    static void SCRIPT_TYPE##_TriggerStayBridge(struct LEEntity* self, struct LEEntity* other, struct LevelData* level) { \
        struct ScriptInstance* instance = GetActiveScriptInstance(); \
        struct SCRIPT_TYPE* script = (struct SCRIPT_TYPE*)ScriptBase_GetInstanceData(instance, sizeof(struct SCRIPT_TYPE)); \
        if (!script) return; \
        ScriptBase_Bind(&script->base, instance, self, level); \
        if ((HOOKS_PTR) && (HOOKS_PTR)->on_trigger_stay) { \
            (HOOKS_PTR)->on_trigger_stay(script, instance, self, other, level); \
        } \
    } \
    static void SCRIPT_TYPE##_CollisionBridge(struct LEEntity* self, struct LEEntity* other, struct CollisionInfo* info, struct LevelData* level) { \
        struct ScriptInstance* instance = GetActiveScriptInstance(); \
        struct SCRIPT_TYPE* script = (struct SCRIPT_TYPE*)ScriptBase_GetInstanceData(instance, sizeof(struct SCRIPT_TYPE)); \
        if (!script) return; \
        ScriptBase_Bind(&script->base, instance, self, level); \
        if ((HOOKS_PTR) && (HOOKS_PTR)->on_collision) { \
            (HOOKS_PTR)->on_collision(script, instance, self, other, info, level); \
        } \
    } \
    static void SCRIPT_TYPE##_EventBridge(struct LEEntity* self, struct Event* event, struct LevelData* level) { \
        struct ScriptInstance* instance = GetActiveScriptInstance(); \
        struct SCRIPT_TYPE* script = (struct SCRIPT_TYPE*)ScriptBase_GetInstanceData(instance, sizeof(struct SCRIPT_TYPE)); \
        if (!script) return; \
        ScriptBase_Bind(&script->base, instance, self, level); \
        if ((HOOKS_PTR) && (HOOKS_PTR)->on_event) { \
            (HOOKS_PTR)->on_event(script, instance, self, event, level); \
        } \
    } \
    static void SCRIPT_TYPE##_SaveState(struct ScriptInstance* instance, char* buffer, int buffer_size) { \
        if (!instance || !buffer || buffer_size <= 0) return; \
        struct SCRIPT_TYPE* script = (struct SCRIPT_TYPE*)instance->script_data; \
        if (!script) return; \
        int data_offset = (int)sizeof(struct ScriptBase); \
        int data_size = (int)sizeof(struct SCRIPT_TYPE) - data_offset; \
        if (data_size <= 0) return; \
        int copy_size = data_size; \
        if (copy_size > buffer_size) copy_size = buffer_size; \
        memcpy(buffer, ((const char*)script) + data_offset, (size_t)copy_size); \
    } \
    static void SCRIPT_TYPE##_RestoreState(struct ScriptInstance* instance, const char* buffer, int buffer_size) { \
        if (!instance || !buffer || buffer_size <= 0) return; \
        struct SCRIPT_TYPE* script = (struct SCRIPT_TYPE*)instance->script_data; \
        if (!script) return; \
        int data_offset = (int)sizeof(struct ScriptBase); \
        int data_size = (int)sizeof(struct SCRIPT_TYPE) - data_offset; \
        if (data_size <= 0) return; \
        int copy_size = data_size; \
        if (copy_size > buffer_size) copy_size = buffer_size; \
        memcpy(((char*)script) + data_offset, buffer, (size_t)copy_size); \
    } \
    void Register_##SCRIPT_TYPE(void) { \
        struct ScriptInfo info = CreateScriptInfo(#SCRIPT_TYPE, DESCRIPTION); \
        if ((HOOKS_PTR) && (HOOKS_PTR)->on_init) info.init = SCRIPT_TYPE##_InitBridge; \
        if ((HOOKS_PTR) && (HOOKS_PTR)->on_update) info.update = SCRIPT_TYPE##_UpdateBridge; \
        if ((HOOKS_PTR) && (HOOKS_PTR)->on_cleanup) info.cleanup = SCRIPT_TYPE##_CleanupBridge; \
        if ((HOOKS_PTR) && (HOOKS_PTR)->on_trigger_enter) info.on_trigger_enter = SCRIPT_TYPE##_TriggerEnterBridge; \
        if ((HOOKS_PTR) && (HOOKS_PTR)->on_trigger_exit) info.on_trigger_exit = SCRIPT_TYPE##_TriggerExitBridge; \
        if ((HOOKS_PTR) && (HOOKS_PTR)->on_trigger_stay) info.on_trigger_stay = SCRIPT_TYPE##_TriggerStayBridge; \
        if ((HOOKS_PTR) && (HOOKS_PTR)->on_collision) info.on_collision = SCRIPT_TYPE##_CollisionBridge; \
        if ((HOOKS_PTR) && (HOOKS_PTR)->on_event) info.on_event = SCRIPT_TYPE##_EventBridge; \
        info.save_state = SCRIPT_TYPE##_SaveState; \
        info.restore_state = SCRIPT_TYPE##_RestoreState; \
        info.script_data_size = (int)sizeof(struct SCRIPT_TYPE); \
        if (PARAMS_FN) { \
            PARAMS_FN(&info); \
        } \
        RegisterScript(&info); \
    }

#endif // SCRIPT_BASE_H
