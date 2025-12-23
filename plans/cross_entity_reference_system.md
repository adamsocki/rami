# Cross-Entity Reference System Design

## Overview

This document describes the design for a robust cross-entity referencing system for the Rami Engine editor, similar to Unity's GameObject references or Unreal Engine's Object references. The system allows developers to define serialized variables within scripts that target specific component types, with a filtered selection mechanism in the editor UI.

## System Architecture

### Core Components

```
┌─────────────────────────────────────────────────────────────────┐
│                     Cross-Entity Reference System               │
├─────────────────────────────────────────────────────────────────┤
│                                                                   │
│  ┌──────────────────┐    ┌──────────────────┐                   │
│  │ Entity Reference │    │ Reference Cache  │                   │
│  │    Data Type     │◄───│   (Runtime)      │                   │
│  └────────┬─────────┘    └──────────────────┘                   │
│           │                                                      │
│           ▼                                                      │
│  ┌──────────────────┐    ┌──────────────────┐                   │
│  │ Reference        │    │ Entity Picker    │                   │
│  │ Resolver         │◄───│    UI            │                   │
│  └────────┬─────────┘    └──────────────────┘                   │
│           │                                                      │
│           ▼                                                      │
│  ┌──────────────────┐    ┌──────────────────┐                   │
│  │ Reference        │    │ Script Parameter │                   │
│  │ Serializer       │◄───│   Integration    │                   │
│  └──────────────────┘    └──────────────────┘                   │
│                                                                   │
└─────────────────────────────────────────────────────────────────┘
```

## 1. Entity Reference Data Structures

### 1.1 Entity Reference Type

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

// Entity reference - stores a reference to an entity with optional component filter
struct EntityReference {
    int32_t entity_id;           // Target entity ID (0 = none)
    int32_t generation;          // Generation counter for validation
    enum ComponentType component_filter;  // Required component type (0 = any)
    char entity_name[ENTITY_NAME_LEN];    // Cached name for display
};

// Reference validation result
enum ReferenceStatus {
    RefStatus_Valid,             // Reference is valid and points to existing entity
    RefStatus_Invalid,           // Entity ID is 0 (no reference)
    RefStatus_EntityNotFound,    // Entity with ID doesn't exist
    RefStatus_GenerationMismatch,// Entity exists but generation doesn't match
    RefStatus_ComponentMissing   // Entity exists but missing required component
};

// Resolved entity reference (runtime cache)
struct ResolvedReference {
    struct LEEntity* entity;     // Pointer to entity (NULL if invalid)
    struct LEEntityHandle handle;// Valid handle for entity access
    enum ReferenceStatus status; // Current validation status
    int32_t last_check_frame;    // Frame when last validated (for caching)
};

// Reference cache for runtime performance
#define MAX_REFERENCES 1024

struct ReferenceCache {
    struct ResolvedReference cache[MAX_REFERENCES];
    int32_t cache_count;
    int32_t current_frame;
};

// Global reference cache
extern struct ReferenceCache g_reference_cache;

// ============================================================================
// Entity Reference Management
// ============================================================================

// Initialize reference system
void InitReferenceSystem(void);
void CleanupReferenceSystem(void);

// Create entity reference
struct EntityReference CreateEntityReference(int32_t entity_id, int32_t generation, 
                                            enum ComponentType component_filter);
struct EntityReference CreateEntityReferenceNone(void);

// Check if reference is set
int IsEntityReferenceSet(const struct EntityReference* ref);

// Clear reference
void ClearEntityReference(struct EntityReference* ref);

// ============================================================================
// Reference Resolution
// ============================================================================

// Resolve reference to entity (with caching)
struct LEEntity* ResolveEntityReference(struct LevelData* level, 
                                        const struct EntityReference* ref);

// Resolve reference with full status information
struct ResolvedReference ResolveEntityReferenceFull(struct LevelData* level,
                                                    const struct EntityReference* ref);

// Get reference status
enum ReferenceStatus GetReferenceStatus(struct LevelData* level,
                                        const struct EntityReference* ref);

