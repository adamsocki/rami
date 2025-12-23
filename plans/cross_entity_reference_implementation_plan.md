# Cross-Entity Reference System - Implementation Plan

## Overview

This document provides a detailed, step-by-step implementation plan for the cross-entity reference system, broken down into manageable phases. Each phase includes specific tasks, file changes, testing steps, and validation criteria.

## Timeline Overview

```
Phase 1: Fix Core Entity System (O(1) Lookup)
   └─> Prerequisite for all other phases
   └─> Estimated: 1-2 days

Phase 2: Basic Entity Reference System
   └─> Core data structures and resolution
   └─> Estimated: 2-3 days

Phase 3: Script Integration
   └─> Parameter types and helper functions
   └─> Estimated: 2-3 days

Phase 4: Serialization
   └─> Save/load with handle remapping
   └─> Estimated: 1-2 days

Phase 5: Editor UI
   └─> Entity picker widget and property panel
   └─> Estimated: 2-3 days

Phase 6: Example Scripts & Testing
   └─> Complete example scripts and validation
   └─> Estimated: 1-2 days

Total Estimated Time: 9-15 days
```

---

## Phase 1: Fix Core Entity System (O(1) Lookup)

**Goal:** Change LEEntityHandle from ID-based to index-based for O(1) entity access.

**Why First:** This is a prerequisite for all other work. The reference system depends on fast entity lookup.

### Task 1.1: Update LEEntityHandle Structure

**File:** `src/core/le_entity.h`

**Changes:**
```c
// BEFORE:
struct LEEntityHandle {
    int32_t id;
    int32_t generation;
};

// AFTER:
struct LEEntityHandle {
    int32_t index;      // Direct index into entities array [0, MAX_LE_ENTITIES)
    int32_t generation; // Generation counter for validation
};
```

**Action Items:**
- [ ] Update struct definition in `le_entity.h`
- [ ] Update comments to explain index-based approach
- [ ] Add assertion that index is in valid range

---

### Task 1.2: Update LEEntity Structure

**File:** `src/core/le_entity.h`

**Changes:**
```c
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
    int index;                             // NEW: Index in array (for quick validation)
};
```

**Action Items:**
- [ ] Add `int index;` field to LEEntity
- [ ] Initialize index in `CreateLEEntity`
- [ ] Update index when entities are moved (if using compaction)

---

### Task 1.3: Rewrite GetLEEntity to Use Direct Indexing

**File:** `src/core/le_entity.cpp`

**Changes:**
```c
// BEFORE (O(n) linear search):
struct LEEntity* GetLEEntity(struct LEEntityTable* table, struct LEEntityHandle handle) {
    if (!table || handle.id == 0) return NULL;
    for (int i = 0; i < MAX_LE_ENTITIES; i++) {
        if (table->entities[i].id == handle.id &&
            table->entities[i].generation == handle.generation) {
            return &table->entities[i];
        }
    }
    return NULL;
}

// AFTER (O(1) direct indexing):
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

    return entity;
}
```

**Action Items:**
- [ ] Replace implementation of `GetLEEntity`
- [ ] Add bounds checking for index
- [ ] Add generation validation
- [ ] Add null check for empty slots (id == 0)

---

### Task 1.4: Update MakeLEEntityHandle

**File:** `src/core/le_entity.cpp`

**Changes:**
```c
// BEFORE:
struct LEEntityHandle MakeLEEntityHandle(int32_t id, int32_t generation) {
    struct LEEntityHandle handle;
    handle.id = id;
    handle.generation = generation;
    return handle;
}

// AFTER:
struct LEEntityHandle MakeLEEntityHandle(int32_t index, int32_t generation) {
    struct LEEntityHandle handle;
    handle.index = index;
    handle.generation = generation;
    return handle;
}
```

**Action Items:**
- [ ] Update function signature to take `index` instead of `id`
- [ ] Update all callers to pass index instead of id
- [ ] Add debug assertions for valid index range

---

### Task 1.5: Update CreateLEEntity

**File:** `src/core/le_entity.cpp`

**Changes:**
```c
struct LEEntityHandle CreateLEEntity(struct LEEntityTable* table, const char* name) {
    // ... find free slot at index i ...

    struct LEEntity* entity = &table->entities[i];
    entity->id = table->next_entity_id++;
    entity->generation = entity->generation;  // Preserve generation from previous use
    entity->index = i;  // NEW: Store index in entity
    // ... rest of initialization ...

    return MakeLEEntityHandle(i, entity->generation);  // Use index, not id
}
```

**Action Items:**
- [ ] Set `entity->index = i` when creating entity
- [ ] Return handle using index instead of id
- [ ] Verify generation is preserved correctly

---

### Task 1.6: Add FindLEEntityByID Helper

**File:** `src/core/le_entity.cpp`

**Purpose:** Needed for serialization - look up entity by ID to get current handle.

**Changes:**
```c
struct LEEntityHandle FindLEEntityByID(struct LEEntityTable* table, int entity_id) {
    struct LEEntityHandle invalid;
    invalid.index = -1;
    invalid.generation = 0;

    if (!table || entity_id == 0) {
        return invalid;
    }

    for (int i = 0; i < MAX_LE_ENTITIES; i++) {
        struct LEEntity* entity = &table->entities[i];
        if (entity->id == entity_id) {
            return MakeLEEntityHandle(i, entity->generation);
        }
    }

    return invalid;  // Not found
}
```

