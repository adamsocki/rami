#include "undo_redo.h"
#include "editor_state.h"
#include "../core/entity_hierarchy.h"
#include "../log.h"
#include <string.h>
#include <stdio.h>

// Global undo/redo state
struct UndoRedoState g_undo_redo;

// ============================================================================
// Helper Functions
// ============================================================================

static void save_transform_data(struct LevelData* level, int entity_id, struct UndoTransformData* data) {
    struct LEEntityHandle handle = GetLEEntityHandleById(&level->entity_table, entity_id);
    struct TransformComponent* transform = GetLETransform(&level->entity_table, &level->components, handle);
    
    if (transform) {
        memcpy(data->position, transform->position, sizeof(float) * 3);
        memcpy(data->rotation, transform->rotation, sizeof(float) * 3);
        memcpy(data->scale, transform->scale, sizeof(float) * 3);
    }
}

static void restore_transform_data(struct LevelData* level, int entity_id, struct UndoTransformData* data) {
    struct LEEntityHandle handle = GetLEEntityHandleById(&level->entity_table, entity_id);
    struct TransformComponent* transform = GetLETransform(&level->entity_table, &level->components, handle);
    
    if (transform) {
        memcpy(transform->position, data->position, sizeof(float) * 3);
        memcpy(transform->rotation, data->rotation, sizeof(float) * 3);
        memcpy(transform->scale, data->scale, sizeof(float) * 3);
    }
}

static void save_entity_data(struct LevelData* level, struct LEEntityHandle handle, struct UndoEntityData* data) {
    struct LEEntity* entity = GetLEEntity(&level->entity_table, handle);
    if (!entity) return;
    
    strncpy(data->name, entity->name, ENTITY_NAME_LEN);
    strncpy(data->tag, entity->tag, ENTITY_TAG_LEN);
    data->role = entity->role;
    data->component_mask = entity->component_mask;
    data->persistent = entity->persistent;
    
    // Save component data
    if (entity->component_mask & Component_Transform) {
        struct TransformComponent* t = GetLETransform(&level->entity_table, &level->components, handle);
        if (t) memcpy(&data->transform, t, sizeof(struct TransformComponent));
    }
    
    if (entity->component_mask & Component_Render) {
        struct LERenderComponent* r = GetLERender(&level->entity_table, &level->components, handle);
        if (r) memcpy(&data->render, r, sizeof(struct LERenderComponent));
    }
    
    if (entity->component_mask & Component_Script) {
        struct ScriptComponent* s = GetLEScript(&level->entity_table, &level->components, handle);
        if (s) {
            memcpy(&data->script, s, sizeof(struct ScriptComponent));
            // Note: script instances and their data pointers are not preserved (scripts must reinitialize)
            // The instances array will be restored, but script_data pointers will be NULL
        }
    }
    
    if (entity->component_mask & Component_Collider) {
        struct ColliderComponent* c = GetLECollider(&level->entity_table, &level->components, handle);
        if (c) memcpy(&data->collider, c, sizeof(struct ColliderComponent));
    }
    
    if (entity->component_mask & Component_Camera) {
        struct CameraComponent* cam = GetLECamera(&level->entity_table, &level->components, handle);
        if (cam) memcpy(&data->camera, cam, sizeof(struct CameraComponent));
    }
}

static void push_action(struct UndoAction* action) {
    // Clear any redo actions when pushing new action
    g_undo_redo.redo_count = 0;
    
    // Copy action to stack
    memcpy(&g_undo_redo.undo_stack[g_undo_redo.undo_index], action, sizeof(struct UndoAction));
    g_undo_redo.undo_stack[g_undo_redo.undo_index].valid = 1;
    
    // Move index forward
    g_undo_redo.undo_index = (g_undo_redo.undo_index + 1) % MAX_UNDO_STACK;
    
    // Update count
    if (g_undo_redo.undo_count < MAX_UNDO_STACK) {
        g_undo_redo.undo_count++;
    }
}

// ============================================================================
// Initialization
// ============================================================================

