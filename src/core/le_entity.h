#ifndef LE_ENTITY_H
#define LE_ENTITY_H

#include "component.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_LE_ENTITIES 10000
#define ENTITY_NAME_LEN 64
#define ENTITY_TAG_LEN 32

// Entity roles determine valid component combinations
enum EntityRole {
    Role_Scene,      // Gravity, Background, Camera, Lights, Bounds
    Role_Prop,       // Trees, rocks, platforms, items
    Role_Character,  // Player, enemies, NPCs
    Role_System      // SpawnPoints, Triggers, Waypoints, Transitions
};

// Entity handle for safe references
// Uses index-based lookup for O(1) access performance
struct LEEntityHandle {
    int32_t index;      // Direct index into entities array [0, MAX_LE_ENTITIES)
    int32_t generation; // Generation counter for validation
};

// Entity structure
struct LEEntity {
    int id;                                  // Unique ID (for serialization/debugging)
    int generation;                          // Generation for handle validation
    int index;                               // Index in array (for quick validation)
    char name[ENTITY_NAME_LEN];              // Unique name for lookup
    char tag[ENTITY_TAG_LEN];                // Grouping tag (multiple can share)
    enum EntityRole role;                    // Determines valid components
    int component_mask;                      // Bitfield of attached components
    int component_indices[Component_Count];  // Index into each component array
    int active;                              // Entity is active/enabled
    int persistent;                          // Survives level transitions

    // Hierarchy
    int32_t parent_index;           // -1 = no parent
    int32_t parent_generation;      // For handle validation
    int32_t first_child_index;      // First child in linked list (-1 = none)
    int32_t next_sibling_index;     // Next sibling (-1 = none)
    int32_t prev_sibling_index;     // For O(1) removal
    int32_t child_count;
    int32_t hierarchy_depth;        // 0 = root
};

// Entity table for managing all entities
struct LEEntityTable {
    struct LEEntity entities[MAX_LE_ENTITIES];
    int entity_count;
    int next_id;
    
    // Free list for entity recycling
    int free_list[MAX_LE_ENTITIES];
    int free_list_count;
};

// Entity table management
void InitLEEntityTable(struct LEEntityTable* table);
void ClearLEEntityTable(struct LEEntityTable* table);

// Entity creation/deletion
struct LEEntityHandle CreateLEEntity(struct LEEntityTable* table, enum EntityRole role, const char* name);
void DestroyLEEntity(struct LEEntityTable* table, struct LEEntityHandle handle);

// Entity access
struct LEEntity* GetLEEntity(struct LEEntityTable* table, struct LEEntityHandle handle);
int IsValidLEHandle(struct LEEntityTable* table, struct LEEntityHandle handle);

// Name/tag lookup
struct LEEntity* FindLEEntityByName(struct LEEntityTable* table, const char* name);
int FindLEEntitiesByTag(struct LEEntityTable* table, const char* tag, struct LEEntityHandle* out_handles, int max_handles);
int FindLEEntitiesByRole(struct LEEntityTable* table, enum EntityRole role, struct LEEntityHandle* out_handles, int max_handles);

// Entity properties
void SetLEEntityName(struct LEEntityTable* table, struct LEEntityHandle handle, const char* name);
void SetLEEntityTag(struct LEEntityTable* table, struct LEEntityHandle handle, const char* tag);
void SetLEEntityActive(struct LEEntityTable* table, struct LEEntityHandle handle, int active);
void SetLEEntityPersistent(struct LEEntityTable* table, struct LEEntityHandle handle, int persistent);

// Component management
int AddLEComponent(struct LEEntityTable* table, struct ComponentArrays* arrays, 
                   struct LEEntityHandle handle, enum ComponentType type);
void RemoveLEComponent(struct LEEntityTable* table, struct ComponentArrays* arrays,
                       struct LEEntityHandle handle, enum ComponentType type);
int HasLEComponent(struct LEEntityTable* table, struct LEEntityHandle handle, enum ComponentType type);

// Component access helpers (returns NULL if not attached)
struct TransformComponent* GetLETransform(struct LEEntityTable* table, struct ComponentArrays* arrays, struct LEEntityHandle handle);
struct LERenderComponent* GetLERender(struct LEEntityTable* table, struct ComponentArrays* arrays, struct LEEntityHandle handle);
struct InstancedMeshComponent* GetLEInstancedMesh(struct LEEntityTable* table, struct ComponentArrays* arrays, struct LEEntityHandle handle);
struct ScriptComponent* GetLEScript(struct LEEntityTable* table, struct ComponentArrays* arrays, struct LEEntityHandle handle);
struct ColliderComponent* GetLECollider(struct LEEntityTable* table, struct ComponentArrays* arrays, struct LEEntityHandle handle);
struct CameraComponent* GetLECamera(struct LEEntityTable* table, struct ComponentArrays* arrays, struct LEEntityHandle handle);
struct CameraRigComponent* GetLECameraRig(struct LEEntityTable* table, struct ComponentArrays* arrays, struct LEEntityHandle handle);
struct LightComponent* GetLELight(struct LEEntityTable* table, struct ComponentArrays* arrays, struct LEEntityHandle handle);
struct SpawnPointComponent* GetLESpawnPoint(struct LEEntityTable* table, struct ComponentArrays* arrays, struct LEEntityHandle handle);
struct TransitionComponent* GetLETransition(struct LEEntityTable* table, struct ComponentArrays* arrays, struct LEEntityHandle handle);
struct HierarchyComponent* GetLEHierarchy(struct LEEntityTable* table, struct ComponentArrays* arrays, struct LEEntityHandle handle);

// Role compatibility check
int IsComponentValidForRole(enum EntityRole role, enum ComponentType component);

// Iteration helpers
typedef void (*LEEntityIterFunc)(struct LEEntity* entity, struct LEEntityHandle handle, void* user_data);
void IterateLEEntities(struct LEEntityTable* table, LEEntityIterFunc callback, void* user_data);
void IterateLEEntitiesWithComponent(struct LEEntityTable* table, enum ComponentType component, 
                                    LEEntityIterFunc callback, void* user_data);

// Statistics
int GetLEEntityCount(struct LEEntityTable* table);
int GetActiveLEEntityCount(struct LEEntityTable* table);

// Handle utilities
struct LEEntityHandle MakeLEEntityHandle(int index, int generation);
struct LEEntityHandle InvalidLEEntityHandle(void);
int CompareLEEntityHandles(struct LEEntityHandle a, struct LEEntityHandle b);
struct LEEntityHandle GetLEEntityHandleById(struct LEEntityTable* table, int id);

// ID-based lookup (O(n) - use only for serialization/deserialization)
struct LEEntityHandle FindLEEntityByID(struct LEEntityTable* table, int entity_id);

#ifdef __cplusplus
}
#endif

#endif // LE_ENTITY_H