**Action Items:**
- [ ] Implement `FindLEEntityByID` function
- [ ] Add to `le_entity.h` header
- [ ] Add comment explaining this is O(n) and only for serialization

---

### Task 1.7: Update All Handle Creation Sites

**Files to Update:**
- `src/core/le_entity.cpp`
- `src/systems/camera_system.cpp`
- `src/systems/script_system.cpp`
- `src/systems/physics_system.cpp`
- `src/editor/editor_state.cpp`
- `src/level/level_loader.cpp`
- Any other files that create handles

**Search Pattern:**
```bash
grep -r "MakeLEEntityHandle" src/
```

**Action Items:**
- [ ] Find all calls to `MakeLEEntityHandle`
- [ ] Change from `MakeLEEntityHandle(entity->id, ...)` to `MakeLEEntityHandle(entity->index, ...)`
- [ ] Or use `MakeLEEntityHandle(i, entity->generation)` where `i` is the array index

---

### Task 1.8: Update Serialization (Level Loader)

**File:** `src/level/level_loader.cpp`

**Changes:**
```c
// When loading entities, we need to:
// 1. Create entity and get its index
// 2. Store mapping from saved ID to current index
// 3. After all entities loaded, resolve references using ID->index mapping

// Example in ParseEntity:
struct LEEntity* ParseEntity(cJSON* entity_json, struct LevelData* level, int index) {
    // ... parse entity data ...

    // Store index in entity
    entity->index = index;

    // Create handle using index
    struct LEEntityHandle handle = MakeLEEntityHandle(index, entity->generation);

    // ... continue parsing ...
}
```

**Action Items:**
- [ ] Update entity loading to use index-based handles
- [ ] Ensure entity->index is set during load
- [ ] Update component loading to use correct handles

---

### Task 1.9: Testing Phase 1

**Test Cases:**

1. **Unit Tests:**
   - [ ] Create entity, verify handle has correct index
   - [ ] GetLEEntity with valid handle returns entity
   - [ ] GetLEEntity with out-of-bounds index returns NULL
   - [ ] GetLEEntity with wrong generation returns NULL
   - [ ] GetLEEntity with deleted entity (id == 0) returns NULL

2. **Integration Tests:**
   - [ ] Create 100 entities, verify all lookups are O(1)
   - [ ] Delete entity, verify handle becomes invalid
   - [ ] Create entity in recycled slot, verify new generation

3. **Performance Benchmarks:**
   - [ ] Measure GetLEEntity time with 1000 entities
   - [ ] Compare old (O(n)) vs new (O(1)) implementation
   - [ ] Verify >100x speedup

**Validation:**
```c
// Add to test file:
void TestEntityHandlePerformance() {
    struct LevelData level = {0};
    InitLEEntityTable(&level.entity_table);

    // Create 1000 entities
    struct LEEntityHandle handles[1000];
    for (int i = 0; i < 1000; i++) {
        char name[64];
        sprintf(name, "Entity_%d", i);
        handles[i] = CreateLEEntity(&level.entity_table, name);
    }

    // Benchmark lookups
    clock_t start = clock();
    for (int repeat = 0; repeat < 10000; repeat++) {
        for (int i = 0; i < 1000; i++) {
            struct LEEntity* entity = GetLEEntity(&level.entity_table, handles[i]);
            assert(entity != NULL);
        }
    }
    clock_t end = clock();

    double elapsed = (double)(end - start) / CLOCKS_PER_SEC;
    printf("10M lookups in %.3f seconds (%.0f ns per lookup)\n",
           elapsed, (elapsed / 10000000.0) * 1e9);

    // Should be < 50ns per lookup with O(1) indexing
    assert(elapsed < 1.0);
}
```

**Action Items:**
- [ ] Run all entity tests
- [ ] Build and run level editor
- [ ] Load existing levels and verify they work
- [ ] Create and delete entities in editor
- [ ] Check for crashes or assertion failures

---

### Phase 1 Completion Checklist

- [ ] All handle structures updated to use index
- [ ] GetLEEntity rewritten for O(1) lookup
- [ ] All handle creation sites updated
- [ ] FindLEEntityByID helper added
- [ ] Serialization updated for index-based handles
- [ ] All tests passing
- [ ] Performance benchmarks show >100x improvement
- [ ] Level editor loads and runs without crashes
- [ ] Existing levels can be loaded

**Estimated Time:** 1-2 days

**Blocker for:** All subsequent phases

---

## Phase 2: Basic Entity Reference System

**Goal:** Implement core EntityReference data structure and resolution functions.

### Task 2.1: Create entity_reference.h Header

**File:** `src/core/entity_reference.h` (NEW)

**Action Items:**
- [ ] Create file with header guards
- [ ] Add includes for `le_entity.h` and `component.h`
- [ ] Define `EntityReference` struct
- [ ] Define `ReferenceStatus` enum
- [ ] Declare all function prototypes from revised design
- [ ] Add detailed comments

**Reference:** See revised design document section "Entity Reference System"

---

### Task 2.2: Create entity_reference.cpp Implementation

**File:** `src/core/entity_reference.cpp` (NEW)

**Functions to Implement:**

