#include "entity_hierarchy.h"
#include "../log.h"
#include "../math_util.h"
#include <string.h>
#include <math.h>

// Forward declarations for transform helper functions
static void BuildTransformMatrix(const float pos[3], const float rot[3], const float scale[3], float out_matrix[16]);
static void MultiplyMatrix4x4(const float a[16], const float b[16], float out[16]);
static void DecomposeTransformMatrix(const float matrix[16], float pos[3], float rot[3], float scale[3]);

// ============================================================================
// Parent-Child Relationship Management
// ============================================================================

// Internal helper to remove entity from its current parent's child list
static void RemoveFromParentChildList(struct LEEntityTable* table, struct LEEntity* entity) {
    if (!table || !entity || entity->parent_index == -1) return;

    struct LEEntity* parent = &table->entities[entity->parent_index];

    // Update sibling links
    if (entity->prev_sibling_index != -1) {
        table->entities[entity->prev_sibling_index].next_sibling_index = entity->next_sibling_index;
    }
    if (entity->next_sibling_index != -1) {
        table->entities[entity->next_sibling_index].prev_sibling_index = entity->prev_sibling_index;
    }

    // Update parent's first_child if this was it
    if (parent->first_child_index == entity->index) {
        parent->first_child_index = entity->next_sibling_index;
    }

    parent->child_count--;
}

// Internal helper to insert entity into parent's child list (at head)
static void InsertIntoParentChildList(struct LEEntityTable* table, struct LEEntity* child, struct LEEntity* parent) {
    if (!table || !child || !parent) return;

    // Insert at head of parent's child list
    child->prev_sibling_index = -1;
    child->next_sibling_index = parent->first_child_index;

    if (parent->first_child_index != -1) {
        table->entities[parent->first_child_index].prev_sibling_index = child->index;
    }

    parent->first_child_index = child->index;
    parent->child_count++;
}

// Update hierarchy depth for entity and all descendants
static void UpdateHierarchyDepth(struct LEEntityTable* table, int entity_index, int depth) {
    if (!table || entity_index < 0 || entity_index >= MAX_LE_ENTITIES) return;

    struct LEEntity* entity = &table->entities[entity_index];
    if (entity->id == 0) return;

    entity->hierarchy_depth = depth;

    // Recursively update all children
    int child_index = entity->first_child_index;
    while (child_index != -1) {
        struct LEEntity* child = &table->entities[child_index];
        UpdateHierarchyDepth(table, child_index, depth + 1);
        child_index = child->next_sibling_index;
    }
}

