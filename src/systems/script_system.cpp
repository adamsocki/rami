#include "script_system.h"
#include "../scripts/script_registry.h"
#include "../log.h"
#include <string.h>

// Global script system state
struct ScriptSystemState g_script_system;

void RegisterScriptSystem(struct GameManager* gm) {
    RegisterSystem(gm, "ScriptSystem", 10,
                   ScriptSystemInit,
                   ScriptSystemUpdate,
                   ScriptSystemCleanup);
    
    // Script system only runs in play mode
    SetSystemPlayOnly(gm, "ScriptSystem", 1);
}

void ScriptSystemInit(struct GameManager* gm) {
    memset(&g_script_system, 0, sizeof(g_script_system));
    g_script_system.initialized = 1;
    LOG_SYSTEM("Script system initialized\n");
}

void ScriptSystemUpdate(struct GameManager* gm, float dt) {
    if (!g_script_system.initialized || !g_script_system.level) {
        return;
    }
    
    struct LevelData* level = g_script_system.level;
    
    // Initialize scripts if not done yet (first frame of play mode)
    if (!g_script_system.scripts_initialized) {
        InitializeAllScripts(level);
        g_script_system.scripts_initialized = 1;
    }
    
    // Iterate all entities with script components
    for (int i = 0; i < level->entity_table.entity_count; i++) {
        struct LEEntity* entity = &level->entity_table.entities[i];
        
        // Skip inactive entities or those without script component
        if (!entity->active || !(entity->component_mask & Component_Script)) {
            continue;
        }
        
        // Get script component
        int script_idx = entity->component_indices[2];  // Component_Script is index 2
        if (script_idx < 0 || script_idx >= level->components.script_count) {
            continue;
        }
        
        struct ScriptComponent* script = &level->components.scripts[script_idx];
        if (!script->header.enabled) {
            continue;
        }
        
        // Find the script info
        struct ScriptInfo* info = FindScript(script->script_name);
        if (!info || !info->update) {
            continue;
        }
        
        // Call update
        info->update(entity, level, dt);
    }
}

void ScriptSystemCleanup(struct GameManager* gm) {
    if (g_script_system.level && g_script_system.scripts_initialized) {
        CleanupAllScripts(g_script_system.level);
    }
    
    g_script_system.level = NULL;
    g_script_system.initialized = 0;
    g_script_system.scripts_initialized = 0;
    
    LOG_SYSTEM("Script system cleaned up\n");
}

void InitializeAllScripts(struct LevelData* level) {
    if (!level) return;
    
    LOG_SYSTEM("Initializing all scripts...\n");
    
    for (int i = 0; i < level->entity_table.entity_count; i++) {
        struct LEEntity* entity = &level->entity_table.entities[i];
        
        if (!entity->active || !(entity->component_mask & Component_Script)) {
            continue;
        }
        
        int script_idx = entity->component_indices[2];
        if (script_idx < 0 || script_idx >= level->components.script_count) {
            continue;
        }
        
        struct ScriptComponent* script = &level->components.scripts[script_idx];
        if (!script->header.enabled) {
            continue;
        }
        
        struct ScriptInfo* info = FindScript(script->script_name);
        if (!info) {
            LOG_ERROR("Script '%s' not found in registry\n", script->script_name);
            continue;
        }
        
        // Allocate script data if needed
        if (info->script_data_size > 0 && !script->script_data) {
            AllocateScriptData(script, info);
        }
        
        // Call init
        if (info->init) {
            info->init(entity, level);
            LOG_SYSTEM("Initialized script '%s' for entity '%s'\n", script->script_name, entity->name);
        }
    }
}