1. **CreateEntityReference**
   ```c
   struct EntityReference CreateEntityReference(struct LEEntityHandle handle,
                                                enum ComponentType component_filter);
   ```
   - [ ] Initialize handle
   - [ ] Set component filter
   - [ ] Return reference

2. **CreateEntityReferenceNone**
   ```c
   struct EntityReference CreateEntityReferenceNone(void);
   ```
   - [ ] Set handle.index = -1 (invalid)
   - [ ] Set generation = 0
   - [ ] Set component_filter = Component_None

3. **IsEntityReferenceSet**
   ```c
   int IsEntityReferenceSet(const struct EntityReference* ref);
   ```
   - [ ] Check if ref->handle.index >= 0

4. **ClearEntityReference**
   ```c
   void ClearEntityReference(struct EntityReference* ref);
   ```
   - [ ] Set handle.index = -1
   - [ ] Clear other fields

---

### Task 2.3: Implement ResolveEntityReference

**File:** `src/core/entity_reference.cpp`

**Function:**
```c
struct LEEntity* ResolveEntityReference(struct LevelData* level,
                                        const struct EntityReference* ref);
```

**Implementation Steps:**
- [ ] Check if reference is set (index >= 0)
- [ ] Call GetLEEntity with handle (O(1) lookup!)
- [ ] If entity found, validate component filter
- [ ] Return entity or NULL

**Action Items:**
- [ ] Implement function
- [ ] Add null pointer checks
- [ ] Add component validation
- [ ] Add debug logging for failures

---

### Task 2.4: Implement GetReferenceStatus

**File:** `src/core/entity_reference.cpp`

**Function:**
```c
enum ReferenceStatus GetReferenceStatus(struct LevelData* level,
                                        const struct EntityReference* ref);
```

**Implementation Steps:**
- [ ] Check if reference set → RefStatus_None
- [ ] Check bounds → RefStatus_InvalidHandle
- [ ] Try GetLEEntity → RefStatus_EntityDeleted if NULL
- [ ] Check component → RefStatus_ComponentMissing if missing
- [ ] Return RefStatus_Valid

**Action Items:**
- [ ] Implement full validation logic
- [ ] Add detailed status checking
- [ ] Test all status codes

---

### Task 2.5: Implement Entity Query Functions

**File:** `src/core/entity_reference.cpp`

**Functions:**

1. **QueryEntitiesWithComponent**
   ```c
   void QueryEntitiesWithComponent(struct LevelData* level,
                                   enum ComponentType component_type,
                                   EntityQueryCallback callback,
                                   void* user_data);
   ```
   - [ ] Iterate all entities in table
   - [ ] Skip empty slots (id == 0)
   - [ ] Check component filter
   - [ ] Call callback for matches

2. **GetEntityCountWithComponent**
   - [ ] Same logic but count instead of callback

---

### Task 2.6: Testing Phase 2

**Test Cases:**

1. **Reference Creation:**
   - [ ] Create valid reference
   - [ ] Create none reference
   - [ ] Verify IsEntityReferenceSet works

2. **Reference Resolution:**
   - [ ] Resolve valid reference → returns entity
   - [ ] Resolve none reference → returns NULL
   - [ ] Resolve deleted entity → returns NULL
   - [ ] Resolve entity without required component → returns NULL

3. **Status Checking:**
   - [ ] Valid reference → RefStatus_Valid
   - [ ] None reference → RefStatus_None
   - [ ] Deleted entity → RefStatus_EntityDeleted
   - [ ] Missing component → RefStatus_ComponentMissing

4. **Entity Query:**
   - [ ] Query all entities → returns all
   - [ ] Query with component filter → returns only matching
   - [ ] Count matches query results

**Validation Code:**
```c
void TestEntityReferences() {
    struct LevelData level = {0};
    InitLEEntityTable(&level.entity_table);

    // Create test entities
    struct LEEntityHandle entity1 = CreateLEEntity(&level.entity_table, "Entity1");
    struct LEEntityHandle entity2 = CreateLEEntity(&level.entity_table, "Entity2");

    // Add component to entity1
    AddLEComponent(&level.entity_table, &level.components, entity1, Component_Transform);

    // Test 1: Create valid reference
    struct EntityReference ref1 = CreateEntityReference(entity1, Component_Transform);
    assert(IsEntityReferenceSet(&ref1));
    assert(GetReferenceStatus(&level, &ref1) == RefStatus_Valid);

    // Test 2: Resolve reference
    struct LEEntity* resolved = ResolveEntityReference(&level, &ref1);
    assert(resolved != NULL);
    assert(resolved->id == GetLEEntity(&level.entity_table, entity1)->id);

    // Test 3: Component filter validation
    struct EntityReference ref2 = CreateEntityReference(entity2, Component_Transform);
    assert(GetReferenceStatus(&level, &ref2) == RefStatus_ComponentMissing);
    assert(ResolveEntityReference(&level, &ref2) == NULL);

    // Test 4: Delete entity
    DestroyLEEntity(&level.entity_table, entity1);
    assert(GetReferenceStatus(&level, &ref1) == RefStatus_EntityDeleted);
    assert(ResolveEntityReference(&level, &ref1) == NULL);

    printf("All entity reference tests passed!\n");
}
```

---

### Phase 2 Completion Checklist

- [ ] entity_reference.h created with all declarations
- [ ] entity_reference.cpp implemented
- [ ] All reference creation functions work
- [ ] ResolveEntityReference works correctly
- [ ] GetReferenceStatus returns correct statuses
- [ ] Entity query functions work
- [ ] All unit tests passing
- [ ] No memory leaks
- [ ] Code compiles with no warnings

