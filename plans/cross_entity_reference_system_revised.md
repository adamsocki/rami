# Cross-Entity Reference System - Revised Design

## Overview

This document describes the revised design for a cross-entity reference system in the Rami Engine, addressing critical issues identified in the analysis document. The design prioritizes **memory safety**, **performance**, and **simplicity** by following patterns from the reference implementation.

## Design Principles

1. **No raw pointers in references** - Always use handles with generation validation
2. **O(1) entity lookup** - Direct indexing instead of linear search
3. **Simple before complex** - Implement without caching first, add optimization later
4. **Fail-safe behavior** - Invalid references return NULL, never crash
5. **Editor-friendly** - Clear visual feedback for broken references

## Core Architecture Changes

### Change 1: Fix LEEntityHandle to Use Direct Indexing

**Problem:** Current implementation uses linear search (O(n))
**Solution:** Use direct array indexing (O(1))

#### Updated Handle Structure

```c
// src/core/le_entity.h

// OLD (current):
struct LEEntityHandle {
    int32_t id;         // Unique ID (requires search to find)
    int32_t generation;
};

// NEW (revised):
struct LEEntityHandle {
    int32_t index;      // Direct index into entities array [0, MAX_LE_ENTITIES)
    int32_t generation; // Generation counter for validation
};
```

#### Updated Entity Structure

```c
// src/core/le_entity.h

struct LEEntity {
    int id;                                // Unique ID (for serialization/debugging)
    int generation;                        // Generation counter
    char name[ENTITY_NAME_LEN];
    char tag[ENTITY_TAG_LEN];
    enum EntityRole role;
    int component_mask;
    int component_indices[Component_Count];
    int active;
    int persistent;
    int index;                             // NEW: Index in array (for quick lookup)
};
```

#### Updated Entity Lookup (O(1) instead of O(n))

```c
// src/core/le_entity.cpp

struct LEEntity* GetLEEntity(struct LEEntityTable* table, struct LEEntityHandle handle) {
    if (!table) return NULL;

    // Bounds check
    if (handle.index < 0 || handle.index >= MAX_LE_ENTITIES) {
        return NULL;
    }

    struct LEEntity* entity = &table->entities[handle.index];

    // Validate entity is active and generation matches
    if (entity->id == 0 || entity->generation != handle.generation) {
        return NULL;
    }

    return entity;  // O(1) lookup!
}
```

#### Handle Creation

```c
// src/core/le_entity.cpp

struct LEEntityHandle MakeLEEntityHandle(int32_t index, int32_t generation) {
    struct LEEntityHandle handle;
    handle.index = index;
    handle.generation = generation;
    return handle;
}

// When creating entity:
struct LEEntityHandle CreateLEEntity(struct LEEntityTable* table, const char* name) {
    // ... find free slot at index i ...

    struct LEEntity* entity = &table->entities[i];
    entity->id = table->next_entity_id++;
    entity->generation = entity->generation;  // Preserve generation
    entity->index = i;  // NEW: Store index in entity

    return MakeLEEntityHandle(i, entity->generation);
}
```

---

## Entity Reference System

### EntityReference Structure (Simplified)