void InitUndoRedo(void) {
    memset(&g_undo_redo, 0, sizeof(struct UndoRedoState));
    g_undo_redo.initialized = 1;
    LOG_SYSTEM("Undo/Redo system initialized\n");
}

void ClearUndoRedo(void) {
    memset(&g_undo_redo, 0, sizeof(struct UndoRedoState));
}

void SetUndoRedoLevel(struct LevelData* level) {
    g_undo_redo.level = level;
}

// ============================================================================
// Recording Actions
// ============================================================================

void BeginUndoTransform(struct LEEntityHandle* handles, int count) {
    if (!g_undo_redo.initialized || !g_undo_redo.level) return;
    if (count <= 0 || count > MAX_AFFECTED_ENTITIES) return;
    
    memset(&g_undo_redo.pending, 0, sizeof(struct UndoAction));
    g_undo_redo.pending.type = UndoAction_Transform;
    g_undo_redo.pending.entity_count = count;
    
    for (int i = 0; i < count; i++) {
        struct LEEntity* entity = GetLEEntity(&g_undo_redo.level->entity_table, handles[i]);
        if (entity) {
            g_undo_redo.pending.entity_ids[i] = entity->id;
            save_transform_data(g_undo_redo.level, entity->id,
                               &g_undo_redo.pending.before.transforms[i]);
        }
    }
    
    g_undo_redo.has_pending = 1;
}

void EndUndoTransform(void) {
    if (!g_undo_redo.initialized || !g_undo_redo.level) return;
    if (!g_undo_redo.has_pending) return;
    if (g_undo_redo.pending.type != UndoAction_Transform) return;
    
    // Save after state
    for (int i = 0; i < g_undo_redo.pending.entity_count; i++) {
        save_transform_data(g_undo_redo.level, g_undo_redo.pending.entity_ids[i],
                           &g_undo_redo.pending.after.transforms[i]);
    }
    
    // Check if anything actually changed
    int changed = 0;
    for (int i = 0; i < g_undo_redo.pending.entity_count && !changed; i++) {
        struct UndoTransformData* before = &g_undo_redo.pending.before.transforms[i];
        struct UndoTransformData* after = &g_undo_redo.pending.after.transforms[i];
        
        for (int j = 0; j < 3; j++) {
            if (before->position[j] != after->position[j] ||
                before->rotation[j] != after->rotation[j] ||
                before->scale[j] != after->scale[j]) {
                changed = 1;
                break;
            }
        }
    }
    
    if (changed) {
        push_action(&g_undo_redo.pending);
        LOG_SYSTEM("Recorded transform change (%d entities)\n", g_undo_redo.pending.entity_count);
    }
    
    g_undo_redo.has_pending = 0;
}

void RecordCreateEntity(struct LEEntityHandle handle) {
    if (!g_undo_redo.initialized || !g_undo_redo.level) return;
    
    struct UndoAction action;
    memset(&action, 0, sizeof(struct UndoAction));

    struct LEEntity* entity = GetLEEntity(&g_undo_redo.level->entity_table, handle);
    if (!entity) return;

    action.type = UndoAction_CreateEntity;
    action.entity_ids[0] = entity->id;
    action.entity_count = 1;

    // Save entity data in "after" (since it was created)
    save_entity_data(g_undo_redo.level, handle, &action.after.entity_data);

    push_action(&action);
    LOG_SYSTEM("Recorded entity creation: %d\n", entity->id);
}

void RecordDeleteEntity(struct LEEntityHandle handle) {
    if (!g_undo_redo.initialized || !g_undo_redo.level) return;

    struct LEEntity* entity = GetLEEntity(&g_undo_redo.level->entity_table, handle);
    if (!entity) return;

    struct UndoAction action;
    memset(&action, 0, sizeof(struct UndoAction));

    action.type = UndoAction_DeleteEntity;
    action.entity_ids[0] = entity->id;
    action.entity_count = 1;

    // Save entity data in "before" (before deletion)
    save_entity_data(g_undo_redo.level, handle, &action.before.entity_data);

    push_action(&action);
    LOG_SYSTEM("Recorded entity deletion: %d\n", entity->id);
}