**Estimated Time:** 2-3 days

**Dependencies:** Phase 1 complete

---

## Phase 3: Script Integration

**Goal:** Add entity reference parameter types to script system.

### Task 3.1: Extend ScriptParamType Enum

**File:** `src/scripts/script_registry.h`

**Changes:**
```c
enum ScriptParamType {
    ParamType_Float,
    ParamType_Int,
    ParamType_Bool,
    ParamType_Vec3,
    ParamType_String,

    // NEW: Entity reference types
    ParamType_EntityRef,           // Any entity
    ParamType_EntityRefTransform,  // Entity with Transform
    ParamType_EntityRefRender,     // Entity with Render component
    ParamType_EntityRefScript,     // Entity with Script component
    ParamType_EntityRefCollider,   // Entity with Collider component
    ParamType_EntityRefCamera,     // Entity with Camera component
};
```

**Action Items:**
- [ ] Add new enum values
- [ ] Update any switch statements that handle param types
- [ ] Add comments explaining each type

---

### Task 3.2: Extend ScriptParamDef Structure

**File:** `src/scripts/script_registry.h`

**Changes:**
```c
struct ScriptParamDef {
    char name[PARAM_NAME_LEN];
    enum ScriptParamType type;
    float default_value;
    float min_value;
    float max_value;
    char description[64];

    // NEW: Entity reference fields
    enum ComponentType component_filter;  // Required component for ref types
    int allow_none;                       // Allow "None" selection
};
```

**Action Items:**
- [ ] Add new fields to struct
- [ ] Initialize to 0 in CreateScriptInfo
- [ ] Update all existing param definitions

---

### Task 3.3: Implement AddScriptParamEntityRef

**File:** `src/scripts/script_registry.cpp`

**Function:**
```c
void AddScriptParamEntityRef(struct ScriptInfo* info, const char* name,
                             enum ComponentType component_filter,
                             int allow_none, const char* desc) {
    if (!info || info->param_count >= MAX_SCRIPT_PARAMS) return;

    struct ScriptParamDef* param = &info->params[info->param_count];
    strncpy(param->name, name, PARAM_NAME_LEN - 1);

    // Determine param type based on component filter
    switch (component_filter) {
        case Component_Transform:  param->type = ParamType_EntityRefTransform; break;
        case Component_Render:     param->type = ParamType_EntityRefRender; break;
        case Component_Script:     param->type = ParamType_EntityRefScript; break;
        case Component_Collider:   param->type = ParamType_EntityRefCollider; break;
        case Component_Camera:     param->type = ParamType_EntityRefCamera; break;
        default:                   param->type = ParamType_EntityRef; break;
    }

    param->component_filter = component_filter;
    param->allow_none = allow_none;
    strncpy(param->description, desc, sizeof(param->description) - 1);

    info->param_count++;
}
```

**Action Items:**
- [ ] Implement function
- [ ] Add to script_registry.h
- [ ] Handle all component types

---

### Task 3.4: Implement Entity Reference Encoding/Decoding

**File:** `src/scripts/script_registry.cpp`

**Functions:**

1. **EncodeEntityReferenceInParams**
   ```c
   void EncodeEntityReferenceInParams(struct ScriptInstance* instance, int param_index,
                                     const struct EntityReference* ref) {
       if (!instance || !ref || param_index >= 14) return;  // Need 2 slots

       instance->params[param_index] = (float)ref->handle.index;
       instance->params[param_index + 1] = (float)ref->handle.generation;
   }
   ```
   - [ ] Implement encoding
   - [ ] Check bounds (need 2 param slots)
   - [ ] Cast to float for storage

