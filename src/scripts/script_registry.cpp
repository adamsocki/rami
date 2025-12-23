#include "script_registry.h"
#include "../log.h"
#include <string.h>
#include <stdlib.h>

// Global script registry instance
struct ScriptRegistry g_script_registry;
static struct ScriptInstance* g_active_script_instance = NULL;

void InitScriptRegistry(void) {
    memset(&g_script_registry, 0, sizeof(g_script_registry));
    LOG_SYSTEM("Script registry initialized\n");
}

void ClearScriptRegistry(void) {
    g_script_registry.script_count = 0;
    LOG_SYSTEM("Script registry cleared\n");
}

void SetActiveScriptInstance(struct ScriptInstance* instance) {
    g_active_script_instance = instance;
}

struct ScriptInstance* GetActiveScriptInstance(void) {
    return g_active_script_instance;
}

int RegisterScript(struct ScriptInfo* info) {
    if (!info || !info->name[0]) {
        LOG_ERROR("RegisterScript: Invalid script info\n");
        return -1;
    }
    
    if (g_script_registry.script_count >= MAX_SCRIPTS) {
        LOG_ERROR("RegisterScript: Registry full (max %d scripts)\n", MAX_SCRIPTS);
        return -1;
    }
    
    // Check for duplicate
    if (FindScript(info->name) != NULL) {
        LOG_ERROR("RegisterScript: Script '%s' already registered\n", info->name);
        return -1;
    }
    
    int index = g_script_registry.script_count++;
    g_script_registry.scripts[index] = *info;
    
    LOG_SYSTEM("Registered script: %s\n", info->name);
    return index;
}

struct ScriptInfo* FindScript(const char* name) {
    if (!name) return NULL;
    
    for (int i = 0; i < g_script_registry.script_count; i++) {
        if (strcmp(g_script_registry.scripts[i].name, name) == 0) {
            return &g_script_registry.scripts[i];
        }
    }
    return NULL;
}

