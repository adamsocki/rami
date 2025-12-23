#include "world_graph.h"
#include "../core/game_manager.h"
#include "../log.h"
#include "../../external/cjson/cJSON.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

// Global world graph instance
struct WorldGraph g_world_graph;

// ============================================================================
// World Graph Management
// ============================================================================

void InitWorldGraph(void) {
    memset(&g_world_graph, 0, sizeof(g_world_graph));
    LOG_SYSTEM("WorldGraph initialized\n");
}

void ClearWorldGraph(void) {
    memset(&g_world_graph, 0, sizeof(g_world_graph));
    LOG_SYSTEM("WorldGraph cleared\n");
}

int RegisterWorldLevel(const char* id, const char* file_path, const char* display_name) {
    if (g_world_graph.level_count >= MAX_WORLD_LEVELS) {
        fprintf(stderr, "WorldGraph: Max levels reached\n");
        return 0;
    }
    
    // Check for duplicate ID
    if (FindWorldLevel(id) != NULL) {
        fprintf(stderr, "WorldGraph: Level '%s' already registered\n", id);
        return 0;
    }
    
    struct WorldLevelNode* node = &g_world_graph.levels[g_world_graph.level_count];
    strncpy(node->id, id, WORLD_ID_LEN - 1);
    strncpy(node->file_path, file_path, LEVEL_PATH_LEN - 1);
    strncpy(node->display_name, display_name, LEVEL_NAME_LEN - 1);
    node->loaded = 0;
    
    g_world_graph.level_count++;
    
    LOG_SYSTEM("WorldGraph: Registered level '%s' (%s)\n", id, file_path);
    return 1;
}

struct WorldLevelNode* FindWorldLevel(const char* id) {
    for (int i = 0; i < g_world_graph.level_count; i++) {
        if (strcmp(g_world_graph.levels[i].id, id) == 0) {
            return &g_world_graph.levels[i];
        }
    }
    return NULL;
}

int GetWorldLevelCount(void) {
    return g_world_graph.level_count;
}

struct WorldLevelNode* GetWorldLevelByIndex(int index) {
    if (index < 0 || index >= g_world_graph.level_count) {
        return NULL;
    }
    return &g_world_graph.levels[index];
}

void SetStartLevel(const char* level_id) {
    strncpy(g_world_graph.start_level_id, level_id, WORLD_ID_LEN - 1);
}

const char* GetStartLevel(void) {
    return g_world_graph.start_level_id;
}

// ============================================================================
// Level Transitions
// ============================================================================

void RequestTransition(const char* target_level_id, const char* spawn_point) {
    if (!target_level_id || strlen(target_level_id) == 0) {
        fprintf(stderr, "WorldGraph: Invalid transition target\n");
        return;
    }
    
    // Verify level exists
    if (FindWorldLevel(target_level_id) == NULL) {
        fprintf(stderr, "WorldGraph: Level '%s' not found in world graph\n", target_level_id);
        return;
    }
    
    strncpy(g_world_graph.target_level_id, target_level_id, WORLD_ID_LEN - 1);
    if (spawn_point) {
        strncpy(g_world_graph.target_spawn_point, spawn_point, 31);
    } else {
        g_world_graph.target_spawn_point[0] = '\0';
    }
    g_world_graph.transition_pending = 1;
    
    LOG_SYSTEM("WorldGraph: Transition requested to '%s' (spawn: %s)\n", 
               target_level_id, spawn_point ? spawn_point : "default");
}

int IsTransitionPending(void) {
    return g_world_graph.transition_pending;
}