2. **DecodeEntityReferenceFromParams**
   ```c
   struct EntityReference DecodeEntityReferenceFromParams(
           const struct ScriptInstance* instance,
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
   - [ ] Implement decoding
   - [ ] Cast from float back to int
   - [ ] Set component filter

---

### Task 3.5: Create script_entity_ref.h/cpp

**File:** `src/scripts/script_entity_ref.h` (NEW)

**File:** `src/scripts/script_entity_ref.cpp` (NEW)

**Functions to Implement:**

1. **GetScriptEntityRef**
   ```c
   struct LEEntity* GetScriptEntityRef(struct LevelData* level,
                                       struct ScriptInstance* instance,
                                       int param_index,
                                       enum ComponentType component_filter);
   ```
   - [ ] Decode reference from params
   - [ ] Resolve reference
   - [ ] Return entity or NULL

2. **Component-specific helpers:**
   - [ ] GetScriptEntityRefTransform
   - [ ] GetScriptEntityRefRender
   - [ ] GetScriptEntityRefScript
   - [ ] GetScriptEntityRefCollider
   - [ ] GetScriptEntityRefCamera

**Implementation Pattern:**
```c
struct TransformComponent* GetScriptEntityRefTransform(struct LevelData* level,
                                                       struct ScriptInstance* instance,
                                                       int param_index) {
    struct EntityReference ref = DecodeEntityReferenceFromParams(instance, param_index,
                                                                 Component_Transform);
    struct LEEntity* entity = ResolveEntityReference(level, &ref);
    if (!entity) return NULL;

    struct LEEntityHandle handle = MakeLEEntityHandle(entity->index, entity->generation);
    return GetLETransform(&level->entity_table, &level->components, handle);
}
```

---

### Task 3.6: Update Script Instance Creation

**File:** `src/systems/script_system.cpp`

**Changes:** When initializing script instances, entity reference params should default to "none":

```c
void InitializeScriptInstance(struct ScriptInstance* instance, struct ScriptInfo* info) {
    instance->param_count = 0;

    for (int i = 0; i < info->param_count; i++) {
        struct ScriptParamDef* param_def = &info->params[i];

        if (param_def->type >= ParamType_EntityRef) {
            // Entity reference type - encode "none" reference
            struct EntityReference none_ref = CreateEntityReferenceNone();
            EncodeEntityReferenceInParams(instance, instance->param_count, &none_ref);
            instance->param_count += 2;  // Uses 2 param slots
        } else {
            // Regular parameter
            instance->params[instance->param_count++] = param_def->default_value;
        }
    }
}
```

**Action Items:**
- [ ] Update script instance initialization
- [ ] Handle entity ref params (2 slots each)
- [ ] Initialize to "none" reference

---

### Task 3.7: Testing Phase 3

**Test Cases:**

1. **Parameter Type Registration:**
   - [ ] Register script with entity ref param
   - [ ] Verify param type is correct
   - [ ] Verify component filter is stored

2. **Encoding/Decoding:**
   - [ ] Encode valid reference → decode returns same reference
   - [ ] Encode none reference → decode returns none
   - [ ] Verify handle preserved correctly

3. **Script Helpers:**
   - [ ] GetScriptEntityRef returns correct entity
   - [ ] GetScriptEntityRefTransform returns transform
   - [ ] Helpers return NULL for invalid references

**Validation Code:**
```c
void TestScriptEntityReferences() {
    struct LevelData level = {0};
    InitLEEntityTable(&level.entity_table);

    // Create test entity with transform
    struct LEEntityHandle entity = CreateLEEntity(&level.entity_table, "Target");
    AddLEComponent(&level.entity_table, &level.components, entity, Component_Transform);

    struct TransformComponent* transform = GetLETransform(&level.entity_table,
                                                          &level.components, entity);
    transform->position[0] = 10.0f;

    // Create script instance
    struct ScriptInstance instance = {0};

    // Encode reference
    struct EntityReference ref = CreateEntityReference(entity, Component_Transform);
    EncodeEntityReferenceInParams(&instance, 0, &ref);

    // Decode and resolve
    struct TransformComponent* resolved = GetScriptEntityRefTransform(&level, &instance, 0);
    assert(resolved != NULL);
    assert(resolved->position[0] == 10.0f);

    printf("Script entity reference tests passed!\n");
}
```

---

### Phase 3 Completion Checklist

- [ ] ScriptParamType enum extended
- [ ] ScriptParamDef structure updated
- [ ] AddScriptParamEntityRef implemented
- [ ] Encoding/decoding functions implemented
- [ ] script_entity_ref.h/cpp created
- [ ] All helper functions implemented
- [ ] Script instance initialization updated
- [ ] All tests passing
- [ ] Example script compiles and runs

**Estimated Time:** 2-3 days

**Dependencies:** Phase 2 complete

---

## Phase 4: Serialization

**Goal:** Implement save/load for entity references with handle remapping.

### Task 4.1: Create entity_reference_serializer.h/cpp

**File:** `src/level/entity_reference_serializer.h` (NEW)

**File:** `src/level/entity_reference_serializer.cpp` (NEW)

**Functions to Implement:**

1. **SerializeEntityReference**
2. **DeserializeEntityReference**

See revised design for implementation details.

---

### Task 4.2: Implement SerializeEntityReference

**File:** `src/level/entity_reference_serializer.cpp`

**Function:**
```c
cJSON* SerializeEntityReference(const struct EntityReference* ref,
                                struct LevelData* level);
```

**Implementation:**
```c
cJSON* SerializeEntityReference(const struct EntityReference* ref,
                                struct LevelData* level) {
    cJSON* obj = cJSON_CreateObject();

    // Get entity to store its ID (for remapping on load)
    struct LEEntity* entity = ResolveEntityReference(level, ref);

    if (entity) {
        cJSON_AddNumberToObject(obj, "entity_id", entity->id);
        cJSON_AddNumberToObject(obj, "handle_index", ref->handle.index);
        cJSON_AddNumberToObject(obj, "handle_generation", ref->handle.generation);
    } else {
        // Invalid/none reference
        cJSON_AddNumberToObject(obj, "entity_id", 0);
        cJSON_AddNumberToObject(obj, "handle_index", -1);
        cJSON_AddNumberToObject(obj, "handle_generation", 0);
    }

    cJSON_AddNumberToObject(obj, "component_filter", ref->component_filter);

    return obj;
}
```

**Action Items:**
- [ ] Implement serialization
- [ ] Store entity ID for remapping
- [ ] Store handle for validation
- [ ] Handle invalid references

---

### Task 4.3: Implement DeserializeEntityReference

**File:** `src/level/entity_reference_serializer.cpp`

**Function:**
```c
struct EntityReference DeserializeEntityReference(cJSON* json,
                                                  struct LevelData* level);
