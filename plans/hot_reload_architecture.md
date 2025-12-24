# C++ Hot-Reload Architecture for Multi-Script System

## Objective
Implement a manual hot-reload system for C++ game logic (scripts and cartridges) to allow runtime updates without restarting the engine. This involves separating game logic into a shared library, implementing state persistence across reloads, and providing user-initiated reload workflow through the editor UI.

## Architecture Overview

### 1. Dynamic Library Structure
The game logic (scripts, cartridges) will be compiled into a shared library (`librami_game.dylib` on macOS, `.so` on Linux, `.dll` on Windows). The main engine executable will load this library at runtime and can unload/reload it when the library is recompiled.

```
rami (executable)
  └── Loads ──> librami_game.dylib (shared library)
                    ├── Scripts (Rotator, PlayerController, etc.)
                    └── Cartridges (CubeGarden, Duck, etc.)
```

### 2. Script Library Interface
A C-style interface will be defined to abstract dynamic loading of script functions. This prevents direct function pointer usage that becomes invalid after reload.

```c
// src/scripts/script_library.h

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

// Script lifecycle callbacks
typedef void (*ScriptInitFunc)(struct LEEntity* self, struct LevelData* level, void* script_data);
typedef void (*ScriptUpdateFunc)(struct LEEntity* self, struct LevelData* level, float dt, void* script_data);
typedef void (*ScriptCleanupFunc)(struct LEEntity* self, struct LevelData* level, void* script_data);

// State persistence callbacks
typedef void (*ScriptSaveStateFunc)(struct ScriptInstance* instance, char* buffer, int buffer_size);
typedef void (*ScriptRestoreStateFunc)(struct ScriptInstance* instance, const char* buffer, int buffer_size);

// Script function table (vtable proxy)
struct ScriptFunctionTable {
    ScriptInitFunc init;
    ScriptUpdateFunc update;
    ScriptCleanupFunc cleanup;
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
    struct ScriptFunctionTable* functions;
    int script_count;
    int is_loaded;
};

// Library management API
int LoadScriptLibrary(const char* path);
int UnloadScriptLibrary(void);
int ReloadScriptLibrary(void);
struct ScriptFunctionTable* GetScriptFunctions(const char* script_name);

#ifdef __cplusplus
}
#endif

#endif // SCRIPT_LIBRARY_H
```

### 3. State Persistence Strategy
Before unloading the library, each script's state must be serialized. After reloading, the state is restored.

**Serialization Format:**
Each script will implement `SaveState` and `RestoreState` callbacks. The data will be serialized to a JSON string or binary buffer.

```c
// Example state structure for a script
struct RotatorState {
    float current_rotation[3];
};

void RotatorScript_SaveState(struct ScriptInstance* instance, char* buffer, int buffer_size) {
    struct RotatorState* state = (struct RotatorState*)instance->script_data;
    snprintf(buffer, buffer_size, "{\"rotation\":[%f,%f,%f]}", 
             state->current_rotation[0], state->current_rotation[1], state->current_rotation[2]);
}

void RotatorScript_RestoreState(struct ScriptInstance* instance, const char* buffer, int buffer_size) {
    struct RotatorState* state = (struct RotatorState*)instance->script_data;
    // Parse JSON and restore values
    // ...
}
```

**Global State Registry:**
A global registry will hold the serialized state of all active scripts during reload.

```c
struct ScriptStateRegistry {
    struct ScriptInstance** instances;
    char* script_states;  // Serialized state buffer
    int instance_count;
    int state_stride;
};

struct ScriptStateRegistry g_script_state_registry;
```

### 4. Pointer Safety Strategy
Direct function pointers from the loaded library become invalid after `dlclose`. We use a **Proxy Pattern**:

1.  **Global Function Table:** The `ScriptLibrary` maintains a table of function pointers that is refreshed on reload.
2.  **Indirect Calls:** All script calls go through `GetScriptFunctions(script_name)` which returns the current valid function table.
3.  **No Direct Storage:** Entities do NOT store direct function pointers. They store script names and look up functions at runtime.

```c
// Instead of this (unsafe):
struct ScriptComponent {
    ScriptUpdateFunc update;  // Invalid after reload!
};

// We use this (safe):
struct ScriptComponent {
    char script_name[64];  // Store name, not pointer
};

// At call time:
struct ScriptFunctionTable* funcs = GetScriptFunctions(comp->script_name);
if (funcs && funcs->update) {
    funcs->update(entity, level, dt, instance->script_data);
}
```

## Build System Integration

### 1. CMakeLists.txt Changes
Create a shared library target for game logic.