int ProcessTransition(struct GameManager* gm, struct LevelData* level) {
    if (!g_world_graph.transition_pending) {
        return 0;
    }
    
    struct WorldLevelNode* target = FindWorldLevel(g_world_graph.target_level_id);
    if (!target) {
        fprintf(stderr, "WorldGraph: Target level '%s' not found\n", g_world_graph.target_level_id);
        g_world_graph.transition_pending = 0;
        return 0;
    }
    
    LOG_SYSTEM("WorldGraph: Processing transition to '%s'\n", target->id);
    
    // Save persistent entities from current level
    SavePersistentEntities(level);
    
    // Mark current level as unloaded
    struct WorldLevelNode* current = FindWorldLevel(g_world_graph.current_level_id);
    if (current) {
        current->loaded = 0;
    }
    
    // Clear current level
    ClearLevelData(level);
    
    // Load new level
    if (!LoadLevel(level, target->file_path)) {
        fprintf(stderr, "WorldGraph: Failed to load level '%s'\n", target->file_path);
        g_world_graph.transition_pending = 0;
        return 0;
    }
    
    // Update world graph state
    strncpy(g_world_graph.current_level_id, target->id, WORLD_ID_LEN - 1);
    g_world_graph.current_level = level;
    target->loaded = 1;
    
    // Restore persistent entities to new level
    RestorePersistentEntities(level);
    
    // Move persistent entities to spawn point if specified
    if (strlen(g_world_graph.target_spawn_point) > 0) {
        float spawn_pos[3] = {0, 0, 0};
        if (GetSpawnPointPosition(level, g_world_graph.target_spawn_point, spawn_pos)) {
            // Move all persistent entities to spawn point
            for (int i = 0; i < level->entity_table.entity_count; i++) {
                struct LEEntity* entity = &level->entity_table.entities[i];
                if (!entity->active) continue;
                if (!entity->persistent) continue;
                
                if (entity->component_mask & Component_Transform) {
                    int trans_idx = entity->component_indices[0];
                    struct TransformComponent* transform = &level->components.transforms[trans_idx];
                    transform->position[0] = spawn_pos[0];
                    transform->position[1] = spawn_pos[1];
                    transform->position[2] = spawn_pos[2];
                }
            }
        }
    }
    
    // Queue level start event
    if (gm) {
        struct Event event;
        event.type = Event_LevelStart;
        event.entity_a = 0;
        event.entity_b = 0;
        QueueEvent(gm, &event);
    }
    
    // Clear transition state
    g_world_graph.transition_pending = 0;
    g_world_graph.target_level_id[0] = '\0';
    g_world_graph.target_spawn_point[0] = '\0';
    
    LOG_SYSTEM("WorldGraph: Transition complete\n");
    return 1;
}

void CancelTransition(void) {
    g_world_graph.transition_pending = 0;
    g_world_graph.target_level_id[0] = '\0';
    g_world_graph.target_spawn_point[0] = '\0';
}

// ============================================================================
// Persistent Entities
// ============================================================================

void SavePersistentEntities(struct LevelData* level) {
    if (!level) return;
    
    g_world_graph.persistent_count = 0;
    
    struct LEEntityTable* table = &level->entity_table;
    struct ComponentArrays* components = &level->components;
    
    for (int i = 0; i < table->entity_count && g_world_graph.persistent_count < MAX_PERSISTENT_ENTITIES; i++) {
        struct LEEntity* entity = &table->entities[i];
        if (!entity->active) continue;
        if (!entity->persistent) continue;
        
        struct PersistentEntityData* data = &g_world_graph.persistent_entities[g_world_graph.persistent_count];
        
        // Copy basic entity info
        strncpy(data->name, entity->name, ENTITY_NAME_LEN - 1);
        strncpy(data->tag, entity->tag, ENTITY_TAG_LEN - 1);
        data->role = entity->role;
        data->component_mask = entity->component_mask;
        data->valid = 1;
        
        // Copy component data
        if (entity->component_mask & Component_Transform) {
            int idx = entity->component_indices[0];
            memcpy(&data->transform, &components->transforms[idx], sizeof(struct TransformComponent));
        }
        
        if (entity->component_mask & Component_Render) {
            int idx = entity->component_indices[1];
            memcpy(&data->render, &components->renders[idx], sizeof(struct LERenderComponent));
        }
        
        if (entity->component_mask & Component_Script) {
            int idx = entity->component_indices[2];
            memcpy(&data->script, &components->scripts[idx], sizeof(struct ScriptComponent));
            // Note: script instances and their data pointers are not preserved (scripts must reinitialize)
            // The instances array will be restored, but script_data pointers will be NULL
        }
        
        if (entity->component_mask & Component_Collider) {
            int idx = entity->component_indices[3];
            memcpy(&data->collider, &components->colliders[idx], sizeof(struct ColliderComponent));
        }
        
        g_world_graph.persistent_count++;
    }
    
    LOG_SYSTEM("WorldGraph: Saved %d persistent entities\n", g_world_graph.persistent_count);
}

