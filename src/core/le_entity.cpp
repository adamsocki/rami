#include "le_entity.h"
#include "../log.h"
#include <string.h>
#include <stdio.h>

// Component compatibility table
// Rows: Role_Scene=0, Role_Prop=1, Role_Character=2, Role_System=3
// Cols: Transform=0, Render=1, Script=2, Collider=3, Camera=4, Gravity=5, Background=6, SpawnPoint=7, Transition=8, Light=9
static int g_component_compatibility[4][Component_Count] = {
    // Role_Scene: Transform, Camera, Gravity, Background, Light
    { 1, 0, 0, 0, 1, 1, 1, 0, 0, 1 },
    // Role_Prop: Transform, Render, Script, Collider, Light
    { 1, 1, 1, 1, 0, 0, 0, 0, 0, 1 },
    // Role_Character: Transform, Render, Script, Collider, Light
    { 1, 1, 1, 1, 0, 0, 0, 0, 0, 1 },
    // Role_System: Transform, Collider (triggers), SpawnPoint, Transition
    { 1, 0, 0, 1, 0, 0, 0, 1, 1, 0 },
};

// Get component bit index from type
static int GetComponentIndex(enum ComponentType type) {
    switch (type) {
        case Component_Transform: return 0;
        case Component_Render: return 1;
        case Component_Script: return 2;
        case Component_Collider: return 3;
        case Component_Camera: return 4;
        case Component_Gravity: return 5;
        case Component_Background: return 6;
        case Component_SpawnPoint: return 7;
        case Component_Transition: return 8;
        case Component_Light: return 9;
        default: return -1;
    }
}

void InitLEEntityTable(struct LEEntityTable* table) {
    if (!table) return;
    
    memset(table, 0, sizeof(struct LEEntityTable));
    table->entity_count = 0;
    table->next_id = 1;  // Start IDs at 1 (0 = invalid)
    table->free_list_count = 0;
    
    // Initialize all component indices and hierarchy links to -1
    for (int i = 0; i < MAX_LE_ENTITIES; i++) {
        for (int j = 0; j < Component_Count; j++) {
            table->entities[i].component_indices[j] = -1;
        }
        table->entities[i].parent_index       = -1;
        table->entities[i].parent_generation  = 0;
        table->entities[i].first_child_index  = -1;
        table->entities[i].next_sibling_index = -1;
        table->entities[i].prev_sibling_index = -1;
        table->entities[i].child_count        = 0;
        table->entities[i].hierarchy_depth    = 0;
    }
    
    LOG_SYSTEM("LE Entity table initialized\n");
}

void ClearLEEntityTable(struct LEEntityTable* table) {
    if (!table) return;
    
    // Clear all entities but keep generations to invalidate existing handles
    for (int i = 0; i < MAX_LE_ENTITIES; i++) {
        if (table->entities[i].id != 0) {
            table->entities[i].generation++;
            table->entities[i].id = 0;
            table->entities[i].active = 0;
            for (int j = 0; j < Component_Count; j++) {
                table->entities[i].component_indices[j] = -1;
            }
        }
    }
    
    table->entity_count = 0;
    table->free_list_count = 0;
    
    LOG_SYSTEM("LE Entity table cleared\n");
}

struct LEEntityHandle CreateLEEntity(struct LEEntityTable* table, enum EntityRole role, const char* name) {
    if (!table) return InvalidLEEntityHandle();
    
    int slot = -1;
    
    // Try to reuse from free list
    if (table->free_list_count > 0) {
        slot = table->free_list[--table->free_list_count];
    } else {
        // Find first empty slot
        for (int i = 0; i < MAX_LE_ENTITIES; i++) {
            if (table->entities[i].id == 0) {
                slot = i;
                break;
            }
        }
    }
    
    if (slot == -1) {
        LOG_ERROR("LE Entity table full\n");
        return InvalidLEEntityHandle();
    }
    
    // Check name uniqueness
    if (name && name[0] != '\0') {
        if (FindLEEntityByName(table, name) != NULL) {
            LOG_ERROR("Entity with name '%s' already exists\n", name);
            return InvalidLEEntityHandle();
        }
    }
    