```cmake
# Existing executable
add_executable(rami
    src/main.cpp
    src/vulkan.cpp
    # ... other core files
    # EXCLUDE scripts and cartridges
)

# New shared library
add_library(rami_game SHARED
    src/scripts/builtin_scripts.cpp
    src/scripts/custom_scripts.cpp
    cartridges/cube_garden_cartridge.cpp
    cartridges/duck_cartridge.cpp
    # ... all game logic files
)

# Link executable against library
target_link_libraries(rami
    rami_game
    glfw
    vulkan
    # ... other dependencies
)
```

### 2. Build Script
Update `build_mac.sh` to build the library first, then the executable.

```bash
#!/bin/bash

# Build game logic library
echo "Building game logic library..."
cmake -B build -S .
cmake --build build --target rami_game

# Build main executable
echo "Building engine..."
cmake --build build --target rami

echo "Build complete!"
```

## Hot-Reload Implementation

### 1. Library Loading (macOS/Linux)
Use `dlopen` and `dlsym` to load the shared library.

```c
// src/scripts/script_library.cpp

#include "script_library.h"
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>

static struct ScriptLibrary g_script_library = {0};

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

    // Register scripts
    register_func(g_script_registry.scripts, MAX_SCRIPTS);
    g_script_library.script_count = GetRegisteredScriptCount();
    g_script_library.is_loaded = 1;

    printf("Script library loaded: %s\n", path);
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

    // Reload
    const char* lib_path = "./build/librami_game.dylib";
    if (LoadScriptLibrary(lib_path)) {
        // Restore all script states
        RestoreAllScriptStates();
        printf("Script library reloaded successfully\n");
        return 1;
    }

    return 0;
}
```

### 1.1 Versioned Dylib Copy (macOS)
macOS can return cached images for a dylib even after `dlclose`, so each reload should use a unique filename.

**Flow:**
1. Build `librami_game.dylib` into a known output folder.
2. Copy it to `librami_game_hot_<counter>.dylib` (or use a timestamp).
3. `dlopen` the unique copy and `dlclose` the previous handle.

```c
// Pseudo-code
static int g_reload_counter = 0;
char versioned_path[256] = {0};
snprintf(versioned_path, sizeof(versioned_path),
         "./build/librami_game_hot_%d.dylib", g_reload_counter++);
CopyFile("./build/librami_game.dylib", versioned_path);
LoadScriptLibrary(versioned_path);
```

### 1.2 Pause/Resume Reload Flow
Reload must not occur while scripts are running. Use a simple "reload gate" in the main loop:

**Rules:**
- The game loop checks `g_reload_requested` at a safe point (between frames).
- If requested: pause game update, flush script state, unload/reload, restore state, then resume.

```c
// Pseudo-code in main loop
if (g_reload_requested) {
    PauseGame();
    SaveAllScriptStates();
    UnloadScriptLibrary();
    LoadScriptLibrary(versioned_path);
    RestoreAllScriptStates();
    ResumeGame();
    g_reload_requested = 0;
}
```

### 1.3 Integration Points (Current Codebase)
**Preferred hook:** `LevelEditorCartridgeUpdate` before `UpdateAllSystems`.

```c
void LevelEditorCartridgeUpdate(void) {
    if (!g_initialized) return;
    ProcessScriptReload(&g_game_manager, &g_level_data);
    UpdateAllSystems(&g_game_manager, (float)rami->deltaTime);
}
```

`ProcessScriptReload` should:
1. Return early if `g_reload_requested == 0`.
2. Capture prior pause state: `int was_paused = g_game_manager.paused;`
3. `SetGamePaused(&g_game_manager, 1);`
4. `BuildScriptStateRegistry(&g_level_data);`
5. `SaveAllScriptStates();`
6. `UnloadScriptLibrary();`
7. `LoadScriptLibrary(versioned_path);` (see versioned copy section)
8. `ClearScriptRegistry();` then `RegisterGameScripts(...)` to repopulate function pointers.
9. `RestoreAllScriptStates();`
10. `SetGamePaused(&g_game_manager, was_paused);`
11. `g_reload_requested = 0;`

**Fallback hook:** If other cartridges need reload, add a shared `ProcessScriptReload` call early in their update functions.