// Validate reference (returns 1 if valid)
int ValidateEntityReference(struct LevelData* level,
                           const struct EntityReference* ref);

// ============================================================================
// Reference Cache Management
// ============================================================================

// Update cache frame counter (call once per frame)
void UpdateReferenceCacheFrame(void);

// Clear reference cache (call when entities are added/removed)
void ClearReferenceCache(void);

// Invalidate cache for specific entity
void InvalidateReferenceCacheForEntity(int32_t entity_id);

// ============================================================================
// Entity Query for References
// ============================================================================

// Get all entities with specific component (for picker UI)
typedef void (*EntityQueryCallback)(struct LEEntity* entity, 
                                    struct LEEntityHandle handle,
                                    void* user_data);

void QueryEntitiesWithComponent(struct LevelData* level,
                                enum ComponentType component_type,
                                EntityQueryCallback callback,
                                void* user_data);

// Get count of entities with specific component
int GetEntityCountWithComponent(struct LevelData* level,
                                enum ComponentType component_type);

// ============================================================================
// Reference Utilities
// ============================================================================

// Get display name for reference (entity name or status message)
const char* GetEntityReferenceDisplayName(struct LevelData* level,
                                          const struct EntityReference* ref,
                                          char* buffer, size_t buffer_size);

// Get entity name from reference (returns NULL if invalid)
const char* GetEntityReferenceName(struct LevelData* level,
                                   const struct EntityReference* ref);

// Check if reference points to specific entity
int EntityReferenceEquals(const struct EntityReference* ref,
                         int32_t entity_id, int32_t generation);

#ifdef __cplusplus
}
#endif

#endif // ENTITY_REFERENCE_H
```

## 2. Script Parameter Integration

### 2.1 Extended Script Parameter Types

```c
// src/scripts/script_registry.h (modifications)

// Add to existing enum ScriptParamType:
enum ScriptParamType {
    ParamType_Float,
    ParamType_Int,
    ParamType_Bool,
    ParamType_Vec3,
    ParamType_String,
    ParamType_EntityRef,        // NEW: Entity reference
    ParamType_EntityRefTransform, // NEW: Entity with Transform component
    ParamType_EntityRefRender,     // NEW: Entity with Render component
    ParamType_EntityRefScript,     // NEW: Entity with Script component
    ParamType_EntityRefCollider,   // NEW: Entity with Collider component
    ParamType_EntityRefCamera,     // NEW: Entity with Camera component
    ParamType_EntityRefLight       // NEW: Entity with Light component
};

// Extended ScriptParamDef for entity references
struct ScriptParamDef {
    char name[PARAM_NAME_LEN];
    enum ScriptParamType type;
    float default_value;         // For float/int/bool
    float min_value;             // For numeric types
    float max_value;             // For numeric types
    char description[64];        // Tooltip for editor
    
    // NEW: Entity reference specific fields
    enum ComponentType component_filter;  // Required component type
    int allow_none;             // Allow "None" selection
};

// New helper functions for entity reference parameters
void AddScriptParamEntityRef(struct ScriptInfo* info, const char* name,
                             enum ComponentType component_filter,
                             int allow_none, const char* desc);
```

### 2.2 Entity Reference Parameter Storage

Entity references will be stored in script instance parameters using a compact encoding:

```c
// Entity reference stored in params array:
// params[index]     = entity_id (as float, 0 = none)
// params[index + 1] = generation (as float)
// params[index + 2] = component_filter (as float, for validation)

// Helper functions to encode/decode entity references in params
void EncodeEntityReferenceInParams(struct ScriptInstance* instance, int param_index,
                                  const struct EntityReference* ref);
struct EntityReference DecodeEntityReferenceFromParams(const struct ScriptInstance* instance,
                                                      int param_index);
```

## 3. Entity Picker UI

### 3.1 Entity Picker Widget

```c
// src/editor/entity_picker.h

#ifndef ENTITY_PICKER_H
#define ENTITY_PICKER_H

