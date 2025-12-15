#ifndef WORLD_GRAPH_H
#define WORLD_GRAPH_H

#include "level_data.h"
#include "../core/le_entity.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_WORLD_LEVELS 64
#define MAX_PERSISTENT_ENTITIES 128
#define WORLD_ID_LEN 64

// Forward declaration
struct GameManager;

// Level node in the world graph
struct WorldLevelNode {
    char id[WORLD_ID_LEN];           // Unique level ID
    char file_path[LEVEL_PATH_LEN];  // Path to level JSON file
    char display_name[LEVEL_NAME_LEN];
    int loaded;                       // Is this level currently loaded?
};

// Persistent entity data - saved when transitioning levels
struct PersistentEntityData {
    char name[ENTITY_NAME_LEN];
    char tag[ENTITY_TAG_LEN];
    enum EntityRole role;
    int component_mask;
    
    // Component data (serialized)
    struct TransformComponent transform;
    struct LERenderComponent render;
    struct ScriptComponent script;
    struct ColliderComponent collider;
    
    int valid;  // Is this slot in use?
};

// World graph - manages multiple levels and transitions
struct WorldGraph {
    // Level registry
    struct WorldLevelNode levels[MAX_WORLD_LEVELS];
    int level_count;
    
    // Current level state
    char current_level_id[WORLD_ID_LEN];
    struct LevelData* current_level;
    
    // Persistent entities (survive level transitions)
    struct PersistentEntityData persistent_entities[MAX_PERSISTENT_ENTITIES];
    int persistent_count;
    
    // Transition state
    int transition_pending;
    char target_level_id[WORLD_ID_LEN];
    char target_spawn_point[32];
    
    // Starting level
    char start_level_id[WORLD_ID_LEN];
};

// Global world graph
extern struct WorldGraph g_world_graph;

// ============================================================================
// World Graph Management
// ============================================================================

void InitWorldGraph(void);
void ClearWorldGraph(void);

// Level registration
int RegisterWorldLevel(const char* id, const char* file_path, const char* display_name);
struct WorldLevelNode* FindWorldLevel(const char* id);
int GetWorldLevelCount(void);
struct WorldLevelNode* GetWorldLevelByIndex(int index);

// Set the starting level
void SetStartLevel(const char* level_id);
const char* GetStartLevel(void);

// ============================================================================
// Level Transitions
// ============================================================================

// Request a level transition (will happen at end of frame)
void RequestTransition(const char* target_level_id, const char* spawn_point);

// Check if a transition is pending
int IsTransitionPending(void);

// Process pending level transition
// Returns 1 if transition occurred, 0 otherwise
int ProcessTransition(struct GameManager* gm, struct LevelData* level);

// Cancel pending transition
void CancelTransition(void);

// ============================================================================
// Persistent Entities
// ============================================================================

// Save all persistent entities from current level before transition
void SavePersistentEntities(struct LevelData* level);

// Restore persistent entities after loading new level
void RestorePersistentEntities(struct LevelData* level);

// Clear all saved persistent entities
void ClearPersistentEntities(void);

// Check if an entity is persistent
int IsEntityPersistent(struct LEEntityTable* table, struct LEEntityHandle handle);

// Get count of saved persistent entities
int GetPersistentEntityCount(void);

// ============================================================================
// Spawn Points
// ============================================================================

// Find spawn point in level by tag
struct LEEntityHandle FindSpawnPoint(struct LevelData* level, const char* spawn_tag);

// Get spawn point position
int GetSpawnPointPosition(struct LevelData* level, const char* spawn_tag, float out_pos[3]);

// ============================================================================
// World Graph Serialization
// ============================================================================

// Save world graph to JSON file
int SaveWorldGraph(const char* path);

// Load world graph from JSON file
int LoadWorldGraph(const char* path);

#ifdef __cplusplus
}
#endif

#endif // WORLD_GRAPH_H