```

**Implementation:**
```c
struct EntityReference DeserializeEntityReference(cJSON* json,
                                                  struct LevelData* level) {
    struct EntityReference ref = CreateEntityReferenceNone();

    if (!json || !level) return ref;

    cJSON* entity_id_obj = cJSON_GetObjectItem(json, "entity_id");
    cJSON* comp_filter_obj = cJSON_GetObjectItem(json, "component_filter");

    if (!entity_id_obj) return ref;

    int entity_id = entity_id_obj->valueint;
    if (entity_id == 0) return ref;  // No reference

    // Find entity by ID and get current handle (handles index remapping)
    struct LEEntityHandle handle = FindLEEntityByID(&level->entity_table, entity_id);
    if (handle.index < 0) {
        LOG_SYSTEM("Entity reference to ID %d could not be resolved during load", entity_id);
        return ref;
    }

    ref.handle = handle;
    ref.component_filter = comp_filter_obj ? comp_filter_obj->valueint : Component_None;

    return ref;
}
```

**Action Items:**
- [ ] Implement deserialization
- [ ] Use FindLEEntityByID for handle remapping
- [ ] Log warnings for unresolved references
- [ ] Handle missing fields gracefully

---

### Task 4.4: Integrate with Level Saver

**File:** `src/level/level_saver.cpp`

**Changes in SerializeScript:**

```c
// When serializing script parameters, check if param is entity reference:
if (instance->param_count > 0) {
    cJSON* params = cJSON_CreateArray();

    struct ScriptInfo* info = FindScript(instance->script_name);
    int param_idx = 0;

    for (int j = 0; j < info->param_count; j++) {
        enum ScriptParamType param_type = info->params[j].type;

        if (param_type >= ParamType_EntityRef) {
            // Entity reference parameter - serialize as object
            struct EntityReference ref = DecodeEntityReferenceFromParams(
                instance, param_idx, info->params[j].component_filter);
            cJSON* ref_obj = SerializeEntityReference(&ref, level);
            cJSON_AddItemToArray(params, ref_obj);
            param_idx += 2;  // Skip 2 param slots
        } else {
            // Regular parameter
            cJSON_AddItemToArray(params, cJSON_CreateNumber(instance->params[param_idx]));
            param_idx++;
        }
    }

    cJSON_AddItemToObject(script_obj, "params", params);
}
```

**Action Items:**
- [ ] Update SerializeScript function
- [ ] Check param type before serializing
- [ ] Use SerializeEntityReference for ref types
- [ ] Increment param index correctly (2 slots for refs)

---

### Task 4.5: Integrate with Level Loader

**File:** `src/level/level_loader.cpp`

**Changes in ParseScriptComponent:**

```c
// When loading script parameters:
if (params && cJSON_IsArray(params)) {
    struct ScriptInfo* info = FindScript(instance->script_name);
    int param_idx = 0;

    for (int j = 0; j < info->param_count && param_idx < 16; j++) {
        cJSON* item = cJSON_GetArrayItem(params, j);
        enum ScriptParamType param_type = info->params[j].type;

        if (param_type >= ParamType_EntityRef) {
            // Entity reference parameter - deserialize from object
            struct EntityReference ref = DeserializeEntityReference(item, level);
            EncodeEntityReferenceInParams(instance, param_idx, &ref);
            param_idx += 2;  // Uses 2 param slots
        } else if (cJSON_IsNumber(item)) {
            // Regular parameter
            instance->params[param_idx++] = (float)item->valuedouble;
        }
    }

    instance->param_count = param_idx;
}
```

**Action Items:**
- [ ] Update ParseScriptComponent function
- [ ] Check param type before deserializing
- [ ] Use DeserializeEntityReference for ref types
- [ ] Handle index remapping automatically

---

### Task 4.6: Testing Phase 4

**Test Cases:**

1. **Serialization Round-Trip:**
   - [ ] Save level with entity references
   - [ ] Load level
   - [ ] Verify references resolve to correct entities

2. **Handle Remapping:**
   - [ ] Create entities in different order
   - [ ] Save and load
   - [ ] Verify handles remapped correctly via entity ID

3. **Invalid References:**
   - [ ] Save level with broken reference
   - [ ] Load level
   - [ ] Verify reference stays invalid (doesn't crash)

4. **Backward Compatibility:**
   - [ ] Load old level without entity refs
   - [ ] Verify it works normally

**Validation:**
```bash
# Manual test:
# 1. Create level with FollowTarget script
# 2. Set target entity reference
# 3. Save level
# 4. Close editor
# 5. Reload level
# 6. Verify target reference is still set correctly
```

---

### Phase 4 Completion Checklist

- [ ] entity_reference_serializer.h/cpp created
- [ ] SerializeEntityReference implemented
- [ ] DeserializeEntityReference implemented
- [ ] Level saver updated
- [ ] Level loader updated
- [ ] Round-trip tests passing
- [ ] Handle remapping works correctly
- [ ] Invalid references handled gracefully
- [ ] Backward compatibility maintained

**Estimated Time:** 1-2 days

**Dependencies:** Phase 3 complete

---

## Phase 5: Editor UI

**Goal:** Implement entity picker widget and property panel integration.

### Task 5.1: Create entity_picker.h/cpp

**File:** `src/editor/entity_picker.h` (NEW)

**File:** `src/editor/entity_picker.cpp` (NEW)

See revised design for complete implementation.

---

### Task 5.2: Implement RenderEntityReferenceField

**File:** `src/editor/entity_picker.cpp`

**Function:** Render entity reference in property inspector

**UI Layout:**
```
┌───────────────────────────────────────────┐
│ Target: [Entity Name            ] [X]      │ <- Button + Clear
│         └─> Click to open picker           │
│         └─> Green = valid, Red = invalid   │
└───────────────────────────────────────────┘
```

**Action Items:**
- [ ] Implement button rendering
- [ ] Color-code by reference status
- [ ] Add tooltip with status
- [ ] Add clear button
- [ ] Open picker on button click

---

### Task 5.3: Implement Entity Picker Popup

**File:** `src/editor/entity_picker.cpp`

**Function:** RenderEntityPickerPopup

**UI Layout:**
```
┌────────────────────────────────────────────┐
│ Select Entity - Target                      │
│ ┌──────────────────────────────────────┐   │
│ │ Search: [________]                   │   │
│ └──────────────────────────────────────┘   │
│ ──────────────────────────────────────────│
│ [ ] None                                   │
│ ──────────────────────────────────────────│
│ ┌──────────────────────────────────────┐   │
│ │ [ ] Player (ID: 1)                   │   │ <- Scrollable
│ │ [ ] Enemy_1 (ID: 2)                  │   │    list
│ │ [✓] Target_Point (ID: 3)             │   │
│ │ ...                                  │   │
│ └──────────────────────────────────────┘   │
│                                            │
│                          [Cancel]          │
└────────────────────────────────────────────┘
```

**Action Items:**
- [ ] Implement modal popup
- [ ] Add search input
- [ ] Add "None" option (if allowed)
- [ ] List all matching entities
- [ ] Filter by component type
- [ ] Filter by search text
- [ ] Highlight selected entity
- [ ] Close on selection or cancel

---

### Task 5.4: Integrate with Property Inspector

**File:** `src/editor/editor_ui.cpp`

**Changes in RenderPropertiesPanel:**

```c
// When rendering script parameters:
for (int i = 0; i < script_info->param_count; i++) {
    struct ScriptParamDef* param = &script_info->params[i];

    if (param->type >= ParamType_EntityRef) {
        // Entity reference parameter
        struct EntityReference ref = DecodeEntityReferenceFromParams(
            instance, param_index, param->component_filter);

        if (RenderEntityReferenceField(level, param->name, &ref,
                                       param->component_filter,
                                       param->allow_none)) {
            // Reference was modified - re-encode
            EncodeEntityReferenceInParams(instance, param_index, &ref);
        }

        param_index += 2;  // Skip 2 param slots
    } else {
        // Regular parameter rendering...
        param_index++;
    }
}
```

**Action Items:**
- [ ] Update RenderPropertiesPanel
- [ ] Call RenderEntityReferenceField for ref params
- [ ] Re-encode when modified
- [ ] Handle param index correctly

---

### Task 5.5: Add RenderEntityPickerPopup to Main UI Loop

**File:** `src/editor/editor_ui.cpp` or `src/cartridges/level_editor_cartridge.cpp`

**Changes:**
```c
void RenderLevelEditorUI(struct LevelData* level, struct EditorState* editor) {
    // ... existing UI rendering ...

    RenderPropertiesPanel(level, editor);

    // NEW: Render entity picker popup (if open)
    RenderEntityPickerPopup(level);

    // ... rest of UI ...
}
```

**Action Items:**
- [ ] Call RenderEntityPickerPopup in UI loop
- [ ] Ensure it's called after other panels
- [ ] Test popup interaction

---

### Task 5.6: Implement GetComponentTypeName Utility

**File:** `src/editor/entity_picker.cpp`

**Function:**
```c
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