#include "../core/entity_reference.h"
#include "../core/component.h"
#include "../core/le_entity.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Entity picker state
struct EntityPickerState {
    int show_picker;                    // Is picker currently open
    char search_filter[64];             // Search/filter text
    enum ComponentType component_filter;// Component type filter
    int allow_none;                     // Allow "None" selection
    struct EntityReference* target_ref; // Reference being edited
    char picker_label[128];             // Label for picker window
};

// Global entity picker state
extern struct EntityPickerState g_entity_picker;

// ============================================================================
// Entity Picker UI
// ============================================================================

// Render entity reference field in property panel
// Returns 1 if reference was changed
int RenderEntityReferenceField(struct LevelData* level,
                               const char* label,
                               struct EntityReference* ref,
                               enum ComponentType component_filter,
                               int allow_none);

// Open entity picker for a reference
void OpenEntityPicker(struct LevelData* level,
                      const char* label,
                      struct EntityReference* ref,
                      enum ComponentType component_filter,
                      int allow_none);

// Render entity picker popup window
void RenderEntityPickerPopup(struct LevelData* level);

// Close entity picker
void CloseEntityPicker(void);

// ============================================================================
// Entity Picker Helpers
// ============================================================================

// Get component type name for display
const char* GetComponentTypeName(enum ComponentType type);

// Get component type filter options
int GetComponentTypeFilterOptions(const char** options, int max_options);

#ifdef __cplusplus
}
#endif

#endif // ENTITY_PICKER_H
```

### 3.2 Entity Picker UI Implementation

The entity picker will provide:
- Search/filter by entity name
- Filter by component type
- Display entity role and name
- Show "None" option if allowed
- Visual indication of reference validity
- Tooltip with entity details

## 4. Serialization Integration

### 4.1 Entity Reference Serialization

```c
// src/level/entity_reference_serializer.h

#ifndef ENTITY_REFERENCE_SERIALIZER_H
#define ENTITY_REFERENCE_SERIALIZER_H

#include "../core/entity_reference.h"
#include "../../external/cjson/cJSON.h"

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// Entity Reference Serialization
// ============================================================================

// Serialize entity reference to JSON
cJSON* SerializeEntityReference(const struct EntityReference* ref);

// Deserialize entity reference from JSON
void DeserializeEntityReference(cJSON* json, struct EntityReference* ref);

// Serialize entity reference array
cJSON* SerializeEntityReferenceArray(const struct EntityReference* refs, int count);

// Deserialize entity reference array
void DeserializeEntityReferenceArray(cJSON* json, struct EntityReference* refs, 
                                     int max_count, int* out_count);

#ifdef __cplusplus
}
#endif

#endif // ENTITY_REFERENCE_SERIALIZER_H
```

### 4.2 Integration with Level Saver/Loader

Modify `src/level/level_saver.cpp` and `src/level/level_loader.cpp` to handle entity references in script parameters:

```c
// In SerializeScript() - add entity reference handling:
if (instance->param_count > 0) {
    cJSON* params = cJSON_CreateArray();
    for (int j = 0; j < instance->param_count; j++) {
        // Check if this parameter is an entity reference
        struct ScriptInfo* info = FindScript(instance->script_name);
        if (info && j < info->param_count) {
            enum ScriptParamType param_type = info->params[j].type;
            if (param_type >= ParamType_EntityRef) {
                // Encode as entity reference object
                struct EntityReference ref = DecodeEntityReferenceFromParams(instance, j);
                cJSON* ref_obj = SerializeEntityReference(&ref);
                cJSON_AddItemToArray(params, ref_obj);
                j += 2; // Skip the extra params used for encoding
                continue;
            }
        }
        // Regular parameter
        cJSON_AddItemToArray(params, cJSON_CreateNumber(instance->params[j]));
    }
    cJSON_AddItemToObject(script_obj, "params", params);
}