```c
// src/core/entity_reference.h

#ifndef ENTITY_REFERENCE_H
#define ENTITY_REFERENCE_H

#include "le_entity.h"
#include "component.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Entity reference - stores a handle with optional component filter
struct EntityReference {
    struct LEEntityHandle handle;         // Entity handle (index + generation)
    enum ComponentType component_filter;  // Required component type (0 = any)
};

// Reference validation result
enum ReferenceStatus {
    RefStatus_Valid,             // Reference is valid
    RefStatus_None,              // No reference set (handle.index == -1)
    RefStatus_InvalidHandle,     // Handle is out of bounds
    RefStatus_EntityDeleted,     // Entity was deleted (generation mismatch)
    RefStatus_ComponentMissing   // Entity exists but missing required component
};

// ============================================================================
// Entity Reference Management
// ============================================================================

// Create entity reference
struct EntityReference CreateEntityReference(struct LEEntityHandle handle,
                                             enum ComponentType component_filter);

// Create empty reference
struct EntityReference CreateEntityReferenceNone(void);

// Check if reference is set
int IsEntityReferenceSet(const struct EntityReference* ref);

// Clear reference
void ClearEntityReference(struct EntityReference* ref);

// ============================================================================
// Reference Resolution (No Caching)
// ============================================================================

// Resolve reference to entity (NULL if invalid)
struct LEEntity* ResolveEntityReference(struct LevelData* level,
                                        const struct EntityReference* ref);

// Get reference status (for UI feedback)
enum ReferenceStatus GetReferenceStatus(struct LevelData* level,
                                        const struct EntityReference* ref);

// Validate reference (returns 1 if valid)
int ValidateEntityReference(struct LevelData* level,
                            const struct EntityReference* ref);

// Get status message for UI display
const char* GetReferenceStatusMessage(enum ReferenceStatus status);

// ============================================================================
// Entity Query for References (for picker UI)
// ============================================================================

// Callback for entity iteration
typedef void (*EntityQueryCallback)(struct LEEntity* entity,
                                    struct LEEntityHandle handle,
                                    void* user_data);

// Query entities with specific component
void QueryEntitiesWithComponent(struct LevelData* level,
                                enum ComponentType component_type,
                                EntityQueryCallback callback,
                                void* user_data);

// Count entities with specific component
int GetEntityCountWithComponent(struct LevelData* level,
                                enum ComponentType component_type);

#ifdef __cplusplus
}
#endif

#endif // ENTITY_REFERENCE_H
```

### EntityReference Implementation

```c
// src/core/entity_reference.cpp

#include "entity_reference.h"
#include "le_entity.h"
#include "game_manager.h"
#include <string.h>

// ============================================================================
// Entity Reference Management
// ============================================================================

struct EntityReference CreateEntityReference(struct LEEntityHandle handle,
                                             enum ComponentType component_filter) {
    struct EntityReference ref;
    ref.handle = handle;
    ref.component_filter = component_filter;
    return ref;
}

struct EntityReference CreateEntityReferenceNone(void) {
    struct EntityReference ref;
    ref.handle.index = -1;  // Invalid index means "no reference"
    ref.handle.generation = 0;
    ref.component_filter = Component_None;
    return ref;
}

int IsEntityReferenceSet(const struct EntityReference* ref) {
    return ref && ref->handle.index >= 0;
}

void ClearEntityReference(struct EntityReference* ref) {
    if (ref) {
        ref->handle.index = -1;
        ref->handle.generation = 0;
        ref->component_filter = Component_None;
    }
}

// ============================================================================
// Reference Resolution
// ============================================================================

struct LEEntity* ResolveEntityReference(struct LevelData* level,
                                        const struct EntityReference* ref) {
    if (!level || !ref) return NULL;

    // Check if reference is set
    if (ref->handle.index < 0) {
        return NULL;  // No reference
    }

    // Resolve entity (O(1) with new handle system)
    struct LEEntity* entity = GetLEEntity(&level->entity_table, ref->handle);
    if (!entity) {
        return NULL;  // Entity deleted or invalid
    }

    // Validate component filter
    if (ref->component_filter != Component_None) {
        if (!HasLEComponent(&level->entity_table, &level->components, ref->handle,
                           ref->component_filter)) {
            return NULL;  // Missing required component
        }
    }

    return entity;  // Valid reference
}

enum ReferenceStatus GetReferenceStatus(struct LevelData* level,
                                        const struct EntityReference* ref) {
    if (!level || !ref) return RefStatus_InvalidHandle;

    // Check if reference is set
    if (ref->handle.index < 0) {
        return RefStatus_None;
    }

    // Bounds check
    if (ref->handle.index >= MAX_LE_ENTITIES) {
        return RefStatus_InvalidHandle;
    }

    // Get entity
    struct LEEntity* entity = GetLEEntity(&level->entity_table, ref->handle);
    if (!entity) {
        return RefStatus_EntityDeleted;  // Generation mismatch or deleted
    }

    // Validate component filter
    if (ref->component_filter != Component_None) {
        if (!HasLEComponent(&level->entity_table, &level->components, ref->handle,
                           ref->component_filter)) {
            return RefStatus_ComponentMissing;
        }
    }

    return RefStatus_Valid;
}

int ValidateEntityReference(struct LevelData* level,
                            const struct EntityReference* ref) {
    return GetReferenceStatus(level, ref) == RefStatus_Valid;
}

const char* GetReferenceStatusMessage(enum ReferenceStatus status) {
    switch (status) {
        case RefStatus_Valid:           return "Valid";
        case RefStatus_None:            return "None";
        case RefStatus_InvalidHandle:   return "Invalid Handle";
        case RefStatus_EntityDeleted:   return "Entity Deleted";
        case RefStatus_ComponentMissing: return "Component Missing";
        default:                        return "Unknown";
    }
}

// ============================================================================
// Entity Query
// ============================================================================

void QueryEntitiesWithComponent(struct LevelData* level,
                                enum ComponentType component_type,
                                EntityQueryCallback callback,
                                void* user_data) {
    if (!level || !callback) return;

    for (int i = 0; i < MAX_LE_ENTITIES; i++) {
        struct LEEntity* entity = &level->entity_table.entities[i];
        if (entity->id == 0) continue;  // Skip free slots

        struct LEEntityHandle handle = MakeLEEntityHandle(i, entity->generation);

        // Check component filter
        if (component_type != Component_None) {
            if (!HasLEComponent(&level->entity_table, &level->components, handle,
                               component_type)) {
                continue;
            }
        }

        callback(entity, handle, user_data);
    }
}

int GetEntityCountWithComponent(struct LevelData* level,
                                enum ComponentType component_type) {
    if (!level) return 0;

    int count = 0;
    for (int i = 0; i < MAX_LE_ENTITIES; i++) {
        struct LEEntity* entity = &level->entity_table.entities[i];
        if (entity->id == 0) continue;

        if (component_type == Component_None) {
            count++;
        } else {
            struct LEEntityHandle handle = MakeLEEntityHandle(i, entity->generation);
            if (HasLEComponent(&level->entity_table, &level->components, handle,
                              component_type)) {
                count++;
            }
        }
    }
    return count;
}
```

