# Entity Hierarchy System Implementation Plan

## Overview
Add parent-child entity hierarchies to the level editor with full transform inheritance and visual tree view.

## User Requirements
- **Delete behavior**: Reparent children to grandparent (not cascade delete)
- **Transform inheritance**: Full (position, rotation, AND scale)
- **Nesting depth**: Unlimited
- **Reparenting UI**: Drag-and-drop in tree view

## Implementation Status

### ✅ Completed (Phases 1-3)
- **Phase 1**: Data Structures - Hierarchy fields in LEEntity, HierarchyComponent
- **Phase 2**: Core Hierarchy System - Full API implementation in entity_hierarchy.h/cpp
- **Phase 3**: Rendering Integration - World matrix usage in vulkan.cpp

### 🔲 Not Yet Implemented (Phases 4-7)
- **Phase 4**: Editor Tree View - UI for drag-and-drop reparenting
- **Phase 5**: Serialization - Save/load parent references
- **Phase 6**: Undo/Redo - Reparent action support
- **Phase 7**: Entity Deletion - Reparent children to grandparent

**Status**: Core hierarchy system is functional and tested. Transform inheritance works correctly. Remaining phases focus on editor UX and persistence.

---

## Phase 1: Data Structures ✅ COMPLETED

### 1.1 Add hierarchy fields to LEEntity (`src/core/le_entity.h:43-50`) ✅
```c
struct LEEntity {
    // ... existing fields ...

    // Hierarchy (add after line 41)
    int32_t parent_index;           // -1 = no parent
    int32_t parent_generation;      // For handle validation
    int32_t first_child_index;      // First child in linked list (-1 = none)
    int32_t next_sibling_index;     // Next sibling (-1 = none)
    int32_t prev_sibling_index;     // For O(1) removal
    int32_t child_count;
    int32_t hierarchy_depth;        // 0 = root
};
```

### 1.2 Add HierarchyComponent (`src/core/component.h`) ✅
```c
// Add to ComponentType enum (line 26)
Component_Hierarchy = (1 << 10),
Component_Count = 11

// New component for cached world transforms
struct HierarchyComponent {
    struct ComponentHeader header;
    float world_matrix[16];         // Cached 4x4 world transform
    float world_position[3];        // Decomposed for convenience
    float world_rotation[3];
    float world_scale[3];
    int dirty;                      // Needs recomputation
};

// Add to ComponentArrays struct
struct HierarchyComponent hierarchies[MAX_ENTITIES];
int hierarchy_count;
```

---

## Phase 2: Core Hierarchy System ✅ COMPLETED

### 2.1 New file: `src/core/entity_hierarchy.h` ✅
API functions:
- `SetEntityParent(level, child, parent)` - Set parent (validates no cycles)
- `ClearEntityParent(level, child)` - Make entity root-level
- `GetEntityParent(table, child)` - Get parent handle
- `GetFirstChild(table, parent)` - First child handle
- `GetNextSibling(table, entity)` - Next sibling handle
- `IsEntityAncestor(table, ancestor, descendant)` - Cycle detection
- `CollectDescendants(table, parent, out, max)` - Get all descendants

### 2.2 New file: `src/core/entity_hierarchy.cpp` ✅
Key algorithms:

**SetEntityParent**:
1. Validate no self-parenting or circular references
2. Store current world transform
3. Remove from old parent's child list (update sibling links)
4. Insert into new parent's child list (at head)
5. Update hierarchy_depth for entity and all descendants
6. Convert world transform back to local (preserve visual position)

**UpdateWorldTransform**:
1. Build local matrix: T * Rz * Ry * Rx * S
2. If parent exists, ensure parent is updated first (recursive)
3. world_matrix = parent_world * local_matrix
4. Decompose for world_position/rotation/scale
5. Clear dirty flag

**PropagateTransformDirty**:
- Stack-based DFS to mark all descendants dirty (avoid recursion)

---

## Phase 3: Rendering Integration ✅ COMPLETED

### 3.1 Modify `src/vulkan.cpp` ✅
In `collect_le_entity_instance()` (line ~3183):
```c
// Replace local matrix calculation with:
mat4 entity_model;
struct HierarchyComponent* hier = GetLEHierarchy(...);
if (hier && !hier->dirty) {
    memcpy(entity_model, hier->world_matrix, sizeof(mat4));
} else {
    // Fallback: compute from local transform (existing code)
}
```

Before instance collection, call:
```c
UpdateAllDirtyTransforms(level);
```

---