// In ParseScriptComponent() - add entity reference handling:
if (params && cJSON_IsArray(params)) {
    int param_count = cJSON_GetArraySize(params);
    int param_idx = 0;
    for (int j = 0; j < param_count && param_idx < 16; j++) {
        cJSON* item = cJSON_GetArrayItem(params, j);
        
        // Check if this is an entity reference object
        if (cJSON_IsObject(item)) {
            struct EntityReference ref;
            DeserializeEntityReference(item, &ref);
            EncodeEntityReferenceInParams(instance, param_idx, &ref);
            param_idx += 3; // entity_id, generation, component_filter
        } else if (cJSON_IsNumber(item)) {
            instance->params[param_idx++] = (float)item->valuedouble;
        }
    }
    instance->param_count = param_idx;
}
```

## 5. Runtime API

### 5.1 Script Helper Functions

```c
// src/scripts/script_entity_ref.h

#ifndef SCRIPT_ENTITY_REF_H
#define SCRIPT_ENTITY_REF_H

#include "../core/entity_reference.h"
#include "../level/level_data.h"
#include "../core/le_entity.h"
#include "../core/component.h"

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// Script Entity Reference Helpers
// ============================================================================

// Get referenced entity from script instance parameter
struct LEEntity* GetScriptEntityRef(struct LevelData* level,
                                    struct ScriptInstance* instance,
                                    int param_index);

// Get referenced entity with component validation
struct LEEntity* GetScriptEntityRefWithComponent(struct LevelData* level,
                                                 struct ScriptInstance* instance,
                                                 int param_index,
                                                 enum ComponentType required_component);

// Get referenced entity's component
void* GetScriptEntityRefComponent(struct LevelData* level,
                                  struct ScriptInstance* instance,
                                  int param_index,
                                  enum ComponentType component_type);

// Check if referenced entity is valid
int IsScriptEntityRefValid(struct LevelData* level,
                           struct ScriptInstance* instance,
                           int param_index);

// ============================================================================
// Component-Specific Helpers
// ============================================================================

// Get transform from entity reference
struct TransformComponent* GetScriptEntityRefTransform(struct LevelData* level,
                                                       struct ScriptInstance* instance,
                                                       int param_index);

// Get render component from entity reference
struct LERenderComponent* GetScriptEntityRefRender(struct LevelData* level,
                                                   struct ScriptInstance* instance,
                                                   int param_index);

// Get script component from entity reference
struct ScriptComponent* GetScriptEntityRefScript(struct LevelData* level,
                                                 struct ScriptInstance* instance,
                                                 int param_index);

// Get collider component from entity reference
struct ColliderComponent* GetScriptEntityRefCollider(struct LevelData* level,
                                                     struct ScriptInstance* instance,
                                                     int param_index);

// Get camera component from entity reference
struct CameraComponent* GetScriptEntityRefCamera(struct LevelData* level,
                                                 struct ScriptInstance* instance,
                                                 int param_index);

// Get light component from entity reference
struct LightComponent* GetScriptEntityRefLight(struct LevelData* level,
                                               struct ScriptInstance* instance,
                                               int param_index);

#ifdef __cplusplus
}
#endif

#endif // SCRIPT_ENTITY_REF_H
```

## 6. Example Scripts

### 6.1 Follow Target Script

```c
// Example: Script that makes an entity follow another entity

void FollowTargetScript_Update(struct LEEntity* self, struct LevelData* level, float dt) {
    struct LEEntityHandle handle = MakeLEEntityHandle(self->id, self->generation);
    struct ScriptComponent* script = GetLEScript(&level->entity_table, &level->components, handle);
    struct TransformComponent* transform = GetLETransform(&level->entity_table, &level->components, handle);
    
    if (!script || !transform || script->instance_count == 0) return;
    
    // Get target entity from parameter 0 (EntityRef type)
    struct LEEntity* target = GetScriptEntityRef(level, &script->instances[0], 0);
    if (!target) return;
    
    struct LEEntityHandle target_handle = MakeLEEntityHandle(target->id, target->generation);
    struct TransformComponent* target_transform = GetLETransform(&level->entity_table, &level->components, target_handle);
    if (!target_transform) return;
    
    // Get follow parameters
    float follow_speed = script->instances[0].params[3];  // param 0-2 used for ref
    float stop_distance = script->instances[0].params[4];
    
    // Calculate direction to target
    float dx = target_transform->position[0] - transform->position[0];
    float dy = target_transform->position[1] - transform->position[1];
    float dz = target_transform->position[2] - transform->position[2];
    
    float dist = sqrtf(dx * dx + dy * dy + dz * dz);
    
    // Move towards target if beyond stop distance
    if (dist > stop_distance) {
        float t = (follow_speed * dt) / dist;
        if (t > 1.0f) t = 1.0f;
        
        transform->position[0] += dx * t;
        transform->position[1] += dy * t;
        transform->position[2] += dz * t;
    }
}