void RecordAddComponent(struct LEEntityHandle handle, enum ComponentType type) {
    if (!g_undo_redo.initialized || !g_undo_redo.level) return;

    struct LEEntity* entity = GetLEEntity(&g_undo_redo.level->entity_table, handle);
    if (!entity) return;

    struct UndoAction action;
    memset(&action, 0, sizeof(struct UndoAction));

    action.type = UndoAction_AddComponent;
    action.entity_ids[0] = entity->id;
    action.entity_count = 1;
    action.after.component_type = type;

    push_action(&action);
    LOG_SYSTEM("Recorded component add: %d on entity %d\n", type, entity->id);
}

void RecordRemoveComponent(struct LEEntityHandle handle, enum ComponentType type) {
    if (!g_undo_redo.initialized || !g_undo_redo.level) return;

    struct LEEntity* entity = GetLEEntity(&g_undo_redo.level->entity_table, handle);
    if (!entity) return;

    struct UndoAction action;
    memset(&action, 0, sizeof(struct UndoAction));

    action.type = UndoAction_RemoveComponent;
    action.entity_ids[0] = entity->id;
    action.entity_count = 1;
    action.before.component_type = type;

    push_action(&action);
    LOG_SYSTEM("Recorded component remove: %d on entity %d\n", type, entity->id);
}

void RecordReparentEntity(struct LEEntityHandle child, struct LEEntityHandle new_parent) {
    if (!g_undo_redo.initialized || !g_undo_redo.level) return;

    struct LEEntity* child_entity = GetLEEntity(&g_undo_redo.level->entity_table, child);
    if (!child_entity) return;

    struct UndoAction action;
    memset(&action, 0, sizeof(struct UndoAction));

    action.type = UndoAction_Reparent;
    action.entity_ids[0] = child_entity->id;
    action.entity_count = 1;

    // Store current (old) parent
    struct LEEntityHandle old_parent = GetEntityParent(&g_undo_redo.level->entity_table, child);
    if (IsValidLEHandle(&g_undo_redo.level->entity_table, old_parent)) {
        struct LEEntity* old_parent_entity = GetLEEntity(&g_undo_redo.level->entity_table, old_parent);
        action.before.reparent_data.old_parent_id = old_parent_entity ? old_parent_entity->id : -1;
    } else {
        action.before.reparent_data.old_parent_id = -1;
    }

    // Store new parent
    if (IsValidLEHandle(&g_undo_redo.level->entity_table, new_parent)) {
        struct LEEntity* new_parent_entity = GetLEEntity(&g_undo_redo.level->entity_table, new_parent);
        action.after.reparent_data.new_parent_id = new_parent_entity ? new_parent_entity->id : -1;
    } else {
        action.after.reparent_data.new_parent_id = -1;
    }

    // Store current local transform (before reparenting)
    struct TransformComponent* transform = GetLETransform(&g_undo_redo.level->entity_table,
                                                          &g_undo_redo.level->components, child);
    if (transform) {
        memcpy(&action.before.reparent_data.old_local_transform[0], transform->position, sizeof(float) * 3);
        memcpy(&action.before.reparent_data.old_local_transform[3], transform->rotation, sizeof(float) * 3);
        memcpy(&action.before.reparent_data.old_local_transform[6], transform->scale, sizeof(float) * 3);
    }

    // After reparenting, the new local transform will be captured by SetEntityParent
    // We'll update it in the actual reparenting code after the operation

    push_action(&action);
    LOG_SYSTEM("Recorded reparent: entity %d from parent %d to parent %d\n",
               child_entity->id, action.before.reparent_data.old_parent_id,
               action.after.reparent_data.new_parent_id);
}

// ============================================================================
// Undo/Redo Execution
// ============================================================================

