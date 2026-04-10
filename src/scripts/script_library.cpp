#include "script_library.h"
#include "script_registry.h"
#include "../core/game_manager.h"
#include "../core/le_entity.h"
#include "../level/level_data.h"
#include "../log.h"
#include "../rami.h"
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// Global script library state
static struct ScriptLibrary g_script_library = {0};

// Global state registry for hot-reload
static struct ScriptStateRegistry g_script_state_registry = {0};

// Reload request flag
extern int g_reload_requested;

// Reload counter for versioned dylib copies
static int g_reload_counter = 0;

// Helper to copy file
static int CopyFile(const char* src, const char* dst) {
    FILE* src_file = fopen(src, "rb");
    if (!src_file) {
        fprintf(stderr, "Failed to open source file: %s\n", src);
        return 0;
    }
    
    FILE* dst_file = fopen(dst, "wb");
    if (!dst_file) {
        fprintf(stderr, "Failed to open destination file: %s\n", dst);
        fclose(src_file);
        return 0;
    }
    
    char buffer[4096];
    size_t bytes_read;
    while ((bytes_read = fread(buffer, 1, sizeof(buffer), src_file)) > 0) {
        fwrite(buffer, 1, bytes_read, dst_file);
    }
    
    fclose(src_file);
    fclose(dst_file);
    return 1;
}

int LoadScriptLibrary(const char* path) {
    if (g_script_library.is_loaded) {
        UnloadScriptLibrary();
    }

    g_script_library.handle = dlopen(path, RTLD_LAZY);
    if (!g_script_library.handle) {
        fprintf(stderr, "Failed to load library: %s\n", dlerror());
        return 0;
    }

    // Load registration function
    RegisterScriptsFunc register_func = (RegisterScriptsFunc)dlsym(g_script_library.handle, "RegisterGameScripts");
    if (!register_func) {
        fprintf(stderr, "Failed to find RegisterGameScripts\n");
        dlclose(g_script_library.handle);
        return 0;
    }

    // Clear existing registry and register new scripts
    ClearScriptRegistry();
    g_script_library.script_count = register_func(g_script_registry.scripts, MAX_SCRIPTS);
    
    // Load cartridge registration function
    typedef void (*RegisterCartridgesFunc)(struct CartridgeManager* manager);
    RegisterCartridgesFunc register_cartridges = (RegisterCartridgesFunc)dlsym(g_script_library.handle, "RegisterGameCartridges");
    
    if (!register_cartridges) {
        fprintf(stderr, "Failed to find RegisterGameCartridges: %s\n", dlerror());
        // Try with underscore for macOS if needed (though usually not needed)
        register_cartridges = (RegisterCartridgesFunc)dlsym(g_script_library.handle, "_RegisterGameCartridges");
    }

    if (register_cartridges && rami) {
        // Reset cartridge count to overwrite existing ones
        // This is a bit hacky, ideally we'd have a proper UnregisterAll
        rami->cartridgeManager.cartridge_count = 0;
        register_cartridges(&rami->cartridgeManager);
    }

    g_script_library.is_loaded = 1;

    printf("Script library loaded: %s (%d scripts)\n", path, g_script_library.script_count);
    return 1;
}

int UnloadScriptLibrary(void) {
    if (!g_script_library.is_loaded) return 1;

    // Save all script states
    SaveAllScriptStates();

    dlclose(g_script_library.handle);
    g_script_library.handle = NULL;
    g_script_library.is_loaded = 0;

    printf("Script library unloaded\n");
    return 1;
}

int ReloadScriptLibrary(void) {
    if (!g_script_library.is_loaded) return 0;

    printf("Reloading script library...\n");

    // Unload (saves state automatically)
    UnloadScriptLibrary();

    // Create versioned path for macOS dylib caching workaround
    char versioned_path[256] = {0};
    snprintf(versioned_path, sizeof(versioned_path),
             "./build/librami_game_hot_%d.dylib", g_reload_counter++);
    
    // Copy the library to versioned path
    if (!CopyFile("./build/librami_game.dylib", versioned_path)) {
        fprintf(stderr, "Failed to copy library for reload\n");
        return 0;
    }

    // Reload
    if (LoadScriptLibrary(versioned_path)) {
        // Restore all script states
        RestoreAllScriptStates();
        printf("Script library reloaded successfully\n");
        return 1;
    }

    return 0;
}

struct ScriptFunctionTable* GetScriptFunctions(const char* script_name) {
    if (!script_name || !g_script_library.is_loaded) {
        return NULL;
    }

    struct ScriptInfo* info = FindScript(script_name);
    if (!info) {
        return NULL;
    }

    // Build function table from script info
    static struct ScriptFunctionTable table;
    table.init = info->init;
    table.update = info->update;
    table.cleanup = info->cleanup;
    table.on_trigger_enter = info->on_trigger_enter;
    table.on_trigger_exit = info->on_trigger_exit;
    table.on_trigger_stay = info->on_trigger_stay;
    table.on_collision = info->on_collision;
    table.on_event = info->on_event;
    table.save_state = info->save_state;
    table.restore_state = info->restore_state;