// Registration:
void RegisterFollowTargetScript(void) {
    struct ScriptInfo info = CreateScriptInfo("FollowTarget", "Follows a target entity");
    AddScriptParamEntityRef(&info, "target", Component_Transform, 0, "Target entity to follow");
    AddScriptParamFloat(&info, "follow_speed", 5.0f, 0.1f, 50.0f, "Movement speed");
    AddScriptParamFloat(&info, "stop_distance", 1.0f, 0.0f, 10.0f, "Distance to stop at");
    info.update = FollowTargetScript_Update;
    RegisterScript(&info);
}
```

### 6.2 Look At Entity Script

```c
// Example: Script that makes an entity look at another entity

void LookAtEntityScript_Update(struct LEEntity* self, struct LevelData* level, float dt) {
    struct LEEntityHandle handle = MakeLEEntityHandle(self->id, self->generation);
    struct ScriptComponent* script = GetLEScript(&level->entity_table, &level->components, handle);
    struct TransformComponent* transform = GetLETransform(&level->entity_table, &level->components, handle);
    
    if (!script || !transform || script->instance_count == 0) return;
    
    // Get target entity from parameter 0
    struct LEEntity* target = GetScriptEntityRef(level, &script->instances[0], 0);
    if (!target) return;
    
    struct LEEntityHandle target_handle = MakeLEEntityHandle(target->id, target->generation);
    struct TransformComponent* target_transform = GetLETransform(&level->entity_table, &level->components, target_handle);
    if (!target_transform) return;
    
    // Calculate direction to target
    float dx = target_transform->position[0] - transform->position[0];
    float dy = target_transform->position[1] - transform->position[1];
    float dz = target_transform->position[2] - transform->position[2];
    
    float dist_xz = sqrtf(dx * dx + dz * dz);
    
    // Calculate yaw and pitch
    float target_yaw = atan2f(dx, dz);
    float target_pitch = -atan2f(dy, dist_xz);
    
    // Get smoothing parameter
    float smooth_speed = script->instances[0].params[3];
    
    // Apply smoothing
    float lerp_factor = smooth_speed * dt;
    if (lerp_factor > 1.0f) lerp_factor = 1.0f;
    
    transform->rotation[1] = transform->rotation[1] * (1.0f - lerp_factor) + target_yaw * lerp_factor;
    transform->rotation[0] = transform->rotation[0] * (1.0f - lerp_factor) + target_pitch * lerp_factor;
}