### 2. State Persistence Implementation
```c
void SaveAllScriptStates(void) {
    for (int i = 0; i < g_script_state_registry.instance_count; i++) {
        struct ScriptInstance* instance = g_script_state_registry.instances[i];
        if (!instance) continue;

        struct ScriptFunctionTable* funcs = GetScriptFunctions(instance->script_name);
        if (funcs && funcs->save_state) {
            char* buffer = GetScriptStateBuffer(i);
            funcs->save_state(instance, buffer, g_script_state_registry.state_stride);
        }
    }
}

void RestoreAllScriptStates(void) {
    for (int i = 0; i < g_script_state_registry.instance_count; i++) {
        struct ScriptInstance* instance = g_script_state_registry.instances[i];
        if (!instance) continue;

        struct ScriptFunctionTable* funcs = GetScriptFunctions(instance->script_name);
        if (funcs && funcs->restore_state) {
            char* buffer = GetScriptStateBuffer(i);
            funcs->restore_state(instance, buffer, g_script_state_registry.state_stride);
        }
    }
}
```

### 2.1 State Registry Syncing
The state registry should be rebuilt from live script instances each time a reload is initiated.

```c
// Pseudo-code
void BuildScriptStateRegistry(void) {
    g_script_state_registry.instance_count = 0;
    for (each entity with ScriptComponent) {
        for (each ScriptInstance in component) {
            g_script_state_registry.instances[count] = instance;
            g_script_state_registry.instance_count++;
        }
    }
}

static char* GetScriptStateBuffer(int index) {
    return g_script_state_registry.script_states +
           (index * g_script_state_registry.state_stride);
}
```

### 2.2 State Registry Capacity
`MAX_SCRIPTS` is a script-type limit, not a script-instance limit. With multiple scripts per entity, avoid a fixed `MAX_SCRIPTS` array:

- First pass: count total script instances across the level.
- Allocate `instances` and `script_states` buffers with `malloc`.
- Store `state_stride` (e.g., 256) and free/resize on each reload.

```c
// Pseudo-code
void BuildScriptStateRegistry(struct LevelData* level) {
    int total = CountScriptInstances(level);
    ResizeStateRegistry(total, 256);
    FillStateRegistry(level);
}
```

### 3. Manual Reload Workflow
Instead of automatic file watching, the editor will provide a manual "Reload Scripts" button that triggers the build and reload sequence.

#### Source Change Detection
The editor will periodically check timestamps of script source files to detect modifications and display a visual indicator.

```c
// src/editor/script_watcher.h

#ifndef SCRIPT_WATCHER_H
#define SCRIPT_WATCHER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_WATCHED_FILES 64

struct ScriptWatcher {
    char file_paths[MAX_WATCHED_FILES][256];
    int64_t last_modified[MAX_WATCHED_FILES];
    int file_count;
    int reload_required;
};

void InitScriptWatcher(struct ScriptWatcher* watcher);
void UpdateScriptWatcher(struct ScriptWatcher* watcher);
int IsReloadRequired(const struct ScriptWatcher* watcher);

#ifdef __cplusplus
}
#endif

#endif // SCRIPT_WATCHER_H
```

```c
// src/editor/script_watcher.cpp

#include "script_watcher.h"
#include <sys/stat.h>
#include <time.h>

static struct ScriptWatcher g_script_watcher = {0};

void InitScriptWatcher(struct ScriptWatcher* watcher) {
    if (!watcher) return;
    
    // Initialize with known script directories
    strncpy(watcher->file_paths[watcher->file_count++], "src/scripts/builtin_scripts.cpp", 255);
    strncpy(watcher->file_paths[watcher->file_count++], "src/scripts/custom_scripts.cpp", 255);
    strncpy(watcher->file_paths[watcher->file_count++], "cartridges/cube_garden_cartridge.cpp", 255);
    strncpy(watcher->file_paths[watcher->file_count++], "cartridges/duck_cartridge.cpp", 255);
    
    // Initialize timestamps
    UpdateScriptWatcher(watcher);
}

void UpdateScriptWatcher(struct ScriptWatcher* watcher) {
    if (!watcher) return;
    
    watcher->reload_required = 0;
    
    for (int i = 0; i < watcher->file_count; i++) {
        struct stat st;
        if (stat(watcher->file_paths[i], &st) == 0) {
            if (st.st_mtime > watcher->last_modified[i]) {
                watcher->last_modified[i] = st.st_mtime;
                watcher->reload_required = 1;
            }
        }
    }
}

int IsReloadRequired(const struct ScriptWatcher* watcher) {
    return watcher ? watcher->reload_required : 0;
}
```

#### Editor UI Integration
The editor will display a visual indicator when source changes are detected and provide a button to trigger the reload.

