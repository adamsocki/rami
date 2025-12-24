#include "entity_reference.h"
#include "../level/level_data.h"
#include "../log.h"
#include <string.h>

// ============================================================================
// Reference Creation and Management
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
    ref.handle.index = -1;
    ref.handle.generation = 0;
    ref.component_filter = Component_None;
    return ref;
}

int IsEntityReferenceSet(const struct EntityReference* ref) {
    if (!ref) {
        return 0;
    }
    return ref->handle.index >= 0;
}

void ClearEntityReference(struct EntityReference* ref) {
    if (!ref) {
        return;
    }
    ref->handle.index = -1;
    ref->handle.generation = 0;
    ref->component_filter = Component_None;
}

// ============================================================================
// Reference Resolution and Validation
// ============================================================================

struct LEEntity* ResolveEntityReference(struct LevelData* level,
                                        const struct EntityReference* ref) {
    // Check null parameters
    if (!level || !ref) {
        return NULL;
    }

    // Check if reference is set
    if (!IsEntityReferenceSet(ref)) {
        return NULL;
    }

    // Use O(1) entity lookup
    struct LEEntity* entity = GetLEEntity(&level->entity_table, ref->handle);
    if (!entity) {
        return NULL;
    }

    // Validate component filter if specified
    if (ref->component_filter != Component_None) {
        // Check if entity has the required component
        if (!HasLEComponent(&level->entity_table, ref->handle, ref->component_filter)) {
            return NULL;
        }
    }

    return entity;
}

enum ReferenceStatus GetReferenceStatus(struct LevelData* level,
                                       const struct EntityReference* ref) {
    // Check null parameters
    if (!level || !ref) {
        return RefStatus_InvalidHandle;
    }

    // Check if reference is set
    if (!IsEntityReferenceSet(ref)) {
        return RefStatus_None;
    }

    // Bounds check
    if (ref->handle.index < 0 || ref->handle.index >= MAX_LE_ENTITIES) {
        return RefStatus_InvalidHandle;
    }

    // Try to get entity
    struct LEEntity* entity = GetLEEntity(&level->entity_table, ref->handle);
    if (!entity) {
        return RefStatus_EntityDeleted;
    }

    // Check component filter if specified
    if (ref->component_filter != Component_None) {
        if (!HasLEComponent(&level->entity_table, ref->handle, ref->component_filter)) {
            return RefStatus_ComponentMissing;
        }
    }

    return RefStatus_Valid;
}

const char* GetReferenceStatusString(enum ReferenceStatus status) {
    switch (status) {
        case RefStatus_Valid:
            return "Valid";
        case RefStatus_None:
            return "None";
        case RefStatus_InvalidHandle:
            return "Invalid Handle";
        case RefStatus_EntityDeleted:
            return "Entity Deleted";
        case RefStatus_ComponentMissing:
            return "Component Missing";
        default:
            return "Unknown";
    }
}

// ============================================================================
// Entity Query Functions
// ============================================================================

void QueryEntitiesWithComponent(struct LevelData* level,
                               enum ComponentType component_type,
                               EntityQueryCallback callback,
                               void* user_data) {
    if (!level || !callback) {
        return;
    }

    // Iterate through all entities
    for (int i = 0; i < MAX_LE_ENTITIES; i++) {
        struct LEEntity* entity = &level->entity_table.entities[i];

        // Skip empty slots (id == 0 means slot is free)
        if (entity->id == 0) {
            continue;
        }

        // Skip inactive entities
        if (!entity->active) {
            continue;
        }

        // Check component filter if specified
        if (component_type != Component_None) {
            struct LEEntityHandle handle = MakeLEEntityHandle(i, entity->generation);
            if (!HasLEComponent(&level->entity_table, handle, component_type)) {
                continue;
            }
        }

        // Call callback with entity and handle
        struct LEEntityHandle handle = MakeLEEntityHandle(i, entity->generation);
        int continue_iteration = callback(entity, handle, user_data);
        if (!continue_iteration) {
            break;
        }
    }
}

int GetEntityCountWithComponent(struct LevelData* level,
                               enum ComponentType component_type) {
    if (!level) {
        return 0;
    }

    int count = 0;

    // Iterate through all entities
    for (int i = 0; i < MAX_LE_ENTITIES; i++) {
        struct LEEntity* entity = &level->entity_table.entities[i];

        // Skip empty slots
        if (entity->id == 0) {
            continue;
        }

        // Skip inactive entities
        if (!entity->active) {
            continue;
        }

        // Check component filter if specified
        if (component_type != Component_None) {
            struct LEEntityHandle handle = MakeLEEntityHandle(i, entity->generation);
            if (!HasLEComponent(&level->entity_table, handle, component_type)) {
                continue;
            }
        }

        count++;
    }

    return count;
}