**Action Items:**
- [ ] Implement function
- [ ] Add all component types
- [ ] Use in tooltips and labels

---

### Task 5.7: Testing Phase 5

**Test Cases:**

1. **UI Rendering:**
   - [ ] Entity reference field shows entity name
   - [ ] Button color matches reference status
   - [ ] Tooltip shows correct status

2. **Entity Picker:**
   - [ ] Picker opens on button click
   - [ ] Search filter works
   - [ ] Component filter works
   - [ ] "None" option appears when allowed
   - [ ] Selection updates reference

3. **Integration:**
   - [ ] Create script with entity ref param
   - [ ] Select entity from picker
   - [ ] Save level
   - [ ] Reload level
   - [ ] Verify reference persisted

4. **Edge Cases:**
   - [ ] Delete referenced entity → field turns red
   - [ ] Remove required component → field turns red
   - [ ] Clear reference → sets to "None"

**Manual Testing:**
```
1. Open level editor
2. Create entity "Target"
3. Create entity "Follower"
4. Add FollowTarget script to "Follower"
5. Click on "target" parameter field
6. Select "Target" from picker
7. Verify field shows "Target" in green
8. Play level - verify follower follows target
9. Delete "Target" entity
10. Verify field shows "None" in red
```

---

### Phase 5 Completion Checklist

- [ ] entity_picker.h/cpp created
- [ ] RenderEntityReferenceField implemented
- [ ] Entity picker popup implemented
- [ ] Property inspector integration complete
- [ ] GetComponentTypeName utility added
- [ ] UI tests passing
- [ ] Manual testing successful
- [ ] No UI crashes or freezes

**Estimated Time:** 2-3 days