    struct LEEntity* entity = &table->entities[slot];
    entity->id = table->next_id++;
    entity->generation++;
    entity->index = slot;  // Store index in entity for quick validation
    entity->role = role;
    entity->component_mask = 0;
    entity->active = 1;
    entity->persistent = 0;

    if (name && name[0] != '\0') {
        strncpy(entity->name, name, ENTITY_NAME_LEN - 1);
        entity->name[ENTITY_NAME_LEN - 1] = '\0';
    } else {
        snprintf(entity->name, ENTITY_NAME_LEN, "Entity_%d", entity->id);
    }
    entity->tag[0] = '\0';

    for (int i = 0; i < Component_Count; i++) {
        entity->component_indices[i] = -1;
    }

    // Initialize hierarchy fields to sentinel values (-1 = none)
    entity->parent_index       = -1;
    entity->parent_generation  = 0;
    entity->first_child_index  = -1;
    entity->next_sibling_index = -1;
    entity->prev_sibling_index = -1;
    entity->child_count        = 0;
    entity->hierarchy_depth    = 0;

    table->entity_count++;

    LOG_SYSTEM("Created entity: %s (id=%d, index=%d, role=%d)\n", entity->name, entity->id, slot, role);

    return MakeLEEntityHandle(slot, entity->generation);  // Use index, not id
}

void DestroyLEEntity(struct LEEntityTable* table, struct LEEntityHandle handle) {
    if (!table) return;

    struct LEEntity* entity = GetLEEntity(table, handle);
    if (!entity) return;

    // Use index directly from handle (O(1))
    int slot = handle.index;

    LOG_SYSTEM("Destroyed entity: %s (id=%d, index=%d)\n", entity->name, entity->id, slot);

    // Invalidate entity
    entity->id = 0;
    entity->generation++;  // Increment to invalidate existing handles
    entity->active = 0;
    entity->component_mask = 0;
    for (int i = 0; i < Component_Count; i++) {
        entity->component_indices[i] = -1;
    }

    // Add to free list
    if (table->free_list_count < MAX_LE_ENTITIES) {
        table->free_list[table->free_list_count++] = slot;
    }

    table->entity_count--;
}

struct LEEntity* GetLEEntity(struct LEEntityTable* table, struct LEEntityHandle handle) {
    if (!table) return NULL;

    // Bounds check
    if (handle.index < 0 || handle.index >= MAX_LE_ENTITIES) {
        return NULL;
    }

    struct LEEntity* entity = &table->entities[handle.index];

    // Validate entity is active and generation matches
    if (entity->id == 0 || entity->generation != handle.generation) {
        if (entity->id != 0 && entity->generation != handle.generation) {
             LOG_ERROR("GetLEEntity: Generation mismatch at index %d (handle: %d, entity: %d)\n",
                       handle.index, handle.generation, entity->generation);
        }
        return NULL;
    }

    return entity;
}

int IsValidLEHandle(struct LEEntityTable* table, struct LEEntityHandle handle) {
    return GetLEEntity(table, handle) != NULL;
}

struct LEEntity* FindLEEntityByName(struct LEEntityTable* table, const char* name) {
    if (!table || !name) return NULL;
    
    for (int i = 0; i < MAX_LE_ENTITIES; i++) {
        if (table->entities[i].id != 0 && 
            strcmp(table->entities[i].name, name) == 0) {
            return &table->entities[i];
        }
    }
    return NULL;
}

int FindLEEntitiesByTag(struct LEEntityTable* table, const char* tag, struct LEEntityHandle* out_handles, int max_handles) {
    if (!table || !tag || !out_handles || max_handles <= 0) return 0;
    
    int count = 0;
    for (int i = 0; i < MAX_LE_ENTITIES && count < max_handles; i++) {
        if (table->entities[i].id != 0 &&
            strcmp(table->entities[i].tag, tag) == 0) {
            out_handles[count++] = MakeLEEntityHandle(
                i,  // Use array index, not entity ID
                table->entities[i].generation
            );
        }
    }
    return count;
}