---

## Script Integration

### Extended Script Parameter Types

```c
// src/scripts/script_registry.h

// Add to enum ScriptParamType:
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
    ParamType_EntityRefCamera,     // Entity with Camera component
};

// Script parameter definition
struct ScriptParamDef {
    char name[PARAM_NAME_LEN];
    enum ScriptParamType type;
    float default_value;
    float min_value;
    float max_value;
    char description[64];

    // Entity reference fields
    enum ComponentType component_filter;  // For entity ref types
    int allow_none;                       // Allow "None" selection
};

// Helper to add entity reference parameter
void AddScriptParamEntityRef(struct ScriptInfo* info, const char* name,
                             enum ComponentType component_filter,
                             int allow_none, const char* desc);
```

### Entity Reference Storage in Script Parameters

Entity references are encoded in the params array:

```c
// Encoding: Uses 2 consecutive float slots
// params[i]     = handle.index (as float)
// params[i + 1] = handle.generation (as float)
// component_filter is stored in ScriptParamDef, not in params

void EncodeEntityReferenceInParams(struct ScriptInstance* instance, int param_index,
                                  const struct EntityReference* ref) {
    if (!instance || !ref || param_index >= 14) return;  // Need 2 slots

    instance->params[param_index] = (float)ref->handle.index;
    instance->params[param_index + 1] = (float)ref->handle.generation;
}

struct EntityReference DecodeEntityReferenceFromParams(const struct ScriptInstance* instance,
                                                       int param_index,
                                                       enum ComponentType component_filter) {
    struct EntityReference ref = CreateEntityReferenceNone();

    if (!instance || param_index >= 14) return ref;

    ref.handle.index = (int32_t)instance->params[param_index];
    ref.handle.generation = (int32_t)instance->params[param_index + 1];
    ref.component_filter = component_filter;

    return ref;
}
```

### Script Helper API