```c
// In RenderEditorUI or RenderToolbar

static struct ScriptWatcher g_script_watcher;

void RenderToolbar(void) {
    // ... existing toolbar code ...
    
    // Update script watcher
    UpdateScriptWatcher(&g_script_watcher);
    
    // Display reload indicator
    if (IsReloadRequired(&g_script_watcher)) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.8f, 0.0f, 0.0f));
        ImGui::Text("Scripts Modified - Reload Required");
        ImGui::PopStyleColor();
        
        ImGui::SameLine();
        if (ImGui::Button("Reload Scripts")) {
            // Trigger build and reload
            TriggerScriptReload();
        }
    }
}

void TriggerScriptReload(void) {
    printf("Triggering script reload...\n");
    
    // 1. Build the game library
    int build_ok = system("./build_mac.sh");
    if (build_ok != 0) {
        fprintf(stderr, "Build failed, reload canceled\n");
        return;
    }
    
    // 2. Request reload at a safe point in the main loop
    g_reload_requested = 1;
    
    // 3. Clear the reload flag
    UpdateScriptWatcher(&g_script_watcher);
}
```

## Script System Integration

### 1. Updated ScriptSystemUpdate
```c
void ScriptSystemUpdate(struct GameManager* gm, float dt) {
    if (!g_script_system.initialized || !g_script_system.level) return;

    struct LevelData* level = g_script_system.level;

    // Iterate entities with scripts
    for (int i = 0; i < level->entity_table.entity_count; i++) {
        struct LEEntity* entity = &level->entity_table.entities[i];
        if (!entity->active || !(entity->component_mask & Component_Script)) continue;

        struct ScriptComponent* comp = GetLEScript(&level->entity_table, &level->components, 
                                              MakeLEEntityHandle(entity->id, entity->generation));
        if (!comp || !comp->header.enabled) continue;

        // Iterate all script instances
        for (int j = 0; j < comp->instance_count; j++) {
            struct ScriptInstance* instance = &comp->instances[j];
            
            // Get functions through proxy (safe after reload)
            struct ScriptFunctionTable* funcs = GetScriptFunctions(instance->script_name);
            if (!funcs || !funcs->update) continue;

            // Call update with instance data
            funcs->update(entity, level, dt, instance->script_data);
        }
    }
}
```

### 2. Script Registration Update
The shared library must export a registration function.

```c
// In librami_game (src/scripts/custom_scripts.cpp)

extern "C" {

int RegisterGameScripts(struct ScriptInfo* registry, int max_scripts) {
    int count = 0;
    
    // Register Rotator
    if (count < max_scripts) {
        struct ScriptInfo info = CreateScriptInfo("Rotator", "Rotates entity continuously");
        AddScriptParamFloat(&info, "speed_x", 0.0f, -360.0f, 360.0f, "Rotation speed X");
        AddScriptParamFloat(&info, "speed_y", 45.0f, -360.0f, 360.0f, "Rotation speed Y");
        AddScriptParamFloat(&info, "speed_z", 0.0f, -360.0f, 360.0f, "Rotation speed Z");
        
        // Set function pointers
        info.init = RotatorScript_Init;
        info.update = RotatorScript_Update;
        info.cleanup = RotatorScript_Cleanup;
        info.save_state = RotatorScript_SaveState;
        info.restore_state = RotatorScript_RestoreState;
        
        registry[count++] = info;
    }
    
    // ... register other scripts
    
    return count;
}

} // extern "C"
```

## Implementation Steps

1.  **Create Interface**: Define `ScriptLibrary` interface in `src/scripts/script_library.h`.
2.  **Update Build System**: Modify `CMakeLists.txt` to create `rami_game` shared library.
3.  **Implement Loader**: Write `LoadScriptLibrary`, `UnloadScriptLibrary`, `ReloadScriptLibrary` in `src/scripts/script_library.cpp`.
4.  **Add State Persistence**: Implement `SaveAllScriptStates` and `RestoreAllScriptStates`.
5.  **Update Script System**: Modify `ScriptSystemUpdate` to use proxy function calls.
6.  **Export Registration**: Add `RegisterGameScripts` to game logic library.
7.  **Implement Manual Reload**: Add "Reload Scripts" button to editor UI and implement source change detection.
8.  **Test Reload**: Verify that script state is preserved across reloads.

## Limitations & Considerations

1.  **Memory Layout Changes**: If a script's struct layout changes, state restoration may fail. Versioning in state JSON can help.
2.  **Global Variables**: Scripts using global/static variables will reset on reload. They should be moved to instance data.
3.  **Thread Safety**: Reload should pause the game loop to prevent calling functions during unload.
4.  **Platform Specifics**: File watching implementation differs between macOS (FSEvents), Linux (inotify), and Windows (ReadDirectoryChangesW).