int FindLEEntitiesByRole(struct LEEntityTable* table, enum EntityRole role, struct LEEntityHandle* out_handles, int max_handles) {
    if (!table || !out_handles || max_handles <= 0) return 0;

    int count = 0;
    for (int i = 0; i < MAX_LE_ENTITIES && count < max_handles; i++) {
        if (table->entities[i].id != 0 &&
            table->entities[i].role == role) {
            out_handles[count++] = MakeLEEntityHandle(
                i,  // Use array index, not entity ID
                table->entities[i].generation
            );
        }
    }
    return count;
}

void SetLEEntityName(struct LEEntityTable* table, struct LEEntityHandle handle, const char* name) {
    struct LEEntity* entity = GetLEEntity(table, handle);
    if (!entity || !name) return;
    
    // Check uniqueness
    struct LEEntity* existing = FindLEEntityByName(table, name);
    if (existing && existing != entity) {
        LOG_ERROR("Cannot rename to '%s': name already taken\n", name);
        return;
    }
    
    strncpy(entity->name, name, ENTITY_NAME_LEN - 1);
    entity->name[ENTITY_NAME_LEN - 1] = '\0';
}

void SetLEEntityTag(struct LEEntityTable* table, struct LEEntityHandle handle, const char* tag) {
    struct LEEntity* entity = GetLEEntity(table, handle);
    if (!entity) return;
    
    if (tag) {
        strncpy(entity->tag, tag, ENTITY_TAG_LEN - 1);
        entity->tag[ENTITY_TAG_LEN - 1] = '\0';
    } else {
        entity->tag[0] = '\0';
    }
}

void SetLEEntityActive(struct LEEntityTable* table, struct LEEntityHandle handle, int active) {
    struct LEEntity* entity = GetLEEntity(table, handle);
    if (entity) entity->active = active;
}

void SetLEEntityPersistent(struct LEEntityTable* table, struct LEEntityHandle handle, int persistent) {
    struct LEEntity* entity = GetLEEntity(table, handle);
    if (entity) entity->persistent = persistent;
}

int IsComponentValidForRole(enum EntityRole role, enum ComponentType component) {
    int index = GetComponentIndex(component);
    if (index < 0 || role < 0 || role > Role_System) return 0;
    return g_component_compatibility[role][index];
}

int AddLEComponent(struct LEEntityTable* table, struct ComponentArrays* arrays, 
                   struct LEEntityHandle handle, enum ComponentType type) {
    struct LEEntity* entity = GetLEEntity(table, handle);
    if (!entity || !arrays) return -1;
    
    // Check role compatibility
    if (!IsComponentValidForRole(entity->role, type)) {
        LOG_ERROR("Component type %d not valid for role %d\n", type, entity->role);
        return -1;
    }
    
    // Check if already has component
    if (entity->component_mask & type) {
        LOG_SYSTEM("Entity already has component type %d\n", type);
        return entity->component_indices[GetComponentIndex(type)];
    }
    
    int index = -1;
    int comp_index = GetComponentIndex(type);
    
    switch (type) {
        case Component_Transform:
            index = AllocateTransform(arrays);
            break;
        case Component_Render:
            index = AllocateRender(arrays);
            break;
        case Component_Script:
            index = AllocateScript(arrays);
            break;
        case Component_Collider:
            index = AllocateCollider(arrays);
            break;
        case Component_Camera:
            index = AllocateCamera(arrays);
            break;
        case Component_Light:
            index = AllocateLight(arrays);
            break;
        case Component_SpawnPoint:
            index = AllocateSpawnPoint(arrays);
            break;
        case Component_Transition:
            index = AllocateTransition(arrays);
            break;
        default:
            return -1;
    }
    
    if (index >= 0) {
        entity->component_mask |= type;
        entity->component_indices[comp_index] = index;
    }
    
    return index;
}

void RemoveLEComponent(struct LEEntityTable* table, struct ComponentArrays* arrays,
                       struct LEEntityHandle handle, enum ComponentType type) {
    struct LEEntity* entity = GetLEEntity(table, handle);
    if (!entity) return;

    int comp_index = GetComponentIndex(type);
    if (comp_index >= 0) {
        if (arrays) {
            int index = entity->component_indices[comp_index];
            if (type == Component_Script && index >= 0 && index < (int)arrays->scripts.count) {
                FreeScriptInstances(&arrays->scripts.data[index]);
            }
            if (type == Component_InstancedMesh && index >= 0 && index < (int)arrays->instanced_meshes.count) {
                FreeInstancedMeshInstances(&arrays->instanced_meshes.data[index]);
            }
        }
        entity->component_mask &= ~type;
        entity->component_indices[comp_index] = -1;
    }
}