**Dependencies:** Phase 4 complete

---

## Phase 6: Example Scripts & Final Testing

**Goal:** Create example scripts and comprehensive validation.

### Task 6.1: Implement FollowTarget Script

**File:** `src/scripts/gameplay/follow_target_script.cpp` (NEW)

See revised design for complete implementation.

**Action Items:**
- [ ] Create script file
- [ ] Implement Update function
- [ ] Register script
- [ ] Test in level editor

---

### Task 6.2: Implement LookAtEntity Script

**File:** `src/scripts/gameplay/look_at_entity_script.cpp` (NEW)

See revised design for implementation.

**Action Items:**
- [ ] Create script file
- [ ] Implement Update function
- [ ] Register script
- [ ] Test in level editor

---

### Task 6.3: Create Example Level

**File:** `levels/entity_reference_demo.json`

**Contents:**
- Player entity
- Several target entities
- Follower entity with FollowTarget script
- Camera entity with LookAtEntity script

**Action Items:**
- [ ] Create example level
- [ ] Set up entity references
- [ ] Verify references work at runtime
- [ ] Document expected behavior

---

### Task 6.4: Comprehensive Testing

**System Tests:**

1. **Performance:**
   - [ ] 100 entities with references
   - [ ] Measure resolution time per frame
   - [ ] Verify O(1) lookup performance

2. **Memory:**
   - [ ] Check for memory leaks (valgrind)
   - [ ] Verify no dangling pointers
   - [ ] Check cache size limits

3. **Reliability:**
   - [ ] Delete referenced entities
   - [ ] Remove components
   - [ ] Rename entities
   - [ ] Save and load multiple times

4. **Edge Cases:**
   - [ ] Self-references (entity references itself)
   - [ ] Circular references (A → B → A)
   - [ ] References to inactive entities
   - [ ] References in unloaded levels

---

### Task 6.5: Documentation

**Files to Create:**

1. **User Guide:** `docs/entity_references_user_guide.md`
   - How to use entity references in scripts
   - Entity picker tutorial
   - Common patterns

2. **API Documentation:** `docs/entity_references_api.md`
   - All public functions
   - Code examples
   - Best practices

3. **Troubleshooting:** `docs/entity_references_troubleshooting.md`
   - Common errors
   - Debugging tips
   - FAQ

**Action Items:**
- [ ] Write user guide
- [ ] Write API documentation
- [ ] Write troubleshooting guide
- [ ] Add code examples

---

### Phase 6 Completion Checklist

- [ ] Example scripts implemented
- [ ] Example level created
- [ ] All system tests passing
- [ ] Performance benchmarks met
- [ ] No memory leaks
- [ ] Documentation complete
- [ ] Ready for production use

**Estimated Time:** 1-2 days

**Dependencies:** Phase 5 complete

---

## Final Validation Checklist

Before considering the feature complete:

### Functionality
- [ ] Entity references can be created, resolved, and cleared
- [ ] Script parameters support entity references
- [ ] Entity picker UI works correctly
- [ ] Save/load preserves references
- [ ] Handle remapping works correctly

### Performance
- [ ] Entity lookup is O(1)
- [ ] Reference resolution is fast (<100ns)
- [ ] No performance regression in editor
- [ ] Large levels (1000+ entities) work smoothly

### Reliability
- [ ] No crashes or assertions
- [ ] Invalid references handled gracefully
- [ ] Memory leaks checked and fixed
- [ ] Existing levels still work

### Usability
- [ ] UI is intuitive
- [ ] Error messages are clear
- [ ] Documentation is complete
- [ ] Examples work as expected

### Code Quality
- [ ] Code compiles with no warnings
- [ ] Code follows project style (C-style C++)
- [ ] All functions have comments
- [ ] No TODO/FIXME comments left

---

## Rollback Plan

If critical issues are found:

1. **Phase 5-6 only:** Disable entity picker UI, continue using system
2. **Phase 3-4:** Remove script integration, keep core reference system
3. **Phase 2:** Remove entity references entirely, revert to Phase 1
4. **Phase 1:** Revert handle structure changes, restore O(n) lookup

**Backup Strategy:**
- Create git branch before each phase
- Tag stable points: `phase-1-complete`, `phase-2-complete`, etc.
- Keep old implementation files commented out during migration

---

## Success Metrics

**Performance Targets:**
- GetLEEntity: < 50ns per lookup
- ResolveEntityReference: < 100ns per resolution
- Entity picker UI: < 16ms render time (60 FPS)

**Functionality Targets:**
- 100% backward compatibility with existing levels
- 0 memory leaks in valgrind
- 0 crashes in 1 hour stress test
- 10+ example scripts using entity references

**Usability Targets:**
- Developer can create script with entity ref in < 5 minutes
- Level designer can set entity ref in < 10 seconds
- Documentation covers all common use cases

---

## Summary

This implementation plan provides a clear, incremental path to implementing the cross-entity reference system. By following these phases, you'll:

1. Fix the core performance issue first (O(1) lookup)
2. Build the reference system on a solid foundation
3. Add features incrementally with testing at each step
4. Create a robust, production-ready system

Each phase is self-contained and can be validated before moving forward. If issues arise, you can roll back to the previous stable phase.

**Total Estimated Time:** 9-15 days (depending on testing thoroughness)

**Next Step:** Begin Phase 1 - Fix Core Entity System