void CleanupAllScripts(struct LevelData* level) {
    if (!level) return;
    
    LOG_SYSTEM("Cleaning up all scripts...\n");
    
    for (int i = 0; i < level->entity_table.entity_count; i++) {
        struct LEEntity* entity = &level->entity_table.entities[i];
        
        if (!(entity->component_mask & Component_Script)) {
            continue;
        }
        
        int script_idx = entity->component_indices[2];
        if (script_idx < 0 || script_idx >= level->components.script_count) {
            continue;
        }
        
        struct ScriptComponent* script = &level->components.scripts[script_idx];
        
        struct ScriptInfo* info = FindScript(script->script_name);
        if (info && info->cleanup) {
            info->cleanup(entity, level);
        }
        
        // Free script data
        FreeScriptData(script);
    }
}

void InitializeEntityScript(struct LevelData* level, struct LEEntityHandle handle) {
    if (!level) return;
    
    struct LEEntity* entity = GetLEEntity(&level->entity_table, handle);
    if (!entity || !(entity->component_mask & Component_Script)) {
        return;
    }
    
    int script_idx = entity->component_indices[2];
    if (script_idx < 0 || script_idx >= level->components.script_count) {
        return;
    }
    
    struct ScriptComponent* script = &level->components.scripts[script_idx];
    struct ScriptInfo* info = FindScript(script->script_name);
    if (!info) return;
    
    if (info->script_data_size > 0 && !script->script_data) {
        AllocateScriptData(script, info);
    }
    
    if (info->init) {
        info->init(entity, level);
    }
}

void CleanupEntityScript(struct LevelData* level, struct LEEntityHandle handle) {
    if (!level) return;
    
    struct LEEntity* entity = GetLEEntity(&level->entity_table, handle);
    if (!entity || !(entity->component_mask & Component_Script)) {
        return;
    }
    
    int script_idx = entity->component_indices[2];
    if (script_idx < 0 || script_idx >= level->components.script_count) {
        return;
    }
    
    struct ScriptComponent* script = &level->components.scripts[script_idx];
    struct ScriptInfo* info = FindScript(script->script_name);
    
    if (info && info->cleanup) {
        info->cleanup(entity, level);
    }
    
    FreeScriptData(script);
}

void CallScriptTriggerEnter(struct LevelData* level, struct LEEntityHandle entity_a, struct LEEntityHandle entity_b) {
    if (!level) return;
    
    struct LEEntity* a = GetLEEntity(&level->entity_table, entity_a);
    struct LEEntity* b = GetLEEntity(&level->entity_table, entity_b);
    if (!a || !b) return;
    
    // Call on entity A
    if (a->component_mask & Component_Script) {
        int script_idx = a->component_indices[2];
        if (script_idx >= 0 && script_idx < level->components.script_count) {
            struct ScriptComponent* script = &level->components.scripts[script_idx];
            struct ScriptInfo* info = FindScript(script->script_name);
            if (info && info->on_trigger_enter && script->header.enabled) {
                info->on_trigger_enter(a, b, level);
            }
        }
    }
    
    // Call on entity B
    if (b->component_mask & Component_Script) {
        int script_idx = b->component_indices[2];
        if (script_idx >= 0 && script_idx < level->components.script_count) {
            struct ScriptComponent* script = &level->components.scripts[script_idx];
            struct ScriptInfo* info = FindScript(script->script_name);
            if (info && info->on_trigger_enter && script->header.enabled) {
                info->on_trigger_enter(b, a, level);
            }
        }
    }
}

void CallScriptTriggerExit(struct LevelData* level, struct LEEntityHandle entity_a, struct LEEntityHandle entity_b) {
    if (!level) return;
    
    struct LEEntity* a = GetLEEntity(&level->entity_table, entity_a);
    struct LEEntity* b = GetLEEntity(&level->entity_table, entity_b);
    if (!a || !b) return;
    
    // Call on entity A
    if (a->component_mask & Component_Script) {
        int script_idx = a->component_indices[2];
        if (script_idx >= 0 && script_idx < level->components.script_count) {
            struct ScriptComponent* script = &level->components.scripts[script_idx];
            struct ScriptInfo* info = FindScript(script->script_name);
            if (info && info->on_trigger_exit && script->header.enabled) {
                info->on_trigger_exit(a, b, level);
            }
        }
    }
    
    // Call on entity B
    if (b->component_mask & Component_Script) {
        int script_idx = b->component_indices[2];
        if (script_idx >= 0 && script_idx < level->components.script_count) {
            struct ScriptComponent* script = &level->components.scripts[script_idx];
            struct ScriptInfo* info = FindScript(script->script_name);
            if (info && info->on_trigger_exit && script->header.enabled) {
                info->on_trigger_exit(b, a, level);
            }
        }
    }
}