void RestorePersistentEntities(struct LevelData* level) {
    if (!level) return;
    
    for (int i = 0; i < g_world_graph.persistent_count; i++) {
        struct PersistentEntityData* data = &g_world_graph.persistent_entities[i];
        if (!data->valid) continue;
        
        // Check if entity already exists in new level (by name)
        struct LEEntity* existing = FindLEEntityByName(&level->entity_table, data->name);
        if (existing) {
            // Entity exists, update it with persistent data
            if (data->component_mask & Component_Transform) {
                int idx = existing->component_indices[0];
                memcpy(&level->components.transforms[idx], &data->transform, sizeof(struct TransformComponent));
            }
            continue;
        }
        
        // Create new entity in level
        struct LEEntityHandle handle = CreateLEEntity(&level->entity_table, data->role, data->name);
        struct LEEntity* entity = GetLEEntity(&level->entity_table, handle);
        if (!entity) continue;
        
        strncpy(entity->tag, data->tag, ENTITY_TAG_LEN - 1);
        entity->persistent = 1;
        
        // Add and populate components
        if (data->component_mask & Component_Transform) {
            AddLEComponent(&level->entity_table, &level->components, handle, Component_Transform);
            int idx = entity->component_indices[0];
            memcpy(&level->components.transforms[idx], &data->transform, sizeof(struct TransformComponent));
        }
        
        if (data->component_mask & Component_Render) {
            AddLEComponent(&level->entity_table, &level->components, handle, Component_Render);
            int idx = entity->component_indices[1];
            memcpy(&level->components.renders[idx], &data->render, sizeof(struct LERenderComponent));
        }
        
        if (data->component_mask & Component_Script) {
            AddLEComponent(&level->entity_table, &level->components, handle, Component_Script);
            int idx = entity->component_indices[2];
            memcpy(&level->components.scripts[idx], &data->script, sizeof(struct ScriptComponent));
            // Note: script instances and their data pointers are not preserved (scripts must reinitialize)
            // The instances array will be restored, but script_data pointers will be NULL
        }
        
        if (data->component_mask & Component_Collider) {
            AddLEComponent(&level->entity_table, &level->components, handle, Component_Collider);
            int idx = entity->component_indices[3];
            memcpy(&level->components.colliders[idx], &data->collider, sizeof(struct ColliderComponent));
        }
    }
    
    LOG_SYSTEM("WorldGraph: Restored %d persistent entities\n", g_world_graph.persistent_count);
}

void ClearPersistentEntities(void) {
    memset(g_world_graph.persistent_entities, 0, sizeof(g_world_graph.persistent_entities));
    g_world_graph.persistent_count = 0;
}

int IsEntityPersistent(struct LEEntityTable* table, struct LEEntityHandle handle) {
    struct LEEntity* entity = GetLEEntity(table, handle);
    return entity && entity->persistent;
}

int GetPersistentEntityCount(void) {
    return g_world_graph.persistent_count;
}

// ============================================================================
// Spawn Points
// ============================================================================

struct LEEntityHandle FindSpawnPoint(struct LevelData* level, const char* spawn_tag) {
    if (!level || !spawn_tag) {
        return InvalidLEEntityHandle();
    }
    
    struct LEEntityTable* table = &level->entity_table;
    struct ComponentArrays* components = &level->components;
    
    for (int i = 0; i < table->entity_count; i++) {
        struct LEEntity* entity = &table->entities[i];
        if (!entity->active) continue;
        if (!(entity->component_mask & Component_SpawnPoint)) continue;
        
        // Get spawn point component index - SpawnPoint is bit 7, so index 7
        int spawn_idx = entity->component_indices[7];
        struct SpawnPointComponent* spawn = &components->spawn_points[spawn_idx];
        
        if (spawn->header.enabled && strcmp(spawn->spawn_tag, spawn_tag) == 0) {
            return MakeLEEntityHandle(entity->index, entity->generation);
        }
    }
    