int SetEntityParent(struct LevelData* level, struct LEEntityHandle child_handle, struct LEEntityHandle parent_handle) {
    if (!level) return 0;

    struct LEEntity* child = GetLEEntity(&level->entity_table, child_handle);
    if (!child) {
        LOG_ERROR("SetEntityParent: Invalid child handle\n");
        return 0;
    }

    struct LEEntity* parent = GetLEEntity(&level->entity_table, parent_handle);
    if (!parent) {
        LOG_ERROR("SetEntityParent: Invalid parent handle\n");
        return 0;
    }

    // Prevent self-parenting
    if (child_handle.index == parent_handle.index) {
        LOG_ERROR("SetEntityParent: Cannot parent entity to itself\n");
        return 0;
    }

    // Prevent circular references (check if child is ancestor of parent)
    if (IsEntityAncestor(&level->entity_table, child_handle, parent_handle)) {
        LOG_ERROR("SetEntityParent: Circular reference detected\n");
        return 0;
    }

    // Store current world transform
    struct TransformComponent* child_transform = GetLETransform(&level->entity_table, &level->components, child_handle);
    struct HierarchyComponent* child_hier = GetLEHierarchy(&level->entity_table, &level->components, child_handle);

    float saved_world_pos[3] = {0, 0, 0};
    float saved_world_rot[3] = {0, 0, 0};
    float saved_world_scale[3] = {1, 1, 1};

    if (child_hier && !child_hier->dirty) {
        memcpy(saved_world_pos, child_hier->world_position, sizeof(float) * 3);
        memcpy(saved_world_rot, child_hier->world_rotation, sizeof(float) * 3);
        memcpy(saved_world_scale, child_hier->world_scale, sizeof(float) * 3);
    } else if (child_transform) {
        memcpy(saved_world_pos, child_transform->position, sizeof(float) * 3);
        memcpy(saved_world_rot, child_transform->rotation, sizeof(float) * 3);
        memcpy(saved_world_scale, child_transform->scale, sizeof(float) * 3);
    }

    // Remove from old parent if exists
    if (child->parent_index != -1) {
        RemoveFromParentChildList(&level->entity_table, child);
    }

    // Set new parent
    child->parent_index = parent->index;
    child->parent_generation = parent->generation;

    // Insert into new parent's child list
    InsertIntoParentChildList(&level->entity_table, child, parent);

    // Update hierarchy depth
    UpdateHierarchyDepth(&level->entity_table, child->index, parent->hierarchy_depth + 1);

    // Ensure hierarchy components exist for the child/ancestor chain
    EnsureHierarchyComponentsForHandleChain(level, child_handle);

    // Convert world transform back to local (preserve visual position)
    struct HierarchyComponent* parent_hier = GetLEHierarchy(&level->entity_table, &level->components, parent_handle);
    struct TransformComponent* parent_transform = GetLETransform(&level->entity_table, &level->components, parent_handle);

    // Get/compute parent's world matrix
    float parent_world_matrix[16];
    if (parent_hier && !parent_hier->dirty) {
        // Use cached world matrix
        memcpy(parent_world_matrix, parent_hier->world_matrix, sizeof(float) * 16);
    } else if (parent_hier && parent_hier->dirty) {
        // Update parent first to get current world matrix
        UpdateWorldTransform(level, parent_handle);
        memcpy(parent_world_matrix, parent_hier->world_matrix, sizeof(float) * 16);
    } else if (parent_transform) {
        // Parent has no hierarchy component yet - build from local transform
        BuildTransformMatrix(parent_transform->position, parent_transform->rotation,
                            parent_transform->scale, parent_world_matrix);
    } else {
        // Parent has no transform - use identity (rare edge case)
        float identity[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
        memcpy(parent_world_matrix, identity, sizeof(float) * 16);
    }

    // Invert parent's world matrix
    float parent_inverse[16];
    if (!Mat4Inverse(parent_world_matrix, parent_inverse)) {
        // Singular matrix (e.g., parent has zero scale) - cannot convert properly
        LOG_ERROR("SetEntityParent: Parent has singular world matrix, cannot preserve world transform\n");
        // Fall back to marking dirty (visual will jump but won't crash)
        child_hier = GetLEHierarchy(&level->entity_table, &level->components, child_handle);
        if (child_hier) {
            child_hier->dirty = 1;
        }
        PropagateTransformDirty(level, child_handle);
        return 1;
    }

    // Build world matrix from saved world transform
    float saved_world_matrix[16];
    BuildTransformMatrix(saved_world_pos, saved_world_rot, saved_world_scale, saved_world_matrix);

    // Compute new local matrix: local = parent_inverse * world
    float new_local_matrix[16];
    MultiplyMatrix4x4(parent_inverse, saved_world_matrix, new_local_matrix);

    // Decompose to local transform components
    float new_local_pos[3], new_local_rot[3], new_local_scale[3];
    DecomposeTransformMatrix(new_local_matrix, new_local_pos, new_local_rot, new_local_scale);

    // Update child's local transform to preserve world position
    if (child_transform) {
        memcpy(child_transform->position, new_local_pos, sizeof(float) * 3);
        memcpy(child_transform->rotation, new_local_rot, sizeof(float) * 3);
        memcpy(child_transform->scale, new_local_scale, sizeof(float) * 3);
    }

    // Mark hierarchy dirty (still needed for descendants and world matrix cache update)
    child_hier = GetLEHierarchy(&level->entity_table, &level->components, child_handle);
    if (child_hier) {
        child_hier->dirty = 1;
    }

    PropagateTransformDirty(level, child_handle);

    LOG_SYSTEM("SetEntityParent: %s -> %s\n", child->name, parent->name);
    return 1;
}

void SetEntityParentDirect(struct LEEntityTable* table, struct LEEntityHandle child_handle, struct LEEntityHandle parent_handle) {
    if (!table) return;

    struct LEEntity* child = GetLEEntity(table, child_handle);
    struct LEEntity* parent = GetLEEntity(table, parent_handle);

    if (!child || !parent) return;
    if (child_handle.index == parent_handle.index) return;
    if (IsEntityAncestor(table, child_handle, parent_handle)) return;

    // Remove from old parent if exists
    if (child->parent_index != -1) {
        RemoveFromParentChildList(table, child);
    }

    // Set new parent
    child->parent_index = parent->index;
    child->parent_generation = parent->generation;

    // Insert into new parent's child list
    InsertIntoParentChildList(table, child, parent);

    // Update hierarchy depth
    UpdateHierarchyDepth(table, child->index, parent->hierarchy_depth + 1);
}

void ClearEntityParent(struct LevelData* level, struct LEEntityHandle child_handle) {
    if (!level) return;

    struct LEEntity* child = GetLEEntity(&level->entity_table, child_handle);
    if (!child || child->parent_index == -1) return;

    // Store current world transform
    struct HierarchyComponent* child_hier = GetLEHierarchy(&level->entity_table, &level->components, child_handle);
    struct TransformComponent* child_transform = GetLETransform(&level->entity_table, &level->components, child_handle);

    // Remove from parent's child list
    RemoveFromParentChildList(&level->entity_table, child);

    // Clear parent reference
    child->parent_index = -1;
    child->parent_generation = 0;
    child->next_sibling_index = -1;
    child->prev_sibling_index = -1;

    // Update hierarchy depth to root
    UpdateHierarchyDepth(&level->entity_table, child->index, 0);

    // Convert world transform to local (now same as world since no parent)
    if (child_hier && !child_hier->dirty && child_transform) {
        memcpy(child_transform->position, child_hier->world_position, sizeof(float) * 3);
        memcpy(child_transform->rotation, child_hier->world_rotation, sizeof(float) * 3);
        memcpy(child_transform->scale, child_hier->world_scale, sizeof(float) * 3);
    }

    PropagateTransformDirty(level, child_handle);

    LOG_SYSTEM("ClearEntityParent: %s\n", child->name);
}

struct LEEntityHandle GetEntityParent(struct LEEntityTable* table, struct LEEntityHandle child) {
    struct LEEntity* entity = GetLEEntity(table, child);
    if (!entity || entity->parent_index == -1) {
        return InvalidLEEntityHandle();
    }

    return MakeLEEntityHandle(entity->parent_index, entity->parent_generation);
}

// ============================================================================
// Hierarchy Traversal
// ============================================================================

struct LEEntityHandle GetFirstChild(struct LEEntityTable* table, struct LEEntityHandle parent) {
    struct LEEntity* entity = GetLEEntity(table, parent);
    if (!entity || entity->first_child_index == -1) {
        return InvalidLEEntityHandle();
    }

    struct LEEntity* child = &table->entities[entity->first_child_index];
    return MakeLEEntityHandle(entity->first_child_index, child->generation);
}

struct LEEntityHandle GetNextSibling(struct LEEntityTable* table, struct LEEntityHandle entity_handle) {
    struct LEEntity* entity = GetLEEntity(table, entity_handle);
    if (!entity || entity->next_sibling_index == -1) {
        return InvalidLEEntityHandle();
    }

    struct LEEntity* sibling = &table->entities[entity->next_sibling_index];
    return MakeLEEntityHandle(entity->next_sibling_index, sibling->generation);
}

struct LEEntityHandle GetPrevSibling(struct LEEntityTable* table, struct LEEntityHandle entity_handle) {
    struct LEEntity* entity = GetLEEntity(table, entity_handle);
    if (!entity || entity->prev_sibling_index == -1) {
        return InvalidLEEntityHandle();
    }

    struct LEEntity* sibling = &table->entities[entity->prev_sibling_index];
    return MakeLEEntityHandle(entity->prev_sibling_index, sibling->generation);
}

// ============================================================================
// Hierarchy Queries
// ============================================================================

int IsEntityAncestor(struct LEEntityTable* table, struct LEEntityHandle ancestor, struct LEEntityHandle descendant) {
    if (!table) return 0;

    struct LEEntity* desc = GetLEEntity(table, descendant);
    if (!desc) return 0;

    // Walk up parent chain
    int current_index = desc->parent_index;
    while (current_index != -1) {
        if (current_index == ancestor.index) {
            return 1;
        }
        current_index = table->entities[current_index].parent_index;
    }

    return 0;
}

int GetHierarchyDepth(struct LEEntityTable* table, struct LEEntityHandle entity) {
    struct LEEntity* ent = GetLEEntity(table, entity);
    if (!ent) return 0;
    return ent->hierarchy_depth;
}

int GetChildCount(struct LEEntityTable* table, struct LEEntityHandle parent) {
    struct LEEntity* ent = GetLEEntity(table, parent);
    if (!ent) return 0;
    return ent->child_count;
}

int CollectDescendants(struct LEEntityTable* table, struct LEEntityHandle parent,
                       struct LEEntityHandle* out_handles, int max_handles) {
    if (!table || !out_handles || max_handles <= 0) return 0;

    struct LEEntity* parent_ent = GetLEEntity(table, parent);
    if (!parent_ent) return 0;

    int count = 0;

    // Stack-based DFS to avoid recursion
    struct LEEntityHandle stack[MAX_LE_ENTITIES];
    int stack_top = 0;

    // Push first child
    if (parent_ent->first_child_index != -1) {
        struct LEEntity* first_child = &table->entities[parent_ent->first_child_index];
        stack[stack_top++] = MakeLEEntityHandle(parent_ent->first_child_index, first_child->generation);
    }

    while (stack_top > 0 && count < max_handles) {
        struct LEEntityHandle current = stack[--stack_top];
        struct LEEntity* current_ent = GetLEEntity(table, current);
        if (!current_ent) continue;

        // Add to output
        out_handles[count++] = current;

        // Push next sibling
        if (current_ent->next_sibling_index != -1) {
            struct LEEntity* sibling = &table->entities[current_ent->next_sibling_index];
            stack[stack_top++] = MakeLEEntityHandle(current_ent->next_sibling_index, sibling->generation);
        }

        // Push first child
        if (current_ent->first_child_index != -1) {
            struct LEEntity* child = &table->entities[current_ent->first_child_index];
            stack[stack_top++] = MakeLEEntityHandle(current_ent->first_child_index, child->generation);
        }
    }

    return count;
}

// ============================================================================
// Transform Updates
// ============================================================================

void PropagateTransformDirty(struct LevelData* level, struct LEEntityHandle handle) {
    if (!level) return;

    struct LEEntity* entity = GetLEEntity(&level->entity_table, handle);
    if (!entity) return;

    // Stack-based DFS to mark all descendants dirty
    struct LEEntityHandle stack[MAX_LE_ENTITIES];
    int stack_top = 0;
    stack[stack_top++] = handle;

    while (stack_top > 0) {
        struct LEEntityHandle current = stack[--stack_top];
        struct LEEntity* current_ent = GetLEEntity(&level->entity_table, current);
        if (!current_ent) continue;

        // Mark hierarchy component dirty if it exists
        struct HierarchyComponent* hier = GetLEHierarchy(&level->entity_table, &level->components, current);
        if (hier) {
            hier->dirty = 1;
        }

        // Push all children onto stack
        int child_index = current_ent->first_child_index;
        while (child_index != -1) {
            struct LEEntity* child = &level->entity_table.entities[child_index];
            stack[stack_top++] = MakeLEEntityHandle(child_index, child->generation);
            child_index = child->next_sibling_index;
        }
    }
}

void EnsureHierarchyComponentsAllocated(struct LevelData* level, struct LEEntityHandle handle) {
    if (!level) return;

    struct LEEntity* entity = GetLEEntity(&level->entity_table, handle);
    if (!entity) return;

    // Ensure this entity has a hierarchy component if it has a parent or children
    if ((entity->parent_index != -1 || entity->first_child_index != -1) &&
        !(entity->component_mask & Component_Hierarchy)) {
        int idx = AllocateHierarchy(&level->components);
        if (idx >= 0) {
            entity->component_mask |= Component_Hierarchy;
            entity->component_indices[10] = idx;  // Component_Hierarchy index
        }
    }

    // Recursively ensure all descendants have hierarchy components
    int child_index = entity->first_child_index;
    while (child_index != -1) {
        struct LEEntity* child = &level->entity_table.entities[child_index];
        struct LEEntityHandle child_handle = MakeLEEntityHandle(child_index, child->generation);
        EnsureHierarchyComponentsAllocated(level, child_handle);
        child_index = child->next_sibling_index;
    }
}

void EnsureHierarchyComponentsForHandleChain(struct LevelData* level, struct LEEntityHandle handle) {
    if (!level) return;

    struct LEEntityHandle current = handle;
    while (IsValidLEHandle(&level->entity_table, current)) {
        EnsureHierarchyComponentsAllocated(level, current);

        struct LEEntity* entity = GetLEEntity(&level->entity_table, current);
        if (!entity || entity->parent_index == -1) {
            break;
        }

        current = MakeLEEntityHandle(entity->parent_index, entity->parent_generation);
    }
}

// Build 4x4 transform matrix from position, rotation (euler), scale
static void BuildTransformMatrix(const float pos[3], const float rot[3], const float scale[3], float out_matrix[16]) {
    // Build transformation matrix: T * Rz * Ry * Rx * S
    float cx = cosf(rot[0]), sx = sinf(rot[0]);
    float cy = cosf(rot[1]), sy = sinf(rot[1]);
    float cz = cosf(rot[2]), sz = sinf(rot[2]);

    // Combined rotation matrix
    out_matrix[0] = cy * cz * scale[0];
    out_matrix[1] = cy * sz * scale[0];
    out_matrix[2] = -sy * scale[0];
    out_matrix[3] = 0.0f;

    out_matrix[4] = (sx * sy * cz - cx * sz) * scale[1];
    out_matrix[5] = (sx * sy * sz + cx * cz) * scale[1];
    out_matrix[6] = sx * cy * scale[1];
    out_matrix[7] = 0.0f;

    out_matrix[8] = (cx * sy * cz + sx * sz) * scale[2];
    out_matrix[9] = (cx * sy * sz - sx * cz) * scale[2];
    out_matrix[10] = cx * cy * scale[2];
    out_matrix[11] = 0.0f;

    out_matrix[12] = pos[0];
    out_matrix[13] = pos[1];
    out_matrix[14] = pos[2];
    out_matrix[15] = 1.0f;
}

// Multiply two 4x4 matrices: out = a * b
static void MultiplyMatrix4x4(const float a[16], const float b[16], float out[16]) {
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            out[row * 4 + col] =
                a[row * 4 + 0] * b[0 * 4 + col] +
                a[row * 4 + 1] * b[1 * 4 + col] +
                a[row * 4 + 2] * b[2 * 4 + col] +
                a[row * 4 + 3] * b[3 * 4 + col];
        }
    }
}