int GetScriptIndex(const char* name) {
    if (!name) return -1;
    
    for (int i = 0; i < g_script_registry.script_count; i++) {
        if (strcmp(g_script_registry.scripts[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

int GetRegisteredScriptCount(void) {
    return g_script_registry.script_count;
}

struct ScriptInfo* GetScriptByIndex(int index) {
    if (index < 0 || index >= g_script_registry.script_count) {
        return NULL;
    }
    return &g_script_registry.scripts[index];
}

struct ScriptInfo CreateScriptInfo(const char* name, const char* description) {
    struct ScriptInfo info;
    memset(&info, 0, sizeof(info));
    
    if (name) {
        strncpy(info.name, name, SCRIPT_NAME_LEN - 1);
        info.name[SCRIPT_NAME_LEN - 1] = '\0';
    }
    
    if (description) {
        strncpy(info.description, description, sizeof(info.description) - 1);
        info.description[sizeof(info.description) - 1] = '\0';
    }
    
    return info;
}

void AddScriptParamFloat(struct ScriptInfo* info, const char* name, float default_val, float min_val, float max_val, const char* desc) {
    if (!info || info->param_count >= MAX_SCRIPT_PARAMS) return;
    
    struct ScriptParamDef* param = &info->params[info->param_count++];
    strncpy(param->name, name, PARAM_NAME_LEN - 1);
    param->type = ParamType_Float;
    param->default_value = default_val;
    param->min_value = min_val;
    param->max_value = max_val;
    if (desc) {
        strncpy(param->description, desc, sizeof(param->description) - 1);
    }
}

void AddScriptParamInt(struct ScriptInfo* info, const char* name, int default_val, int min_val, int max_val, const char* desc) {
    if (!info || info->param_count >= MAX_SCRIPT_PARAMS) return;
    
    struct ScriptParamDef* param = &info->params[info->param_count++];
    strncpy(param->name, name, PARAM_NAME_LEN - 1);
    param->type = ParamType_Int;
    param->default_value = (float)default_val;
    param->min_value = (float)min_val;
    param->max_value = (float)max_val;
    if (desc) {
        strncpy(param->description, desc, sizeof(param->description) - 1);
    }
}

void AddScriptParamBool(struct ScriptInfo* info, const char* name, int default_val, const char* desc) {
    if (!info || info->param_count >= MAX_SCRIPT_PARAMS) return;
    
    struct ScriptParamDef* param = &info->params[info->param_count++];
    strncpy(param->name, name, PARAM_NAME_LEN - 1);
    param->type = ParamType_Bool;
    param->default_value = default_val ? 1.0f : 0.0f;
    param->min_value = 0.0f;
    param->max_value = 1.0f;
    if (desc) {
        strncpy(param->description, desc, sizeof(param->description) - 1);
    }
}

void AddScriptParamVec3(struct ScriptInfo* info, const char* name, const char* desc) {
    if (!info || info->param_count >= MAX_SCRIPT_PARAMS) return;
    
    // Vec3 takes 3 consecutive param slots
    if (info->param_count + 3 > MAX_SCRIPT_PARAMS) return;
    
    struct ScriptParamDef* param = &info->params[info->param_count++];
    strncpy(param->name, name, PARAM_NAME_LEN - 1);
    param->type = ParamType_Vec3;
    param->default_value = 0.0f;
    if (desc) {
        strncpy(param->description, desc, sizeof(param->description) - 1);
    }
    
    // Reserve next 2 slots for Y and Z (internally)
    info->param_count += 2;
}

// Legacy functions for backward compatibility (work with first instance)
float GetScriptParamFloat(struct ScriptComponent* script, int param_index) {
    if (!script || param_index < 0 || param_index >= MAX_SCRIPT_PARAMS) {
        return 0.0f;
    }
    if (script->instance_count > 0) {
        return script->instances[0].params[param_index];
    }
    return 0.0f;
}

int GetScriptParamInt(struct ScriptComponent* script, int param_index) {
    if (!script || param_index < 0 || param_index >= MAX_SCRIPT_PARAMS) {
        return 0;
    }
    if (script->instance_count > 0) {
        return (int)script->instances[0].params[param_index];
    }
    return 0;
}

int GetScriptParamBool(struct ScriptComponent* script, int param_index) {
    if (!script || param_index < 0 || param_index >= MAX_SCRIPT_PARAMS) {
        return 0;
    }
    if (script->instance_count > 0) {
        return script->instances[0].params[param_index] != 0.0f;
    }
    return 0;
}

void GetScriptParamVec3(struct ScriptComponent* script, int param_index, float* out_vec) {
    if (!out_vec) {
        out_vec[0] = out_vec[1] = out_vec[2] = 0.0f;
        return;
    }
    if (!script || param_index < 0 || param_index + 2 >= MAX_SCRIPT_PARAMS) {
        out_vec[0] = out_vec[1] = out_vec[2] = 0.0f;
        return;
    }
    if (script->instance_count > 0) {
        out_vec[0] = script->instances[0].params[param_index];
        out_vec[1] = script->instances[0].params[param_index + 1];
        out_vec[2] = script->instances[0].params[param_index + 2];
    } else {
        out_vec[0] = out_vec[1] = out_vec[2] = 0.0f;
    }
}

void SetScriptParamFloat(struct ScriptComponent* script, int param_index, float value) {
    if (!script || param_index < 0 || param_index >= MAX_SCRIPT_PARAMS) {
        return;
    }
    if (script->instance_count > 0) {
        script->instances[0].params[param_index] = value;
    }
}

void SetScriptParamVec3(struct ScriptComponent* script, int param_index, float x, float y, float z) {
    if (!script || param_index < 0 || param_index + 2 >= MAX_SCRIPT_PARAMS) {
        return;
    }
    if (script->instance_count > 0) {
        script->instances[0].params[param_index] = x;
        script->instances[0].params[param_index + 1] = y;
        script->instances[0].params[param_index + 2] = z;
    }
}

// New functions for working with ScriptInstance directly
float GetInstanceParamFloat(struct ScriptInstance* instance, int param_index) {
    if (!instance || param_index < 0 || param_index >= MAX_SCRIPT_PARAMS) {
        return 0.0f;
    }
    return instance->params[param_index];
}

int GetInstanceParamInt(struct ScriptInstance* instance, int param_index) {
    if (!instance || param_index < 0 || param_index >= MAX_SCRIPT_PARAMS) {
        return 0;
    }
    return (int)instance->params[param_index];
}

int GetInstanceParamBool(struct ScriptInstance* instance, int param_index) {
    if (!instance || param_index < 0 || param_index >= MAX_SCRIPT_PARAMS) {
        return 0;
    }
    return instance->params[param_index] != 0.0f;
}

void GetInstanceParamVec3(struct ScriptInstance* instance, int param_index, float* out_vec) {
    if (!instance || !out_vec || param_index < 0 || param_index + 2 >= MAX_SCRIPT_PARAMS) {
        if (out_vec) {
            out_vec[0] = out_vec[1] = out_vec[2] = 0.0f;
        }
        return;
    }
    out_vec[0] = instance->params[param_index];
    out_vec[1] = instance->params[param_index + 1];
    out_vec[2] = instance->params[param_index + 2];
}

void SetInstanceParamFloat(struct ScriptInstance* instance, int param_index, float value) {
    if (!instance || param_index < 0 || param_index >= MAX_SCRIPT_PARAMS) {
        return;
    }
    instance->params[param_index] = value;
}

void SetInstanceParamVec3(struct ScriptInstance* instance, int param_index, float x, float y, float z) {
    if (!instance || param_index < 0 || param_index + 2 >= MAX_SCRIPT_PARAMS) {
        return;
    }
    instance->params[param_index] = x;
    instance->params[param_index + 1] = y;
    instance->params[param_index + 2] = z;
}

void* AllocateScriptData(struct ScriptComponent* script, struct ScriptInfo* info) {
    if (!script || !info || info->script_data_size <= 0) {
        return NULL;
    }
    
    // For backward compatibility, allocate data for first instance
    if (script->instance_count > 0 && !script->instances[0].script_data) {
        script->instances[0].script_data = malloc(info->script_data_size);
        if (script->instances[0].script_data) {
            memset(script->instances[0].script_data, 0, info->script_data_size);
        }
        return script->instances[0].script_data;
    }
    
    return NULL;
}

void* AllocateInstanceData(struct ScriptInstance* instance, struct ScriptInfo* info) {
    if (!instance || !info || info->script_data_size <= 0) {
        return NULL;
    }
    
    // Free existing data if any
    if (instance->script_data) {
        free(instance->script_data);
    }
    
    instance->script_data = malloc(info->script_data_size);
    if (instance->script_data) {
        memset(instance->script_data, 0, info->script_data_size);
    }
    return instance->script_data;
}

void FreeScriptData(struct ScriptComponent* script) {
    if (!script) return;
    
    // Free all instance data
    for (int i = 0; i < script->instance_count; i++) {
        if (script->instances[i].script_data) {
            free(script->instances[i].script_data);
            script->instances[i].script_data = NULL;
        }
    }
}

void FreeInstanceData(struct ScriptInstance* instance) {
    if (instance && instance->script_data) {
        free(instance->script_data);
        instance->script_data = NULL;
    }
}