```c
// src/scripts/script_entity_ref.h

#ifndef SCRIPT_ENTITY_REF_H
#define SCRIPT_ENTITY_REF_H

#include "../core/entity_reference.h"
#include "../level/level_data.h"

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// Script Entity Reference Helpers
// ============================================================================

// Get referenced entity from script parameter
struct LEEntity* GetScriptEntityRef(struct LevelData* level,
                                    struct ScriptInstance* instance,
                                    int param_index,
                                    enum ComponentType component_filter);

// Check if script entity reference is valid
int IsScriptEntityRefValid(struct LevelData* level,
                           struct ScriptInstance* instance,
                           int param_index,
                           enum ComponentType component_filter);

// Get entity handle from script parameter
struct LEEntityHandle GetScriptEntityRefHandle(const struct ScriptInstance* instance,
                                                int param_index);

// ============================================================================
// Component-Specific Helpers
// ============================================================================

struct TransformComponent* GetScriptEntityRefTransform(struct LevelData* level,
                                                       struct ScriptInstance* instance,
                                                       int param_index);

struct LERenderComponent* GetScriptEntityRefRender(struct LevelData* level,
                                                   struct ScriptInstance* instance,
                                                   int param_index);

struct ScriptComponent* GetScriptEntityRefScript(struct LevelData* level,
                                                 struct ScriptInstance* instance,
                                                 int param_index);

struct ColliderComponent* GetScriptEntityRefCollider(struct LevelData* level,
                                                     struct ScriptInstance* instance,
                                                     int param_index);

struct CameraComponent* GetScriptEntityRefCamera(struct LevelData* level,
                                                 struct ScriptInstance* instance,
                                                 int param_index);

#ifdef __cplusplus
}
#endif

#endif // SCRIPT_ENTITY_REF_H
```

---

## Serialization

### Entity Reference JSON Format

```json
{
  "entity_ref": {
    "entity_id": 42,           // Unique ID (for human readability)
    "handle_index": 5,         // Handle index
    "handle_generation": 3,    // Handle generation
    "component_filter": 1      // ComponentType enum value
  }
}
```

### Serialization Functions

```c
// src/level/entity_reference_serializer.h

#ifndef ENTITY_REFERENCE_SERIALIZER_H
#define ENTITY_REFERENCE_SERIALIZER_H

#include "../core/entity_reference.h"
#include "../../external/cjson/cJSON.h"

#ifdef __cplusplus
extern "C" {
#endif

// Serialize entity reference to JSON
cJSON* SerializeEntityReference(const struct EntityReference* ref,
                                struct LevelData* level);

// Deserialize entity reference from JSON
// Note: Must remap handle index during load (uses entity_id for lookup)
struct EntityReference DeserializeEntityReference(cJSON* json,
                                                  struct LevelData* level);

#ifdef __cplusplus
}
#endif

#endif // ENTITY_REFERENCE_SERIALIZER_H
```

### Important: Handle Remapping During Load

Because handles use direct indices which can change between save/load, we must:

1. **Save**: Store both entity ID (for remapping) and handle (for validation)
2. **Load**: Look up entity by ID, get current handle with new index
3. **Validate**: Check generation counter to detect deleted entities

```c
// src/level/entity_reference_serializer.cpp

cJSON* SerializeEntityReference(const struct EntityReference* ref,
                                struct LevelData* level) {
    cJSON* obj = cJSON_CreateObject();

    // Get entity to store its ID
    struct LEEntity* entity = ResolveEntityReference(level, ref);
    if (entity) {
        cJSON_AddNumberToObject(obj, "entity_id", entity->id);
        cJSON_AddNumberToObject(obj, "handle_index", ref->handle.index);
        cJSON_AddNumberToObject(obj, "handle_generation", ref->handle.generation);
    } else {
        // Store invalid reference (maybe entity was deleted)
        cJSON_AddNumberToObject(obj, "entity_id", 0);
        cJSON_AddNumberToObject(obj, "handle_index", -1);
        cJSON_AddNumberToObject(obj, "handle_generation", 0);
    }

    cJSON_AddNumberToObject(obj, "component_filter", ref->component_filter);

    return obj;
}

struct EntityReference DeserializeEntityReference(cJSON* json,
                                                  struct LevelData* level) {
    struct EntityReference ref = CreateEntityReferenceNone();

    if (!json || !level) return ref;

    cJSON* entity_id_obj = cJSON_GetObjectItem(json, "entity_id");
    cJSON* comp_filter_obj = cJSON_GetObjectItem(json, "component_filter");

    if (!entity_id_obj) return ref;

    int entity_id = entity_id_obj->valueint;
    if (entity_id == 0) return ref;  // No reference

    // Find entity by ID and get current handle
    struct LEEntityHandle handle = FindLEEntityByID(&level->entity_table, entity_id);
    if (handle.index < 0) {
        // Entity not found (was deleted or level changed)
        LOG_SYSTEM("Entity reference to ID %d could not be resolved during load", entity_id);
        return ref;
    }

    ref.handle = handle;
    ref.component_filter = comp_filter_obj ? comp_filter_obj->valueint : Component_None;

    return ref;
}

// New helper function needed:
struct LEEntityHandle FindLEEntityByID(struct LEEntityTable* table, int entity_id) {
    struct LEEntityHandle invalid = {-1, 0};

    if (!table || entity_id == 0) return invalid;

    for (int i = 0; i < MAX_LE_ENTITIES; i++) {
        struct LEEntity* entity = &table->entities[i];
        if (entity->id == entity_id) {
            return MakeLEEntityHandle(i, entity->generation);
        }
    }

    return invalid;  // Not found
}
```

