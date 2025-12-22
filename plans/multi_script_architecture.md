# Multi-Script Architecture Plan

## Objective
Upgrade the entity-component system to support multiple C++ script attachments per entity, mirroring Unity's workflow. This involves refactoring data structures, updating the script system, enhancing serialization, and improving the editor UI.

## Architecture Overview
The core change involves modifying the `ScriptComponent` to act as a container for multiple `ScriptInstance` objects. This allows the existing `LEEntity` structure (which has a fixed component mask) to remain largely unchanged while supporting multiple scripts.

## Data Structure Changes

### 1. New `ScriptInstance` Struct
A new struct will be defined to represent a single script attachment.
```c
struct ScriptInstance {
    char script_name[64];
    float params[16];
    int param_count;
    void* script_data; // Runtime data allocated by the script
};
```

### 2. Modified `ScriptComponent`
The existing `ScriptComponent` will be refactored to hold a dynamic array of instances.
```c
struct ScriptComponent {
    struct ComponentHeader header;
    struct ScriptInstance* instances; // Dynamic array
    int instance_count;
    int instance_capacity;
};
```

### 3. Memory Management
*   `InitScriptComponent`: Initialize `instances` to `NULL` and counts to 0.
*   `AddScriptInstance`: Helper to allocate/reallocate the `instances` array and add a new script.
*   `RemoveScriptInstance`: Helper to remove a script and compact the array.
*   `FreeScriptComponent`: Helper to free the `instances` array and any allocated `script_data`.

## Script System Updates

### 1. Update Loop
`ScriptSystemUpdate` in `src/systems/script_system.cpp` will be updated to iterate over all instances within a `ScriptComponent`.
```c
// Pseudo-code
for (each entity) {
    ScriptComponent* comp = GetScriptComponent(entity);
    for (int i = 0; i < comp->instance_count; i++) {
        ScriptInstance* instance = &comp->instances[i];
        ScriptInfo* info = FindScript(instance->script_name);
        if (info && info->update) {
            info->update(entity, level, dt); // Note: Might need to pass instance data specifically
        }
    }
}
```
*Note:* The `ScriptUpdateFunc` signature currently takes `LEEntity* self`. It might need to be updated to take `void* script_data` directly, or we keep it as is and the script retrieves its data using a new helper `GetScriptData(entity, script_name)`. Given the C-style, passing `void* script_data` might be cleaner but requires changing all script signatures. A less invasive approach is to update `GetLEScript` to return the specific `ScriptInstance` or data, but `GetLEScript` returns the component.
*Decision:* We will keep the signature `(struct LEEntity* self, ...)` but update `GetScriptParam...` and `AllocateScriptData` helpers to work with the specific instance being processed. This might require a global "current script context" or passing the instance index.
*Refined Decision:* We will add a `void* user_data` or similar to the callback, or simply change the callback to accept `ScriptInstance*`. Changing the callback signature is best for long-term health.
*Alternative:* Keep signature, but `GetLEScript` is not enough. Scripts currently access data via `GetLEScript`. We might need `GetScriptData(entity, "ScriptName")`.

### 2. Event Triggers
`CallScriptTriggerEnter`, `CallScriptCollision`, etc., will broadcast the event to *all* attached scripts on the entity that have the corresponding handler.

## Serialization

### 1. JSON Structure
The `script` component in the JSON level file will now contain a list of scripts.
```json
"script": {
    "scripts": [
        {
            "name": "Rotator",
            "params": [10.0, 20.0, 0.0]
        },
        {
            "name": "Health",
            "params": [100.0]
        }
    ]
}
```

### 2. Backward Compatibility
The loader will check for the new "scripts" array. If missing, it will look for the legacy "name" and "params" fields and load them as a single instance.

## Editor UI/UX

### 1. Inspector (`RenderPropertyPanel`)
*   Iterate over `scriptComponent->instances`.
*   Render a collapsible header for each script instance.
*   Show parameters for that instance.
*   Add a "Remove" button (kebab menu or 'X' icon) for each instance.
*   Add an "Add Script" button at the bottom of the section.

### 2. Add Script Popup
*   A searchable list of all registered scripts (from `ScriptRegistry`).
*   "Create New Script" button.

## Script Creation & Compilation Workflow

### The Challenge
Since this is a C++ engine, new scripts are C++ source files that must be compiled and linked. They cannot be simply "loaded" like Lua or Python scripts.

### Proposed Workflow
1.  **User clicks "Create New Script"**:
    *   Prompts for a script name (e.g., `MyCustomScript`).
2.  **Generation**:
    *   Editor generates `src/scripts/custom/MyCustomScript.cpp` from a template.
    *   Editor generates/updates `src/scripts/custom_scripts.h` to include the new registration function.
3.  **Compilation**:
    *   **Option A (Manual):** Editor shows a message: "Script created. Please recompile the project to use it."
    *   **Option B (Hot-Reload - Future):** The engine could try to invoke the build system and reload a DLL, but this is complex for the current architecture.
    *   **Option C (Hybrid):** The editor adds the script to the project but it only becomes active after a restart/rebuild.

### Discussion Point
*   **Question:** Is the "Recompile Required" workflow acceptable?
*   **Implication:** The user must close the editor (or keep it open), run the build script (`./build_mac.sh`), and restart the editor to see the new script in the registry.
*   **Mitigation:** We can make the build process fast and easy to trigger.

## Implementation Steps

1.  **Core Data**: Define `ScriptInstance`, update `ScriptComponent`.
2.  **Registry**: Update registry helpers to manage instances.
3.  **Serialization**: Update `level_saver` and `level_loader`.
4.  **Systems**: Update `ScriptSystem` to iterate instances.
5.  **UI**: Update `RenderPropertyPanel` and add "Add Script" workflow.
6.  **Generator**: Implement script template generation.