// Registration:
void RegisterLookAtEntityScript(void) {
    struct ScriptInfo info = CreateScriptInfo("LookAtEntity", "Looks at a target entity");
    AddScriptParamEntityRef(&info, "target", Component_Transform, 0, "Target entity to look at");
    AddScriptParamFloat(&info, "smooth_speed", 5.0f, 0.0f, 20.0f, "Rotation smoothing speed");
    info.update = LookAtEntityScript_Update;
    RegisterScript(&info);
}
```

## 7. Implementation Phases

### Phase 1: Core Data Structures
- [ ] Implement `EntityReference` struct and basic operations
- [ ] Implement reference cache system
- [ ] Implement reference resolution logic
- [ ] Add reference validation

### Phase 2: Script Integration
- [ ] Extend `ScriptParamType` enum with entity reference types
- [ ] Add helper functions for entity reference parameters
- [ ] Implement encoding/decoding of references in params
- [ ] Add script helper API for accessing referenced entities

### Phase 3: Serialization
- [ ] Implement entity reference JSON serialization
- [ ] Integrate with level saver
- [ ] Integrate with level loader
- [ ] Handle backward compatibility

### Phase 4: Editor UI
- [ ] Implement entity picker widget
- [ ] Integrate entity reference field rendering in property panel
- [ ] Add component filtering to picker
- [ ] Add search/filter functionality
- [ ] Add visual feedback for reference validity

### Phase 5: Runtime Integration
- [ ] Initialize reference system on startup
- [ ] Update cache frame counter
- [ ] Invalidate cache on entity changes
- [ ] Add error handling for broken references

### Phase 6: Examples and Documentation
- [ ] Create example scripts using entity references
- [ ] Write API documentation
- [ ] Write user guide for using entity references
- [ ] Add troubleshooting guide

## 8. Error Handling and Validation

### 8.1 Reference Validation Flow

```
┌─────────────────────────────────────────────────────────────┐
│                    Reference Validation                      │
├─────────────────────────────────────────────────────────────┤
│                                                              │
│  1. Check if entity_id == 0                                 │
│     └─> Return RefStatus_Invalid                            │
│                                                              │
│  2. Look up entity in entity table                          │
│     └─> If not found: Return RefStatus_EntityNotFound       │
│                                                              │
│  3. Check generation counter                                │
│     └─> If mismatch: Return RefStatus_GenerationMismatch    │
│                                                              │
│  4. Check component filter (if set)                         │
│     └─> If missing: Return RefStatus_ComponentMissing       │
│                                                              │
│  5. Return RefStatus_Valid                                  │
│                                                              │
└─────────────────────────────────────────────────────────────┘
```

### 8.2 Error Handling Strategies

1. **Editor Time:**
   - Display warning icon for invalid references
   - Show tooltip with error details
   - Provide "Clear Reference" button
   - Highlight broken references in red

2. **Runtime:**
   - Return NULL for invalid references
   - Log warnings for broken references
   - Gracefully handle missing entities
   - Provide fallback behavior in scripts

3. **Serialization:**
   - Always serialize reference data (even if invalid)
   - Validate on load and log warnings
   - Provide migration path for old levels

## 9. Performance Considerations

### 9.1 Reference Caching

- Cache resolved references per frame
- Invalidate cache when entities are added/removed
- Use frame counter for cache expiration
- Limit cache size to MAX_REFERENCES

### 9.2 Entity Query Optimization

- Pre-compute entity lists by component type
- Update lists incrementally when components change
- Use bitmask for component filtering
- Cache query results for picker UI

## 10. Future Enhancements

### 10.1 Planned Features

1. **Reference Groups:** Allow selecting multiple entities
2. **Reference Tags:** Filter entities by tag in addition to component
3. **Reference Paths:** Support hierarchical entity references
4. **Reference Events:** Notify scripts when referenced entity changes
5. **Reference Visualization:** Draw lines between referenced entities in editor

### 10.2 Advanced Features

1. **Weak References:** References that don't prevent entity deletion
2. **Reference Prefabs:** Support references to prefab instances
3. **Reference Aliases:** Named references that can be shared
4. **Reference Validation Mode:** Editor mode to validate all references
5. **Reference Search:** Find all entities referencing a specific entity

## 11. Testing Strategy

### 11.1 Unit Tests

- Reference creation and validation
- Reference encoding/decoding
- Reference cache operations
- Entity query functions

### 11.2 Integration Tests

- Script parameter integration
- Serialization/deserialization
- Editor UI interaction
- Runtime reference resolution

### 11.3 Manual Testing

- Create example levels with entity references
- Test reference persistence across save/load
- Test reference behavior when entities are deleted
- Test editor picker with various component filters

## 12. Migration Path

### 12.1 Backward Compatibility

- Old levels without entity references load normally
- Entity reference parameters default to "None"
- Scripts without entity references continue to work

### 12.2 Version Handling

- Add level version field to reference system
- Provide migration functions for old formats
- Log warnings for deprecated features