int HasLEComponent(struct LEEntityTable* table, struct LEEntityHandle handle, enum ComponentType type) {
    struct LEEntity* entity = GetLEEntity(table, handle);
    if (!entity) return 0;
    return (entity->component_mask & type) != 0;
}

struct TransformComponent* GetLETransform(struct LEEntityTable* table, struct ComponentArrays* arrays, struct LEEntityHandle handle) {
    struct LEEntity* entity = GetLEEntity(table, handle);
    if (!entity || !arrays) return NULL;
    
    int index = entity->component_indices[GetComponentIndex(Component_Transform)];
    if (index < 0 || index >= (int)arrays->transforms.count) return NULL;
    return &arrays->transforms.data[index];
}

struct LERenderComponent* GetLERender(struct LEEntityTable* table, struct ComponentArrays* arrays, struct LEEntityHandle handle) {
    struct LEEntity* entity = GetLEEntity(table, handle);
    if (!entity || !arrays) return NULL;
    
    int index = entity->component_indices[GetComponentIndex(Component_Render)];
    if (index < 0 || index >= (int)arrays->renders.count) return NULL;
    return &arrays->renders.data[index];
}

struct ScriptComponent* GetLEScript(struct LEEntityTable* table, struct ComponentArrays* arrays, struct LEEntityHandle handle) {
    struct LEEntity* entity = GetLEEntity(table, handle);
    if (!entity || !arrays) return NULL;
    
    int index = entity->component_indices[GetComponentIndex(Component_Script)];
    if (index < 0 || index >= (int)arrays->scripts.count) return NULL;
    return &arrays->scripts.data[index];
}

struct ColliderComponent* GetLECollider(struct LEEntityTable* table, struct ComponentArrays* arrays, struct LEEntityHandle handle) {
    struct LEEntity* entity = GetLEEntity(table, handle);
    if (!entity || !arrays) return NULL;
    
    int index = entity->component_indices[GetComponentIndex(Component_Collider)];
    if (index < 0 || index >= (int)arrays->colliders.count) return NULL;
    return &arrays->colliders.data[index];
}

struct CameraComponent* GetLECamera(struct LEEntityTable* table, struct ComponentArrays* arrays, struct LEEntityHandle handle) {
    struct LEEntity* entity = GetLEEntity(table, handle);
    if (!entity || !arrays) return NULL;
    
    int index = entity->component_indices[GetComponentIndex(Component_Camera)];
    if (index < 0 || index >= (int)arrays->cameras.count) return NULL;
    return &arrays->cameras.data[index];
}

struct LightComponent* GetLELight(struct LEEntityTable* table, struct ComponentArrays* arrays, struct LEEntityHandle handle) {
    struct LEEntity* entity = GetLEEntity(table, handle);
    if (!entity || !arrays) return NULL;

    int index = entity->component_indices[GetComponentIndex(Component_Light)];
    if (index < 0 || index >= (int)arrays->lights.count) return NULL;
    return &arrays->lights.data[index];
}

struct SpawnPointComponent* GetLESpawnPoint(struct LEEntityTable* table, struct ComponentArrays* arrays, struct LEEntityHandle handle) {
    struct LEEntity* entity = GetLEEntity(table, handle);
    if (!entity || !arrays) return NULL;
    
    int index = entity->component_indices[GetComponentIndex(Component_SpawnPoint)];
    if (index < 0 || index >= (int)arrays->spawn_points.count) return NULL;
    return &arrays->spawn_points.data[index];
}

struct TransitionComponent* GetLETransition(struct LEEntityTable* table, struct ComponentArrays* arrays, struct LEEntityHandle handle) {
    struct LEEntity* entity = GetLEEntity(table, handle);
    if (!entity || !arrays) return NULL;
    
