#ifndef ENTITY_HIERARCHY_H
#define ENTITY_HIERARCHY_H

#include "le_entity.h"
#include "component.h"
#include "../level/level_data.h"

#ifdef __cplusplus
extern "C" {
#endif

// Parent-child relationship management
int SetEntityParent(struct LevelData* level, struct LEEntityHandle child, struct LEEntityHandle parent);
void ClearEntityParent(struct LevelData* level, struct LEEntityHandle child);
struct LEEntityHandle GetEntityParent(struct LEEntityTable* table, struct LEEntityHandle child);

// Hierarchy traversal
struct LEEntityHandle GetFirstChild(struct LEEntityTable* table, struct LEEntityHandle parent);
struct LEEntityHandle GetNextSibling(struct LEEntityTable* table, struct LEEntityHandle entity);
struct LEEntityHandle GetPrevSibling(struct LEEntityTable* table, struct LEEntityHandle entity);

// Hierarchy queries
int IsEntityAncestor(struct LEEntityTable* table, struct LEEntityHandle ancestor, struct LEEntityHandle descendant);
int GetHierarchyDepth(struct LEEntityTable* table, struct LEEntityHandle entity);
int GetChildCount(struct LEEntityTable* table, struct LEEntityHandle parent);

// Collect descendants
int CollectDescendants(struct LEEntityTable* table, struct LEEntityHandle parent,
                       struct LEEntityHandle* out_handles, int max_handles);

// Transform updates
void UpdateWorldTransform(struct LevelData* level, struct LEEntityHandle handle);
void UpdateAllDirtyTransforms(struct LevelData* level);
void PropagateTransformDirty(struct LevelData* level, struct LEEntityHandle handle);
void EnsureHierarchyComponentsAllocated(struct LevelData* level, struct LEEntityHandle handle);
void EnsureHierarchyComponentsForHandleChain(struct LevelData* level, struct LEEntityHandle handle);

// Internal helper for loading (skips world transform preservation)
void SetEntityParentDirect(struct LEEntityTable* table, struct LEEntityHandle child, struct LEEntityHandle parent);

#ifdef __cplusplus
}
#endif

#endif // ENTITY_HIERARCHY_H
