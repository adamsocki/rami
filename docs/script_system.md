# Script System Walkthrough

This document explains how the custom scripting system works end-to-end, with references to the key code paths and data flow. The system keeps the engine core C-style while letting scripts feel more structured via `ScriptBase` and `ScriptHooks`.

## 1) Big Picture

The system is split into two halves:

- **Engine side** (`rami_engine`): owns entity/component data, the global script registry, and the runtime script system that calls scripts.
- **Game library side** (`rami_game`): contains built-in + custom scripts and registers them into the engine at load/reload time.

Scripts are still plain C-style functions and structs, but `script_base.h` provides a helper macro (`REGISTER_SCRIPT`) that generates bridge functions so scripts can store per-instance state and get typed callbacks.

## 2) Key Data Structures

### Script instance storage

- `struct ScriptInstance` lives in `src/core/component.h`.
- Each entity can have a `ScriptComponent` with multiple `ScriptInstance`s.
- Fields:
  - `script_name`: name used to look up the script in the registry.
  - `params`: editor-facing parameters (floats).
  - `script_data`: pointer to script-owned state (allocated with `malloc`).

### Script registry

- `struct ScriptInfo` in `src/scripts/script_registry.h` describes a script type.
- It stores:
  - Callback function pointers (`init`, `update`, `on_trigger_*`, etc.).
  - Parameter definitions (for editor UI defaults).
  - `script_data_size`: how much state to allocate per instance.
  - `save_state` / `restore_state` for hot-reload.

### ScriptBase and ScriptHooks

- `struct ScriptBase` (in `src/scripts/script_base.h`) holds pointers to the active `ScriptInstance`, `LEEntity`, and `LevelData`.
- Script structs embed it first with `SCRIPT_BASE_FIELDS`.
- `struct ScriptHooks` is a table of typed callbacks. Any pointer left as `NULL` means the callback is disabled.

Order in `ScriptHooks`:

1. `on_init`
2. `on_update`
3. `on_cleanup`
4. `on_trigger_enter`
5. `on_trigger_exit`
6. `on_trigger_stay`
7. `on_collision`
8. `on_event`

## 3) Registration Flow (Load/Reload)

### What `REGISTER_SCRIPT` generates

The `REGISTER_SCRIPT(SCRIPT_TYPE, DESCRIPTION, PARAMS_FN, HOOKS_PTR)` macro (in `src/scripts/script_base.h`) generates:

- Bridge functions (`SCRIPT_TYPE##_InitBridge`, `SCRIPT_TYPE##_UpdateBridge`, etc.) that:
  - Grab the **active** script instance via `GetActiveScriptInstance()`.
  - Allocate `instance->script_data` (if needed).
  - Bind `ScriptBase` fields for convenience.
  - Call the matching hook in `ScriptHooks`.
- State callbacks (`SCRIPT_TYPE##_SaveState` / `SCRIPT_TYPE##_RestoreState`):
  - Copy raw bytes **after** `ScriptBase` into a fixed buffer.
  - This preserves the script's custom state across hot-reloads.
- A `Register_SCRIPT_TYPE()` function that builds `ScriptInfo` and calls `RegisterScript()`.

### Where registration happens

At library load or reload:

1. `LoadScriptLibrary()` in `src/scripts/script_library.cpp` loads `rami_game`.
2. It calls `RegisterGameScripts()` from `src/scripts/game_scripts.cpp`.
3. `RegisterGameScripts()` calls:
   - `RegisterBuiltinScripts()` for engine scripts.
   - `RegisterCustomScripts()` for auto-discovered custom scripts.

The engine-side registry (`g_script_registry`) ends up with a full list of available scripts.

## 4) Editor Discovery and Custom Script Registry

The editor drives script discovery:

- `ScanScriptsDirectory()` in `src/editor/script_watcher.cpp`:
  - Recursively scans `src/scripts/custom/` for `.cpp` files.
  - Uses the filename base as the script type name.
  - Generates `src/scripts/custom_scripts.cpp` with `Register_<Name>()` calls.
  - Updates the script watcher list so changes trigger reload warnings.

When you press **Reload Scripts** in the editor (`src/editor/editor_ui.cpp`):

1. `ScanScriptsDirectory()` regenerates `custom_scripts.cpp`.
2. CMake builds `rami_game` (using `file(GLOB ... CONFIGURE_DEPENDS)`).
3. The editor sets `g_reload_requested = 1` to trigger hot reload.

## 5) Runtime Callback Dispatch

Script execution is in `src/systems/script_system.cpp`:

- The system iterates entities with `Component_Script`.
- For each `ScriptInstance`:
  - Look up `ScriptInfo` by `instance->script_name`.
  - Set the **active instance** with `SetActiveScriptInstance(instance)`.
  - Call the relevant callback (`init`, `update`, etc.).
  - Clear the active instance afterward.

This is why the bridge functions can always call `GetActiveScriptInstance()` and get the correct per-instance state.

## 6) Parameters in the Editor

The editor uses script metadata to populate the Script component UI (`src/editor/editor_ui.cpp`):

- `GetRegisteredScriptCount()` / `GetScriptByIndex()` for the dropdown list.
- When a script is selected, the editor copies default param values into `instance->params`.
- Scripts read those params via `GetInstanceParamFloat/Int/Bool/Vec3()`.

## 7) Hot-Reload State Persistence

Hot reload is managed in `src/scripts/script_library.cpp`:

1. `BuildScriptStateRegistry()` collects pointers to all active `ScriptInstance`s.
2. `SaveAllScriptStates()` calls each script's `save_state` callback.
3. The game library is unloaded and reloaded.
4. `RestoreAllScriptStates()` calls each script's `restore_state`.

Important details:

- The buffer size per script instance is currently `256` bytes (`state_stride`).
- The default save/restore copies raw bytes **after** `ScriptBase`.
- Avoid storing raw pointers or external resources in script state unless you handle them manually.

## 8) Minimal Script Example

```cpp
struct MyScript {
    SCRIPT_BASE_FIELDS;
    float time;
};

static void MyScriptOnUpdate(void* script_data, struct ScriptInstance* instance,
                             struct LEEntity* self, struct LevelData* level, float dt) {
    (void)instance;
    (void)self;
    (void)level;
    struct MyScript* script = (struct MyScript*)script_data;
    script->time += dt;
}

static const struct ScriptHooks myScriptHooks = {
    NULL,
    MyScriptOnUpdate,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};

REGISTER_SCRIPT(MyScript, "Example script", NULL, &myScriptHooks);
```

## 9) Common Pitfalls

- **Filename must match script type**: `MyScript.cpp` → `Register_MyScript()` must exist.
- **`SCRIPT_BASE_FIELDS` must be first** in the script struct.
- **State size**: if your struct is large, the 256-byte save buffer will truncate.
- **Pointer state**: raw pointers stored in script state will not survive reload safely.