    int index = entity->component_indices[GetComponentIndex(Component_Transition)];
    if (index < 0 || index >= (int)arrays->transitions.count) return NULL;
    return &arrays->transitions.data[index];
}

struct InstancedMeshComponent* GetLEInstancedMesh(struct LEEntityTable* table, struct ComponentArrays* arrays, struct LEEntityHandle handle) {
    struct LEEntity* entity = GetLEEntity(table, handle);
    if (!entity || !arrays) return NULL;
    int index = entity->component_indices[GetComponentIndex(Component_InstancedMesh)];
    if (index < 0 || index >= (int)arrays->instanced_meshes.count) return NULL;
    return &arrays->instanced_meshes.data[index];
}

struct CameraRigComponent* GetLECameraRig(struct LEEntityTable* table, struct ComponentArrays* arrays, struct LEEntityHandle handle) {
    struct LEEntity* entity = GetLEEntity(table, handle);
    if (!entity || !arrays) return NULL;
    int index = entity->component_indices[GetComponentIndex(Component_CameraRig)];
    if (index < 0 || index >= (int)arrays->cameraRigs.count) return NULL;
    return &arrays->cameraRigs.data[index];
}

struct HierarchyComponent* GetLEHierarchy(struct LEEntityTable* table, struct ComponentArrays* arrays, struct LEEntityHandle handle) {
    struct LEEntity* entity = GetLEEntity(table, handle);
    if (!entity || !arrays) return NULL;
    int index = entity->component_indices[GetComponentIndex(Component_Hierarchy)];
    if (index < 0 || index >= (int)arrays->hierarchies.count) return NULL;
    return &arrays->hierarchies.data[index];
}

void IterateLEEntities(struct LEEntityTable* table, LEEntityIterFunc callback, void* user_data) {
    if (!table || !callback) return;

    for (int i = 0; i < MAX_LE_ENTITIES; i++) {
        if (table->entities[i].id != 0) {
            struct LEEntityHandle handle = MakeLEEntityHandle(
                i,  // Use array index, not entity ID
                table->entities[i].generation
            );
            callback(&table->entities[i], handle, user_data);
        }
    }
}

void IterateLEEntitiesWithComponent(struct LEEntityTable* table, enum ComponentType component,
                                    LEEntityIterFunc callback, void* user_data) {
    if (!table || !callback) return;

    for (int i = 0; i < MAX_LE_ENTITIES; i++) {
        if (table->entities[i].id != 0 &&
            (table->entities[i].component_mask & component)) {
            struct LEEntityHandle handle = MakeLEEntityHandle(
                i,  // Use array index, not entity ID
                table->entities[i].generation
            );
            callback(&table->entities[i], handle, user_data);
        }
    }
}

int GetLEEntityCount(struct LEEntityTable* table) {
    return table ? table->entity_count : 0;
}

int GetActiveLEEntityCount(struct LEEntityTable* table) {
    if (!table) return 0;
    
    int count = 0;
    for (int i = 0; i < MAX_LE_ENTITIES; i++) {
        if (table->entities[i].id != 0 && table->entities[i].active) {
            count++;
        }
    }
    return count;
}

struct LEEntityHandle MakeLEEntityHandle(int index, int generation) {
    struct LEEntityHandle handle;
    handle.index = index;
    handle.generation = generation;
    return handle;
}

struct LEEntityHandle InvalidLEEntityHandle(void) {
    struct LEEntityHandle handle;
    handle.index = -1;
    handle.generation = 0;
    return handle;
}

int CompareLEEntityHandles(struct LEEntityHandle a, struct LEEntityHandle b) {
    return (a.index == b.index && a.generation == b.generation);
}

struct LEEntityHandle GetLEEntityHandleById(struct LEEntityTable* table, int id) {
    if (!table || id == 0) return InvalidLEEntityHandle();

    for (int i = 0; i < MAX_LE_ENTITIES; i++) {
        if (table->entities[i].id == id) {
            return MakeLEEntityHandle(i, table->entities[i].generation);
        }
    }
    return InvalidLEEntityHandle();
}

// O(n) lookup by ID - use only for serialization/deserialization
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