// Decompose matrix into position, rotation (euler), scale (simplified)
static void DecomposeTransformMatrix(const float matrix[16], float pos[3], float rot[3], float scale[3]) {
    // Extract position
    pos[0] = matrix[12];
    pos[1] = matrix[13];
    pos[2] = matrix[14];

    // Extract scale
    scale[0] = sqrtf(matrix[0] * matrix[0] + matrix[1] * matrix[1] + matrix[2] * matrix[2]);
    scale[1] = sqrtf(matrix[4] * matrix[4] + matrix[5] * matrix[5] + matrix[6] * matrix[6]);
    scale[2] = sqrtf(matrix[8] * matrix[8] + matrix[9] * matrix[9] + matrix[10] * matrix[10]);

    // Extract rotation (simplified, assumes no shear)
    float inv_scale_x = (scale[0] != 0.0f) ? 1.0f / scale[0] : 1.0f;
    float inv_scale_y = (scale[1] != 0.0f) ? 1.0f / scale[1] : 1.0f;
    float inv_scale_z = (scale[2] != 0.0f) ? 1.0f / scale[2] : 1.0f;

    float r00 = matrix[0] * inv_scale_x;
    float r10 = matrix[1] * inv_scale_x;
    float r20 = matrix[2] * inv_scale_x;
    float r21 = matrix[6] * inv_scale_y;
    float r22 = matrix[10] * inv_scale_z;

    rot[1] = asinf(-r20);  // Y rotation
    if (cosf(rot[1]) > 0.0001f) {
        rot[0] = atan2f(r21, r22);  // X rotation
        rot[2] = atan2f(r10, r00);  // Z rotation
    } else {
        rot[0] = atan2f(-r21, r22);
        rot[2] = 0.0f;
    }
}