---

## Editor UI

### Entity Picker Widget

```c
// src/editor/entity_picker.h

#ifndef ENTITY_PICKER_H
#define ENTITY_PICKER_H

#include "../core/entity_reference.h"
#include "../level/level_data.h"

#ifdef __cplusplus
extern "C" {
#endif

// Entity picker state (global singleton for simplicity)
struct EntityPickerState {
    int show_picker;                     // Is picker open
    char search_filter[64];              // Search text
    enum ComponentType component_filter; // Component requirement
    int allow_none;                      // Allow "None" selection
    struct EntityReference* target_ref;  // Reference being edited
    char picker_title[128];              // Picker window title
};

extern struct EntityPickerState g_entity_picker;

// ============================================================================
// Entity Reference Field Rendering
// ============================================================================

// Render entity reference field in property inspector
// Returns 1 if reference was modified
int RenderEntityReferenceField(struct LevelData* level,
                               const char* label,
                               struct EntityReference* ref,
                               enum ComponentType component_filter,
                               int allow_none);

// ============================================================================
// Entity Picker Popup
// ============================================================================

// Open entity picker
void OpenEntityPicker(const char* label,
                     struct EntityReference* ref,
                     enum ComponentType component_filter,
                     int allow_none);

// Render entity picker popup (call in editor UI loop)
void RenderEntityPickerPopup(struct LevelData* level);

// Close entity picker
void CloseEntityPicker(void);

// ============================================================================
// Utilities
// ============================================================================

// Get component type name for UI display
const char* GetComponentTypeName(enum ComponentType type);

#ifdef __cplusplus
}
#endif

#endif // ENTITY_PICKER_H
```

### Entity Reference Field UI Implementation