    return &table;
}

// Count total script instances across all entities
static int CountScriptInstances(struct LevelData* level) {
    if (!level) return 0;
    
    int count = 0;
    for (int i = 0; i < level->entity_table.entity_count; i++) {
        struct LEEntity* entity = &level->entity_table.entities[i];
        if (!entity->active || !(entity->component_mask & Component_Script)) {
            continue;
        }
        
        int script_idx = entity->component_indices[2];
        if (script_idx >= 0 && script_idx < (int)level->components.scripts.count) {
            struct ScriptComponent* script = &level->components.scripts[script_idx];
            count += script->instance_count;
        }
    }
    
    return count;
}

void BuildScriptStateRegistry(struct LevelData* level) {
    if (!level) return;
    
    // Free existing registry
    ClearScriptStateRegistry();
    
    // Count total instances
    int total = CountScriptInstances(level);
    if (total == 0) return;
    
    // Allocate buffers
    g_script_state_registry.instances = (struct ScriptInstance**)malloc(total * sizeof(struct ScriptInstance*));
    g_script_state_registry.state_stride = 256;  // Buffer size per instance
    g_script_state_registry.script_states = (char*)malloc(total * g_script_state_registry.state_stride);
    
    if (!g_script_state_registry.instances || !g_script_state_registry.script_states) {
        fprintf(stderr, "Failed to allocate script state registry\n");
        ClearScriptStateRegistry();
        return;
    }
    
    // Fill registry with instances
    int index = 0;
    for (int i = 0; i < level->entity_table.entity_count; i++) {
        struct LEEntity* entity = &level->entity_table.entities[i];
        if (!entity->active || !(entity->component_mask & Component_Script)) {
            continue;
        }
        
        int script_idx = entity->component_indices[2];
        if (script_idx >= 0 && script_idx < (int)level->components.scripts.count) {
            struct ScriptComponent* script = &level->components.scripts[script_idx];
            for (int j = 0; j < script->instance_count; j++) {
                g_script_state_registry.instances[index++] = &script->instances[j];
            }
        }
    }
    
    g_script_state_registry.instance_count = index;
    printf("Built script state registry: %d instances\n", g_script_state_registry.instance_count);
}

void SaveAllScriptStates(void) {
    for (int i = 0; i < g_script_state_registry.instance_count; i++) {
        struct ScriptInstance* instance = g_script_state_registry.instances[i];
        if (!instance) continue;

        struct ScriptFunctionTable* funcs = GetScriptFunctions(instance->script_name);
        if (funcs && funcs->save_state) {
            char* buffer = g_script_state_registry.script_states + (i * g_script_state_registry.state_stride);
            funcs->save_state(instance, buffer, g_script_state_registry.state_stride);
        }
    }
    printf("Saved %d script states\n", g_script_state_registry.instance_count);
}

void RestoreAllScriptStates(void) {
    for (int i = 0; i < g_script_state_registry.instance_count; i++) {
        struct ScriptInstance* instance = g_script_state_registry.instances[i];
        if (!instance) continue;

        struct ScriptFunctionTable* funcs = GetScriptFunctions(instance->script_name);
        if (funcs && funcs->restore_state) {
            char* buffer = g_script_state_registry.script_states + (i * g_script_state_registry.state_stride);
            funcs->restore_state(instance, buffer, g_script_state_registry.state_stride);
        }
    }
    printf("Restored %d script states\n", g_script_state_registry.instance_count);
}

void ClearScriptStateRegistry(void) {
    if (g_script_state_registry.instances) {
        free(g_script_state_registry.instances);
        g_script_state_registry.instances = NULL;
    }
    
    if (g_script_state_registry.script_states) {
        free(g_script_state_registry.script_states);
        g_script_state_registry.script_states = NULL;
    }
    
    g_script_state_registry.instance_count = 0;
    g_script_state_registry.state_stride = 0;
}

void ProcessScriptReload(struct GameManager* gm, struct LevelData* level) {
    if (!g_reload_requested) return;
    
    printf("Processing script reload...\n");
    
    // Capture prior pause state
    int was_paused = gm->paused;
    gm->paused = 1;
    
    // Build state registry
    BuildScriptStateRegistry(level);
    
    // Save all states
    SaveAllScriptStates();
    
    // Unload library
    UnloadScriptLibrary();
    
    // Create versioned path and reload
    char versioned_path[256] = {0};
    snprintf(versioned_path, sizeof(versioned_path),
             "./build/librami_game_hot_%d.dylib", g_reload_counter++);
    
    if (CopyFile("./build/librami_game.dylib", versioned_path)) {
        LoadScriptLibrary(versioned_path);
    }
    
    // Restore all states
    RestoreAllScriptStates();
    
    // Restore pause state
    gm->paused = was_paused;
    
    // Clear reload flag
    g_reload_requested = 0;
    
    printf("Script reload complete\n");
}