void UpdateWorldTransform(struct LevelData* level, struct LEEntityHandle handle) {
    if (!level) return;

    struct LEEntity* entity = GetLEEntity(&level->entity_table, handle);
    if (!entity) return;

    struct TransformComponent* transform = GetLETransform(&level->entity_table, &level->components, handle);
    if (!transform) return;

    // Get or create hierarchy component
    struct HierarchyComponent* hier = GetLEHierarchy(&level->entity_table, &level->components, handle);
    if (!hier) {
        // Auto-allocate hierarchy component if entity has a parent or children
        if (entity->parent_index != -1 || entity->first_child_index != -1) {
            int idx = AllocateHierarchy(&level->components);
            if (idx >= 0) {
                entity->component_mask |= Component_Hierarchy;
                entity->component_indices[10] = idx;  // Component_Hierarchy index
                hier = &level->components.hierarchies[idx];
            }
        }
    }

    if (!hier) return;
    if (!hier->dirty) return;  // Already up to date

    // Build local matrix
    float local_matrix[16];
    BuildTransformMatrix(transform->position, transform->rotation, transform->scale, local_matrix);

    // If has parent, ensure parent is updated first, then multiply
    if (entity->parent_index != -1) {
        struct LEEntityHandle parent_handle = MakeLEEntityHandle(entity->parent_index, entity->parent_generation);
        struct HierarchyComponent* parent_hier = GetLEHierarchy(&level->entity_table, &level->components, parent_handle);

        if (parent_hier && parent_hier->dirty) {
            UpdateWorldTransform(level, parent_handle);  // Recursive update
        }

        if (parent_hier) {
            MultiplyMatrix4x4(parent_hier->world_matrix, local_matrix, hier->world_matrix);
        } else {
            memcpy(hier->world_matrix, local_matrix, sizeof(float) * 16);
        }
    } else {
        // No parent, world = local
        memcpy(hier->world_matrix, local_matrix, sizeof(float) * 16);
    }

    // Decompose for convenience
    DecomposeTransformMatrix(hier->world_matrix, hier->world_position, hier->world_rotation, hier->world_scale);

    hier->dirty = 0;
}

void UpdateAllDirtyTransforms(struct LevelData* level) {
    if (!level) return;

    // Update all entities with dirty hierarchy components
    for (int i = 0; i < (int)level->components.hierarchies.count; i++) {
        struct HierarchyComponent* hier = &level->components.hierarchies[i];
        if (hier->dirty) {
            // Find entity with this hierarchy component
            for (int j = 0; j < MAX_LE_ENTITIES; j++) {
                struct LEEntity* entity = &level->entity_table.entities[j];
                if (entity->id != 0 && (entity->component_mask & Component_Hierarchy)) {
                    int hier_idx = entity->component_indices[10];  // Component_Hierarchy index
                    if (hier_idx == i) {
                        struct LEEntityHandle handle = MakeLEEntityHandle(entity->index, entity->generation);
                        UpdateWorldTransform(level, handle);
                        break;
                    }
                }
            }
        }
    }
}