int Undo(void) {
    if (!g_undo_redo.initialized || !g_undo_redo.level) return 0;
    if (g_undo_redo.undo_count <= 0) return 0;
    
    // Get the action to undo
    int index = (g_undo_redo.undo_index - 1 + MAX_UNDO_STACK) % MAX_UNDO_STACK;
    struct UndoAction* action = &g_undo_redo.undo_stack[index];
    
    if (!action->valid) return 0;
    
    switch (action->type) {
        case UndoAction_Transform:
            // Restore before transforms
            for (int i = 0; i < action->entity_count; i++) {
                restore_transform_data(g_undo_redo.level, action->entity_ids[i],
                                       &action->before.transforms[i]);
            }
            LOG_SYSTEM("Undo: Transform restored (%d entities)\n", action->entity_count);
            break;
            
        case UndoAction_CreateEntity:
            // Delete the created entity
            {
                struct LEEntityHandle handle = GetLEEntityHandleById(&g_undo_redo.level->entity_table,
                                                                     action->entity_ids[0]);
                if (IsValidLEHandle(&g_undo_redo.level->entity_table, handle)) {
                    DestroyLEEntity(&g_undo_redo.level->entity_table, handle);
                }
                DeselectAll();
            }
            LOG_SYSTEM("Undo: Entity creation reverted\n");
            break;
            
        case UndoAction_DeleteEntity:
            // Recreate the deleted entity
            {
                struct UndoEntityData* data = &action->before.entity_data;
                struct LEEntityHandle handle = CreateLEEntity(&g_undo_redo.level->entity_table,
                                                              data->role, data->name);
                if (IsValidLEHandle(&g_undo_redo.level->entity_table, handle)) {
                    struct LEEntity* entity = GetLEEntity(&g_undo_redo.level->entity_table, handle);
                    if (entity) {
                        strncpy(entity->tag, data->tag, ENTITY_TAG_LEN);
                        entity->persistent = data->persistent;
                        
                        // Restore components
                        if (data->component_mask & Component_Render) {
                            AddLEComponent(&g_undo_redo.level->entity_table, 
                                          &g_undo_redo.level->components, handle, Component_Render);
                            struct LERenderComponent* r = GetLERender(&g_undo_redo.level->entity_table,
                                                                     &g_undo_redo.level->components, handle);
                            if (r) memcpy(r, &data->render, sizeof(struct LERenderComponent));
                        }
                        
                        if (data->component_mask & Component_Collider) {
                            AddLEComponent(&g_undo_redo.level->entity_table,
                                          &g_undo_redo.level->components, handle, Component_Collider);
                            struct ColliderComponent* c = GetLECollider(&g_undo_redo.level->entity_table,
                                                                       &g_undo_redo.level->components, handle);
                            if (c) memcpy(c, &data->collider, sizeof(struct ColliderComponent));
                        }
                        
                        if (data->component_mask & Component_Script) {
                            AddLEComponent(&g_undo_redo.level->entity_table,
                                          &g_undo_redo.level->components, handle, Component_Script);
                            struct ScriptComponent* s = GetLEScript(&g_undo_redo.level->entity_table,
                                                                   &g_undo_redo.level->components, handle);
                            if (s) {
                                memcpy(s, &data->script, sizeof(struct ScriptComponent));
                                // Note: script instances and their data pointers are not preserved (scripts must reinitialize)
                                // The instances array will be restored, but script_data pointers will be NULL
                            }
                        }
                        
                        // Restore transform
                        struct TransformComponent* t = GetLETransform(&g_undo_redo.level->entity_table,
                                                                     &g_undo_redo.level->components, handle);
                        if (t) memcpy(t, &data->transform, sizeof(struct TransformComponent));
                    }
                }
            }
            LOG_SYSTEM("Undo: Entity deletion reverted\n");
            break;
            
        case UndoAction_AddComponent:
            // Remove the added component
            {
                struct LEEntityHandle handle = GetLEEntityHandleById(&g_undo_redo.level->entity_table,
                                                                     action->entity_ids[0]);
                RemoveLEComponent(&g_undo_redo.level->entity_table, &g_undo_redo.level->components,
                                  handle, action->after.component_type);
            }
            LOG_SYSTEM("Undo: Component add reverted\n");
            break;
            
        case UndoAction_RemoveComponent:
            // Add the removed component back
            {
                struct LEEntityHandle handle = GetLEEntityHandleById(&g_undo_redo.level->entity_table,
                                                                     action->entity_ids[0]);
                AddLEComponent(&g_undo_redo.level->entity_table, &g_undo_redo.level->components,
                              handle, action->before.component_type);
            }
            LOG_SYSTEM("Undo: Component remove reverted\n");
            break;

        case UndoAction_Reparent:
            // Restore old parent relationship
            {
                struct LEEntityHandle child_handle = GetLEEntityHandleById(&g_undo_redo.level->entity_table,
                                                                           action->entity_ids[0]);
                if (IsValidLEHandle(&g_undo_redo.level->entity_table, child_handle)) {
                        if (action->before.reparent_data.old_parent_id >= 0) {
                            // Restore old parent
                            struct LEEntityHandle old_parent = GetLEEntityHandleById(&g_undo_redo.level->entity_table,
                                                                                     action->before.reparent_data.old_parent_id);
                            if (IsValidLEHandle(&g_undo_redo.level->entity_table, old_parent)) {
                                SetEntityParentDirect(&g_undo_redo.level->entity_table, child_handle, old_parent);
                                EnsureHierarchyComponentsForHandleChain(g_undo_redo.level, child_handle);
                            }
                        } else {
                            // Clear parent (make root level)
                            ClearEntityParent(g_undo_redo.level, child_handle);
                        }

                    // Restore old local transform
                    struct TransformComponent* transform = GetLETransform(&g_undo_redo.level->entity_table,
                                                                          &g_undo_redo.level->components, child_handle);
                    if (transform) {
                        memcpy(transform->position, &action->before.reparent_data.old_local_transform[0], sizeof(float) * 3);
                        memcpy(transform->rotation, &action->before.reparent_data.old_local_transform[3], sizeof(float) * 3);
                        memcpy(transform->scale, &action->before.reparent_data.old_local_transform[6], sizeof(float) * 3);
                        PropagateTransformDirty(g_undo_redo.level, child_handle);
                    }
                }
            }
            LOG_SYSTEM("Undo: Reparent reverted\n");
            break;

        default:
            return 0;
    }
    
    // Update stack pointers
    g_undo_redo.undo_index = index;
    g_undo_redo.undo_count--;
    g_undo_redo.redo_count++;
    
    MarkLevelDirty();
    return 1;
}