void CallScriptTriggerStay(struct LevelData* level, struct LEEntityHandle entity_a, struct LEEntityHandle entity_b) {
    if (!level) return;
    
    struct LEEntity* a = GetLEEntity(&level->entity_table, entity_a);
    struct LEEntity* b = GetLEEntity(&level->entity_table, entity_b);
    if (!a || !b) return;
    
    // Call on entity A
    if (a->component_mask & Component_Script) {
        int script_idx = a->component_indices[2];
        if (script_idx >= 0 && script_idx < level->components.script_count) {
            struct ScriptComponent* script = &level->components.scripts[script_idx];
            struct ScriptInfo* info = FindScript(script->script_name);
            if (info && info->on_trigger_stay && script->header.enabled) {
                info->on_trigger_stay(a, b, level);
            }
        }
    }
    
    // Call on entity B
    if (b->component_mask & Component_Script) {
        int script_idx = b->component_indices[2];
        if (script_idx >= 0 && script_idx < level->components.script_count) {
            struct ScriptComponent* script = &level->components.scripts[script_idx];
            struct ScriptInfo* info = FindScript(script->script_name);
            if (info && info->on_trigger_stay && script->header.enabled) {
                info->on_trigger_stay(b, a, level);
            }
        }
    }
}

void CallScriptCollision(struct LevelData* level, struct LEEntityHandle entity_a, struct LEEntityHandle entity_b, struct CollisionInfo* info) {
    if (!level || !info) return;
    
    struct LEEntity* a = GetLEEntity(&level->entity_table, entity_a);
    struct LEEntity* b = GetLEEntity(&level->entity_table, entity_b);
    if (!a || !b) return;
    
    // Call on entity A
    if (a->component_mask & Component_Script) {
        int script_idx = a->component_indices[2];
        if (script_idx >= 0 && script_idx < level->components.script_count) {
            struct ScriptComponent* script = &level->components.scripts[script_idx];
            struct ScriptInfo* script_info = FindScript(script->script_name);
            if (script_info && script_info->on_collision && script->header.enabled) {
                script_info->on_collision(a, b, info, level);
            }
        }
    }
    
    // Call on entity B (with inverted normal)
    if (b->component_mask & Component_Script) {
        int script_idx = b->component_indices[2];
        if (script_idx >= 0 && script_idx < level->components.script_count) {
            struct ScriptComponent* script = &level->components.scripts[script_idx];
            struct ScriptInfo* script_info = FindScript(script->script_name);
            if (script_info && script_info->on_collision && script->header.enabled) {
                // Invert normal for B's perspective
                struct CollisionInfo inverted = *info;
                inverted.contact_normal[0] = -info->contact_normal[0];
                inverted.contact_normal[1] = -info->contact_normal[1];
                inverted.contact_normal[2] = -info->contact_normal[2];
                script_info->on_collision(b, a, &inverted, level);
            }
        }
    }
}

void CallScriptEvent(struct LevelData* level, struct LEEntityHandle entity, struct Event* event) {
    if (!level || !event) return;
    
    struct LEEntity* e = GetLEEntity(&level->entity_table, entity);
    if (!e || !(e->component_mask & Component_Script)) return;
    
    int script_idx = e->component_indices[2];
    if (script_idx < 0 || script_idx >= level->components.script_count) {
        return;
    }
    
    struct ScriptComponent* script = &level->components.scripts[script_idx];
    struct ScriptInfo* info = FindScript(script->script_name);
    if (info && info->on_event && script->header.enabled) {
        info->on_event(e, event, level);
    }
}

