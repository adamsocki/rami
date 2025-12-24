#ifndef ENTITY_REFERENCE_H
#define ENTITY_REFERENCE_H

#include "le_entity.h"
#include "component.h"

// Forward declaration
struct LevelData;

/**
 * Entity Reference System
 *
 * Provides a robust way to reference entities across scripts and systems.
 * References track entity handles and validate component requirements.
 *
 * Features:
 * - O(1) entity resolution via index-based handles
 * - Component type filtering
 * - Automatic validation of references
 * - Graceful handling of deleted entities
 */

/**
 * Status codes for entity reference validation
 */
enum ReferenceStatus {
    RefStatus_Valid,              // Reference is valid and entity exists with required component
    RefStatus_None,               // Reference is not set (intentionally empty)
    RefStatus_InvalidHandle,      // Handle index is out of bounds
    RefStatus_EntityDeleted,      // Entity was deleted (generation mismatch or id == 0)
    RefStatus_ComponentMissing    // Entity exists but doesn't have required component
};

/**
 * Entity Reference Structure
 *
 * Stores a handle to an entity with optional component type filtering.
 * Uses 8 bytes (2 int32_t for handle) + component filter.
 */
struct EntityReference {
    struct LEEntityHandle handle;       // Handle to target entity (index + generation)
    enum ComponentType component_filter; // Required component type (Component_None = any entity)
};

// ============================================================================
// Reference Creation and Management
// ============================================================================

/**
 * Create an entity reference from a handle
 *
 * @param handle - Handle to the target entity
 * @param component_filter - Required component type (Component_None for any entity)
 * @return Initialized entity reference
 */
struct EntityReference CreateEntityReference(struct LEEntityHandle handle,
                                             enum ComponentType component_filter);

/**
 * Create a "none" reference (empty/unset)
 *
 * @return Empty reference with invalid handle
 */
struct EntityReference CreateEntityReferenceNone(void);

/**
 * Check if a reference is set (not "none")
 *
 * @param ref - Reference to check
 * @return 1 if reference is set, 0 if it's "none"
 */
int IsEntityReferenceSet(const struct EntityReference* ref);

/**
 * Clear a reference (set to "none")
 *
 * @param ref - Reference to clear
 */
void ClearEntityReference(struct EntityReference* ref);

// ============================================================================
// Reference Resolution and Validation
// ============================================================================

/**
 * Resolve an entity reference to get the entity pointer
 *
 * This is the core resolution function. It:
 * 1. Checks if reference is set
 * 2. Uses O(1) GetLEEntity lookup
 * 3. Validates component filter
 * 4. Returns entity or NULL
 *
 * @param level - Level data containing entity table
 * @param ref - Reference to resolve
 * @return Pointer to entity if valid, NULL otherwise
 */
struct LEEntity* ResolveEntityReference(struct LevelData* level,
                                        const struct EntityReference* ref);

/**
 * Get detailed status of an entity reference
 *
 * Useful for debugging and UI feedback. Tells you exactly why a reference
 * might be invalid.
 *
 * @param level - Level data containing entity table
 * @param ref - Reference to check
 * @return Status code indicating reference state
 */
enum ReferenceStatus GetReferenceStatus(struct LevelData* level,
                                       const struct EntityReference* ref);

/**
 * Get human-readable status string
 *
 * @param status - Status code to convert
 * @return Status description string
 */
const char* GetReferenceStatusString(enum ReferenceStatus status);

// ============================================================================
// Entity Query Functions
// ============================================================================

/**
 * Callback function type for entity queries
 *
 * @param entity - Entity that matches the query
 * @param handle - Handle to the entity
 * @param user_data - User-provided data
 * @return 1 to continue iteration, 0 to stop
 */
typedef int (*EntityQueryCallback)(struct LEEntity* entity,
                                   struct LEEntityHandle handle,
                                   void* user_data);

/**
 * Query all entities with a specific component type
 *
 * Iterates through all active entities and calls the callback for each
 * entity that has the specified component.
 *
 * @param level - Level data containing entity table
 * @param component_type - Required component type (Component_None for all entities)
 * @param callback - Function to call for each matching entity
 * @param user_data - User data passed to callback
 */
void QueryEntitiesWithComponent(struct LevelData* level,
                               enum ComponentType component_type,
                               EntityQueryCallback callback,
                               void* user_data);

/**
 * Count entities with a specific component type
 *
 * @param level - Level data containing entity table
 * @param component_type - Required component type (Component_None for all entities)
 * @return Number of entities with the component
 */
int GetEntityCountWithComponent(struct LevelData* level,
                               enum ComponentType component_type);

#endif // ENTITY_REFERENCE_H