int Redo(void) {
    if (!g_undo_redo.initialized || !g_undo_redo.level) return 0;
    if (g_undo_redo.redo_count <= 0) return 0;
    
    // Get the action to redo
    struct UndoAction* action = &g_undo_redo.undo_stack[g_undo_redo.undo_index];
    
    if (!action->valid) return 0;
    
    switch (action->type) {
        case UndoAction_Transform:
            // Restore after transforms
            for (int i = 0; i < action->entity_count; i++) {
                restore_transform_data(g_undo_redo.level, action->entity_ids[i],
                                       &action->after.transforms[i]);
            }
            LOG_SYSTEM("Redo: Transform restored (%d entities)\n", action->entity_count);
            break;
            
        case UndoAction_CreateEntity:
            // Recreate the entity
            {
                struct UndoEntityData* data = &action->after.entity_data;
                struct LEEntityHandle handle = CreateLEEntity(&g_undo_redo.level->entity_table,
                                                              data->role, data->name);
                if (IsValidLEHandle(&g_undo_redo.level->entity_table, handle)) {
                    struct LEEntity* entity = GetLEEntity(&g_undo_redo.level->entity_table, handle);
                    if (entity) {
                        strncpy(entity->tag, data->tag, ENTITY_TAG_LEN);
                        entity->persistent = data->persistent;
                    }
                }
            }
            LOG_SYSTEM("Redo: Entity creation restored\n");
            break;
            
        case UndoAction_DeleteEntity:
            // Delete the entity again
            {
                struct LEEntityHandle handle = GetLEEntityHandleById(&g_undo_redo.level->entity_table,
                                                                     action->entity_ids[0]);
                if (IsValidLEHandle(&g_undo_redo.level->entity_table, handle)) {
                    DestroyLEEntity(&g_undo_redo.level->entity_table, handle);
                }
                DeselectAll();
            }
            LOG_SYSTEM("Redo: Entity deletion restored\n");
            break;
            
        case UndoAction_AddComponent:
            // Add the component again
            {
                struct LEEntityHandle handle = GetLEEntityHandleById(&g_undo_redo.level->entity_table,
                                                                     action->entity_ids[0]);
                AddLEComponent(&g_undo_redo.level->entity_table, &g_undo_redo.level->components,
                              handle, action->after.component_type);
            }
            LOG_SYSTEM("Redo: Component add restored\n");
            break;
            
        case UndoAction_RemoveComponent:
            // Remove the component again
            {
                struct LEEntityHandle handle = GetLEEntityHandleById(&g_undo_redo.level->entity_table,
                                                                     action->entity_ids[0]);
                RemoveLEComponent(&g_undo_redo.level->entity_table, &g_undo_redo.level->components,
                                  handle, action->before.component_type);
            }
            LOG_SYSTEM("Redo: Component remove restored\n");
            break;

        case UndoAction_Reparent:
            // Restore new parent relationship
            {
                struct LEEntityHandle child_handle = GetLEEntityHandleById(&g_undo_redo.level->entity_table,
                                                                           action->entity_ids[0]);
                if (IsValidLEHandle(&g_undo_redo.level->entity_table, child_handle)) {
                        if (action->after.reparent_data.new_parent_id >= 0) {
                            // Set new parent
                            struct LEEntityHandle new_parent = GetLEEntityHandleById(&g_undo_redo.level->entity_table,
                                                                                     action->after.reparent_data.new_parent_id);
                            if (IsValidLEHandle(&g_undo_redo.level->entity_table, new_parent)) {
                                SetEntityParentDirect(&g_undo_redo.level->entity_table, child_handle, new_parent);
                                EnsureHierarchyComponentsForHandleChain(g_undo_redo.level, child_handle);
                            }
                        } else {
                        // Clear parent (make root level)
                        ClearEntityParent(g_undo_redo.level, child_handle);
                    }

                    // Restore new local transform
                    struct TransformComponent* transform = GetLETransform(&g_undo_redo.level->entity_table,
                                                                          &g_undo_redo.level->components, child_handle);
                    if (transform) {
                        memcpy(transform->position, &action->after.reparent_data.new_local_transform[0], sizeof(float) * 3);
                        memcpy(transform->rotation, &action->after.reparent_data.new_local_transform[3], sizeof(float) * 3);
                        memcpy(transform->scale, &action->after.reparent_data.new_local_transform[6], sizeof(float) * 3);
                        PropagateTransformDirty(g_undo_redo.level, child_handle);
                    }
                }
            }
            LOG_SYSTEM("Redo: Reparent restored\n");
            break;

        default:
            return 0;
    }
    
    // Update stack pointers
    g_undo_redo.undo_index = (g_undo_redo.undo_index + 1) % MAX_UNDO_STACK;
    g_undo_redo.undo_count++;
    g_undo_redo.redo_count--;
    
    MarkLevelDirty();
    return 1;
}

int CanUndo(void) {
    return g_undo_redo.undo_count > 0;
}

int CanRedo(void) {
    return g_undo_redo.redo_count > 0;
}

int GetUndoCount(void) {
    return g_undo_redo.undo_count;
}

int GetRedoCount(void) {
    return g_undo_redo.redo_count;
}

void ClearUndoHistory(void) {
    for (int i = 0; i < MAX_UNDO_STACK; i++) {
        g_undo_redo.undo_stack[i].valid = 0;
    }
    g_undo_redo.undo_index = 0;
    g_undo_redo.undo_count = 0;
    g_undo_redo.redo_count = 0;
    g_undo_redo.has_pending = 0;
    
    LOG_SYSTEM("Undo history cleared\n");
}