```c
// src/editor/entity_picker.cpp

#include "entity_picker.h"
#include "../external/imgui/imgui.h"
#include <string.h>

struct EntityPickerState g_entity_picker = {0};

int RenderEntityReferenceField(struct LevelData* level,
                               const char* label,
                               struct EntityReference* ref,
                               enum ComponentType component_filter,
                               int allow_none) {
    if (!level || !ref || !label) return 0;

    int modified = 0;

    ImGui::PushID(label);

    // Get current entity name
    char entity_name[128] = "None";
    struct LEEntity* entity = ResolveEntityReference(level, ref);
    if (entity) {
        snprintf(entity_name, sizeof(entity_name), "%s", entity->name);
    }

    // Get reference status for visual feedback
    enum ReferenceStatus status = GetReferenceStatus(level, ref);

    // Color based on status
    if (status == RefStatus_Valid) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.6f, 0.2f, 1.0f));
    } else if (status == RefStatus_None) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.4f, 0.4f, 0.4f, 1.0f));
    } else {
        // Invalid reference (red)
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.8f, 0.2f, 0.2f, 1.0f));
    }

    // Button to open picker
    ImGui::Text("%s", label);
    ImGui::SameLine();
    if (ImGui::Button(entity_name, ImVec2(200, 0))) {
        OpenEntityPicker(label, ref, component_filter, allow_none);
    }

    ImGui::PopStyleColor();

    // Show status tooltip
    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::Text("Status: %s", GetReferenceStatusMessage(status));
        if (component_filter != Component_None) {
            ImGui::Text("Required: %s", GetComponentTypeName(component_filter));
        }
        ImGui::EndTooltip();
    }

    // Clear button
    ImGui::SameLine();
    if (ImGui::Button("X", ImVec2(20, 0))) {
        ClearEntityReference(ref);
        modified = 1;
    }

    ImGui::PopID();

    return modified;
}

void OpenEntityPicker(const char* label,
                     struct EntityReference* ref,
                     enum ComponentType component_filter,
                     int allow_none) {
    g_entity_picker.show_picker = 1;
    g_entity_picker.component_filter = component_filter;
    g_entity_picker.allow_none = allow_none;
    g_entity_picker.target_ref = ref;
    snprintf(g_entity_picker.picker_title, sizeof(g_entity_picker.picker_title),
             "Select Entity - %s", label);
    memset(g_entity_picker.search_filter, 0, sizeof(g_entity_picker.search_filter));
}

void RenderEntityPickerPopup(struct LevelData* level) {
    if (!g_entity_picker.show_picker || !level) return;

    ImGui::OpenPopup(g_entity_picker.picker_title);

    if (ImGui::BeginPopupModal(g_entity_picker.picker_title, &g_entity_picker.show_picker,
                               ImGuiWindowFlags_AlwaysAutoResize)) {

        // Search filter
        ImGui::InputText("Search", g_entity_picker.search_filter,
                        sizeof(g_entity_picker.search_filter));

        ImGui::Separator();

        // "None" option
        if (g_entity_picker.allow_none) {
            if (ImGui::Selectable("None")) {
                ClearEntityReference(g_entity_picker.target_ref);
                CloseEntityPicker();
            }
            ImGui::Separator();
        }

        // Entity list
        ImGui::BeginChild("EntityList", ImVec2(400, 300), true);

        for (int i = 0; i < MAX_LE_ENTITIES; i++) {
            struct LEEntity* entity = &level->entity_table.entities[i];
            if (entity->id == 0) continue;  // Skip free slots

            struct LEEntityHandle handle = MakeLEEntityHandle(i, entity->generation);

            // Filter by component
            if (g_entity_picker.component_filter != Component_None) {
                if (!HasLEComponent(&level->entity_table, &level->components, handle,
                                   g_entity_picker.component_filter)) {
                    continue;
                }
            }

            // Filter by search text
            if (g_entity_picker.search_filter[0] != '\0') {
                if (strstr(entity->name, g_entity_picker.search_filter) == NULL) {
                    continue;
                }
            }

            // Selectable entity
            char label[256];
            snprintf(label, sizeof(label), "%s (ID: %d)", entity->name, entity->id);

            if (ImGui::Selectable(label)) {
                // Set reference
                g_entity_picker.target_ref->handle = handle;
                g_entity_picker.target_ref->component_filter = g_entity_picker.component_filter;
                CloseEntityPicker();
            }
        }

        ImGui::EndChild();

        ImGui::Separator();

        if (ImGui::Button("Cancel")) {
            CloseEntityPicker();
        }

        ImGui::EndPopup();
    }

    if (!g_entity_picker.show_picker) {
        ImGui::CloseCurrentPopup();
    }
}

void CloseEntityPicker(void) {
    g_entity_picker.show_picker = 0;
    g_entity_picker.target_ref = NULL;
}

const char* GetComponentTypeName(enum ComponentType type) {
    switch (type) {
        case Component_Transform:  return "Transform";
        case Component_Render:     return "Render";
        case Component_Script:     return "Script";
        case Component_Collider:   return "Collider";
        case Component_Camera:     return "Camera";
        case Component_Light:      return "Light";
        case Component_SpawnPoint: return "SpawnPoint";
        case Component_Transition: return "Transition";
        default:                   return "Any";
    }
}
```

---

## Example Script Usage

### Follow Target Script