    return InvalidLEEntityHandle();
}

int GetSpawnPointPosition(struct LevelData* level, const char* spawn_tag, float out_pos[3]) {
    struct LEEntityHandle handle = FindSpawnPoint(level, spawn_tag);
    if (!IsValidLEHandle(&level->entity_table, handle)) {
        return 0;
    }
    
    struct TransformComponent* transform = GetLETransform(&level->entity_table, 
                                                          &level->components, handle);
    if (!transform) {
        return 0;
    }
    
    out_pos[0] = transform->position[0];
    out_pos[1] = transform->position[1];
    out_pos[2] = transform->position[2];
    return 1;
}

// ============================================================================
// World Graph Serialization
// ============================================================================

int SaveWorldGraph(const char* path) {
    cJSON* root = cJSON_CreateObject();
    if (!root) return 0;
    
    // Save start level
    cJSON_AddStringToObject(root, "start_level", g_world_graph.start_level_id);
    
    // Save levels array
    cJSON* levels = cJSON_CreateArray();
    for (int i = 0; i < g_world_graph.level_count; i++) {
        struct WorldLevelNode* node = &g_world_graph.levels[i];
        cJSON* level = cJSON_CreateObject();
        cJSON_AddStringToObject(level, "id", node->id);
        cJSON_AddStringToObject(level, "file", node->file_path);
        cJSON_AddStringToObject(level, "name", node->display_name);
        cJSON_AddItemToArray(levels, level);
    }
    cJSON_AddItemToObject(root, "levels", levels);
    
    // Write to file
    char* json_str = cJSON_Print(root);
    cJSON_Delete(root);
    
    if (!json_str) return 0;
    
    FILE* file = fopen(path, "w");
    if (!file) {
        free(json_str);
        return 0;
    }
    
    fprintf(file, "%s", json_str);
    fclose(file);
    free(json_str);
    
    LOG_SYSTEM("WorldGraph: Saved to '%s'\n", path);
    return 1;
}

int LoadWorldGraph(const char* path) {
    FILE* file = fopen(path, "r");
    if (!file) {
        fprintf(stderr, "WorldGraph: Failed to open '%s'\n", path);
        return 0;
    }
    
    // Read file contents
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    char* buffer = (char*)malloc(size + 1);
    if (!buffer) {
        fclose(file);
        return 0;
    }
    
    size_t bytes_read = fread(buffer, 1, size, file);
    buffer[bytes_read] = '\0';
    fclose(file);
    
    // Parse JSON
    cJSON* root = cJSON_Parse(buffer);
    free(buffer);
    
    if (!root) {
        fprintf(stderr, "WorldGraph: JSON parse error\n");
        return 0;
    }
    
    // Clear existing data
    ClearWorldGraph();
    
    // Load start level
    cJSON* start = cJSON_GetObjectItem(root, "start_level");
    if (start && cJSON_IsString(start)) {
        SetStartLevel(start->valuestring);
    }
    
    // Load levels
    cJSON* levels = cJSON_GetObjectItem(root, "levels");
    if (levels && cJSON_IsArray(levels)) {
        cJSON* level = NULL;
        cJSON_ArrayForEach(level, levels) {
            cJSON* id = cJSON_GetObjectItem(level, "id");
            cJSON* file_path = cJSON_GetObjectItem(level, "file");
            cJSON* name = cJSON_GetObjectItem(level, "name");
            
            if (id && cJSON_IsString(id) && 
                file_path && cJSON_IsString(file_path)) {
                const char* display_name = (name && cJSON_IsString(name)) ? name->valuestring : id->valuestring;
                RegisterWorldLevel(id->valuestring, file_path->valuestring, display_name);
            }
        }
    }
    
    cJSON_Delete(root);
    LOG_SYSTEM("WorldGraph: Loaded from '%s' (%d levels)\n", path, g_world_graph.level_count);
    return 1;
}