## Phase 4: Editor Tree View 🔲 NOT YET IMPLEMENTED

### 4.1 Replace flat list in `src/editor/editor_ui.cpp`
Modify `RenderEntityListPanel()` (lines 865-944):

**New recursive function** `RenderEntityTreeNode(level, handle)`:
- Use `ImGui::TreeNodeEx()` with flags:
  - `ImGuiTreeNodeFlags_OpenOnArrow | SpanAvailWidth`
  - Add `Leaf | NoTreePushOnOpen` if no children
  - Add `Selected` if entity selected
- Handle click for selection (Ctrl+click for multi-select)
- Implement drag source with payload `"ENTITY_HANDLE"`
- Implement drop target to call `SetEntityParent()`
- Right-click context menu: Delete, Duplicate, Unparent, Create Child
- Recursively render children via sibling linked list

**Main loop** renders only root entities (parent_index == -1)

### 4.2 Add drop zone for unparenting
Above entity list, add drop target that calls `ClearEntityParent()`

### 4.3 Add hierarchy section to property panel
Show: Parent name (with Select/Unparent buttons), Children list, Depth

### 4.4 Transform panel: Local vs World
- Always show local transform (editable)
- If has parent, also show world transform (editable, converts to local)

---

## Phase 5: Serialization 🔲 NOT YET IMPLEMENTED

### 5.1 Level saver (`src/level/level_saver.cpp`)
Add to entity JSON:
```json
"parent": "ParentEntityName"
```

### 5.2 Level loader (`src/level/level_loader.cpp`)
Two-pass loading:
1. Create all entities (store parent names in temp)
2. Resolve parent references by name, call `SetEntityParentDirect()` (no world transform preservation)
3. Call `UpdateAllDirtyTransforms()`

---

## Phase 6: Undo/Redo 🔲 NOT YET IMPLEMENTED

### 6.1 Add to `src/editor/undo_redo.h`
```c
UndoAction_Reparent

struct UndoReparentData {
    int old_parent_id;
    int new_parent_id;
    float old_local_transform[9];  // pos/rot/scale
    float new_local_transform[9];
};
```

### 6.2 Implement in `src/editor/undo_redo.cpp`
- `RecordReparentEntity(child, new_parent)` - capture before state
- Undo: restore old parent + old local transform
- Redo: restore new parent + new local transform

---

## Phase 7: Entity Deletion 🔲 NOT YET IMPLEMENTED

### 7.1 Modify `EditorDeleteSelected()` in `src/editor/editor_ui.cpp`
Before deleting:
1. Get entity's parent handle
2. For each child: call `SetEntityParent(child, grandparent)`
3. Then delete the entity

---

## Files to Modify

| File | Changes | Status |
|------|---------|--------|
| `src/core/le_entity.h` | Add hierarchy fields to LEEntity struct | ✅ |
| `src/core/le_entity.cpp` | Initialize hierarchy fields in CreateLEEntity | ✅ |
| `src/core/component.h` | Add HierarchyComponent, Component_Hierarchy enum | ✅ |
| `src/core/component.cpp` | Add AllocateHierarchy(), InitHierarchyComponent() | ✅ |
| `src/vulkan.cpp` | Use world matrices for rendering | ✅ |
| `CMakeLists.txt` | Add entity_hierarchy.cpp to build | ✅ |
| `src/editor/editor_ui.cpp` | Tree view, hierarchy UI, world transform editing | 🔲 |
| `src/editor/undo_redo.h` | Add UndoAction_Reparent | 🔲 |
| `src/editor/undo_redo.cpp` | Implement reparent undo/redo | 🔲 |
| `src/level/level_saver.cpp` | Serialize parent reference | 🔲 |
| `src/level/level_loader.cpp` | Two-pass loading for hierarchy | 🔲 |

## New Files

| File | Purpose | Status |
|------|---------|--------|
| `src/core/entity_hierarchy.h` | Hierarchy API declarations | ✅ |
| `src/core/entity_hierarchy.cpp` | Hierarchy implementation | ✅ |

---

## Implementation Order

1. ✅ **Data structures** - LEEntity fields, HierarchyComponent
2. ✅ **Core hierarchy** - entity_hierarchy.h/cpp with parenting functions
3. ✅ **Rendering** - Use world matrices in vulkan.cpp
4. 🔲 **Editor tree view** - Replace flat list with recursive tree
5. 🔲 **Serialization** - Save/load parent references
6. 🔲 **Undo/redo** - Reparent action support
7. 🔲 **Deletion** - Reparent children to grandparent