```c
// src/scripts/gameplay/follow_target_script.cpp

#include "../script_registry.h"
#include "../script_entity_ref.h"
#include "../../core/component.h"
#include "../../level/level_data.h"
#include <math.h>

void FollowTargetScript_Update(struct LEEntity* self, struct LevelData* level, float dt) {
    struct LEEntityHandle self_handle = MakeLEEntityHandle(self->index, self->generation);
    struct ScriptComponent* script = GetLEScript(&level->entity_table, &level->components, self_handle);
    struct TransformComponent* transform = GetLETransform(&level->entity_table, &level->components, self_handle);

    if (!script || !transform || script->instance_count == 0) return;

    struct ScriptInstance* instance = &script->instances[0];

    // Get target entity from parameter 0 (EntityRefTransform)
    // Params layout: [0]=handle.index, [1]=handle.generation, [2]=follow_speed, [3]=stop_distance
    struct TransformComponent* target_transform = GetScriptEntityRefTransform(level, instance, 0);
    if (!target_transform) return;  // No valid target

    // Get follow parameters
    float follow_speed = instance->params[2];
    float stop_distance = instance->params[3];

    // Calculate direction to target
    float dx = target_transform->position[0] - transform->position[0];
    float dy = target_transform->position[1] - transform->position[1];
    float dz = target_transform->position[2] - transform->position[2];

    float dist = sqrtf(dx * dx + dy * dy + dz * dz);

    // Move towards target if beyond stop distance
    if (dist > stop_distance && dist > 0.001f) {
        float t = (follow_speed * dt) / dist;
        if (t > 1.0f) t = 1.0f;

        transform->position[0] += dx * t;
        transform->position[1] += dy * t;
        transform->position[2] += dz * t;
    }
}

void RegisterFollowTargetScript(void) {
    struct ScriptInfo info = CreateScriptInfo("FollowTarget",
                                             "Makes this entity follow a target entity");

    // Add entity reference parameter (uses 2 param slots: 0, 1)
    AddScriptParamEntityRef(&info, "target", Component_Transform, 0,
                           "Target entity to follow");

    // Add regular parameters (param slots: 2, 3)
    AddScriptParamFloat(&info, "follow_speed", 5.0f, 0.1f, 50.0f, "Movement speed");
    AddScriptParamFloat(&info, "stop_distance", 1.0f, 0.0f, 10.0f, "Distance to stop at");

    info.update = FollowTargetScript_Update;
    RegisterScript(&info);
}
```

---

## Migration Strategy

### Serialization Backward Compatibility

Old levels without entity references will continue to work:
- Entity reference parameters default to "None"
- Scripts without references work normally

### Handle Structure Migration

**Challenge:** Changing from `{id, generation}` to `{index, generation}` affects serialization.

**Solution:**
1. Save files store entity IDs (not handles)
2. During load, look up entity by ID to get current handle
3. Add level version field to detect old formats

```c
// In level loader:
if (level_version < 2) {
    // Old format: handles stored entity IDs
    // Convert to new format during load
    handle = FindLEEntityByID(&level->entity_table, saved_id);
} else {
    // New format: handles stored indices
    // Still validate via entity ID for safety
    handle = FindLEEntityByID(&level->entity_table, saved_id);
}
```

---

## Performance Characteristics

### Entity Lookup
- **Old**: O(n) linear search through 10,000 entities
- **New**: O(1) direct array indexing
- **Improvement**: ~10,000x faster for typical cases

### Reference Resolution (No Caching)
- Resolve reference: O(1) - direct lookup
- Validate component: O(1) - component mask check
- Total: O(1)

### Entity Query (for picker UI)
- Query entities with component: O(n) - iterates all entities
- Filter by search text: O(n * m) - where m is string comparison
- **Acceptable**: Only happens during editor interaction, not runtime

---

## Future Enhancements (Phase 2+)

### Caching Layer (Optional)

If profiling shows reference resolution is a bottleneck:

1. Add hash-based cache with O(1) lookup
2. Implement LRU eviction policy
3. Integrate invalidation with entity changes
4. Benchmark to verify performance gain

### Advanced Features

1. **Reference events** - Notify when referenced entity changes
2. **Reference visualization** - Draw lines between entities in editor
3. **Reference search** - Find all entities referencing a specific entity
4. **Batch reference updates** - Update multiple references efficiently

---

## Summary of Changes from Original Design

| Aspect | Original | Revised | Reason |
|--------|----------|---------|--------|
| **Entity lookup** | O(n) linear search | O(1) direct indexing | Performance |
| **Handle structure** | `{id, generation}` | `{index, generation}` | Enable O(1) lookup |
| **Cached pointers** | Stored `LEEntity*` | Only store handle | Memory safety |
| **Cached names** | Stored in reference | Looked up when needed | Avoid stale data |
| **Caching** | Frame-based cache | No caching initially | Simplicity |
| **Serialization** | Handle directly | Entity ID + remapping | Handle compatibility |

---

## Conclusion

This revised design prioritizes:
1. **Safety** - No raw pointers, always validate through handles
2. **Performance** - O(1) entity lookup instead of O(n)
3. **Simplicity** - No caching complexity in initial implementation
4. **Correctness** - Proper handle validation and component filtering

The design follows the reference implementation patterns while adapting to the LE entity system's component-based architecture.
