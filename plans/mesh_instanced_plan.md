# Instanced Mesh System Implementation Plan

## Overview

This plan adds **explicit instancing** capabilities to the Rami engine. Your engine already has automatic instancing (entities with the same mesh are batched), but this adds a new `InstancedMeshComponent` that allows defining a mesh once with multiple transforms—ideal for repeated geometry like forests, crowds, or scattered props.

## Current State

**Existing automatic instancing** (in [src/vulkan.cpp](src/vulkan.cpp)):
- Each entity with `LERenderComponent` adds instance data to a shared buffer
- Instances are sorted by mesh and batched for efficient rendering
- Up to 10,000 instances per frame

**What's missing:**
- No explicit "instanced mesh" component for static/repeated content
- Each entity still needs its own component data
- No editor tools for managing arrays of instances
- No performance optimizations for large instance counts

## Implementation Approach

Add a new component type that stores **one mesh definition + array of transforms**, reducing memory overhead and enabling better tooling for repeated content.

---

## Phase 1: Core Component System

### Data Structure Design

**Separate Transform Array** (not embedded in component):
- Component references a dynamically allocated array of transforms
- Allows thousands of instances without bloating ComponentArrays SOA
- Similar to existing `ScriptComponent.instances` pattern

```c
struct InstanceTransform {
    float position[3];
    float rotation[3];  // Euler angles
    float scale[3];
};

struct InstancedMeshComponent {
    struct ComponentHeader header;
    char model_path[256];
    int mesh_index;
    int material_index;
    float base_color[4];

    struct InstanceTransform* transforms;  // Dynamic array
    int transform_count;
    int transform_capacity;

    int visible;
    int cast_shadows;
    int receive_shadows;
};
```

### Implementation Steps

#### 1. Component Definition
**File:** [src/core/component.h](src/core/component.h)

- Add `Component_InstancedMesh = (1 << 12)` to enum (line 28)
- Update `Component_Count` to 13
- Add `InstanceTransform` and `InstancedMeshComponent` structs
- Add to `ComponentArrays`:
  ```c
  struct InstancedMeshComponent instanced_meshes[MAX_ENTITIES];
  int instanced_mesh_count;
  ```
- Declare management functions:
  - `InitInstancedMeshComponent()`
  - `FreeInstancedMeshInstances()`
  - `AddInstanceTransform()`
  - `RemoveInstanceTransform()`
  - `AllocateInstancedMesh()`

#### 2. Component Management
**File:** [src/core/component.cpp](src/core/component.cpp)

Implement the management functions:
- **Init**: Set defaults, NULL transforms array
- **Free**: Free transforms array with `free()`
- **AddInstance**: Grow array (realloc pattern, double capacity), return pointer to new transform
- **RemoveInstance**: Memmove to shift down, decrement count
- **Allocate**: Return next index from instanced_meshes array

Update `ClearComponentArrays()`:
- Loop through instanced_meshes, call `FreeInstancedMeshInstances()` for each

#### 3. Entity Integration
**File:** [src/core/le_entity.cpp](src/core/le_entity.cpp)

- Add `Component_InstancedMesh` case to `AddLEComponent()`
- Add `Component_InstancedMesh` case to `RemoveLEComponent()` (must free transforms)
- Add helper: `GetLEInstancedMesh()`
- Update `IsComponentValidForRole()`: allow for Prop/Character roles

#### 4. Serialization (Save)
**File:** [src/level/level_saver.cpp](src/level/level_saver.cpp)

Add `SerializeInstancedMesh()` after `SerializeRender()`:
```c
static cJSON* SerializeInstancedMesh(struct InstancedMeshComponent* comp) {
    cJSON* json = cJSON_CreateObject();

    // Add model_path, mesh_index, material_index, base_color if non-default

    // Create instances array
    cJSON* instances = cJSON_CreateArray();
    for (int i = 0; i < comp->transform_count; i++) {
        cJSON* inst = cJSON_CreateObject();
        cJSON_AddItemToObject(inst, "position", CreateVec3(...));
        // Only add rotation if non-zero
        // Only add scale if not [1,1,1]
        cJSON_AddItemToArray(instances, inst);
    }
    cJSON_AddItemToObject(json, "instances", instances);

    return json;
}
```

Update `SerializeEntity()`: Add `Component_InstancedMesh` case

#### 5. Serialization (Load)
**File:** [src/level/level_loader.cpp](src/level/level_loader.cpp)

Add `ParseInstancedMeshComponent()` after `ParseRenderComponent()`:
```c
static void ParseInstancedMeshComponent(...) {
    // Parse model_path, colors, flags

    cJSON* instances = cJSON_GetObjectItem(json, "instances");
    cJSON* inst = NULL;
    cJSON_ArrayForEach(inst, instances) {
        struct InstanceTransform* trans = AddInstanceTransform(comp);
        ParseVec3(inst, "position", trans->position);
        ParseVec3(inst, "rotation", trans->rotation);
        ParseVec3(inst, "scale", trans->scale);
        // Set defaults if not in JSON
    }
}
```

Update `ParseEntity()`: Add `Component_InstancedMesh` case

#### 6. Rendering Integration
**File:** [src/vulkan.cpp](src/vulkan.cpp)

Add collection callback after `collect_le_entity_instance()` (~line 3334):
```c
static void collect_le_instanced_mesh(struct LEEntity* entity,
                                     struct LEEntityHandle handle,
                                     void* user_data) {
    struct LevelData* level = (struct LevelData*)user_data;
    struct TransformComponent* transform = GetLETransform(...);
    struct InstancedMeshComponent* comp = GetLEInstancedMesh(...);

    if (!comp->header.enabled || !comp->visible) return;

    // Get entity world transform
    mat4 entity_world;
    struct HierarchyComponent* hier = GetLEHierarchy(...);
    if (hier && !hier->dirty) {
        memcpy(entity_world, hier->world_matrix, sizeof(mat4));
    } else {
        // Build from transform component
        BuildModelMatrix(entity_world, transform);
    }

    // Add each instance
    for (int i = 0; i < comp->transform_count; i++) {
        mat4 instance_local;
        BuildModelMatrix(instance_local, &comp->transforms[i]);

        mat4 final_model;
        Mat4Multiply(final_model, entity_world, instance_local);

        AddInstance(final_model, comp->base_color, comp->mesh_index);
    }
}
```

Update `record_scene_draws()` (~line 3360):
```c
// After collecting RenderComponent entities
IterateLEEntitiesWithComponent(&g_editor_state.level->entity_table,
                               Component_InstancedMesh,
                               collect_le_instanced_mesh,
                               g_editor_state.level);
```

#### 7. Testing
Create test level: `assets/env/test_instancing.json`
```json
{
  "name": "Instancing Test",
  "entities": [{
    "name": "TreeGroup",
    "role": "prop",
    "components": {
      "transform": {"position": [0, 0, 0]},
      "instanced_mesh": {
        "model": "models/tree.glb",
        "instances": [
          {"position": [0, 0, 0]},
          {"position": [5, 0, 0], "scale": [1.2, 1.2, 1.2]},
          {"position": [-5, 0, 0], "rotation": [0, 1.57, 0]}
        ]
      }
    }
  }]
}
```

**Verify:**
- Load level, see 3 tree instances
- Save level, check JSON format
- Reload, verify persistence

---

## Phase 2: Editor Tools & UI

### Property Inspector

**File:** [src/editor/editor_ui.cpp](src/editor/editor_ui.cpp)

Add `RenderInstancedMeshComponent()` after `RenderRenderComponent()` (~line 1360):

```c
static void RenderInstancedMeshComponent(struct InstancedMeshComponent* comp) {
    // Model selection dropdown (reuse pattern from lines 1262-1330)
    // Base color picker
    // Visible, shadows checkboxes

    ImGui::Separator();
    ImGui::Text("Instances: %d", comp->transform_count);

    // Action buttons
    if (ImGui::Button("Add Instance")) {
        AddInstanceTransform(comp);
    }
    ImGui::SameLine();
    if (ImGui::Button("Clear All")) {
        // Free and reset
    }

    // Instance list (scrollable)
    ImGui::BeginChild("InstanceList", ImVec2(0, 200));
    for (int i = 0; i < comp->transform_count; i++) {
        ImGui::PushID(i);
        if (ImGui::CollapsingHeader(/* "Instance N" */)) {
            ImGui::DragFloat3("Position", comp->transforms[i].position, 0.1f);

            // Convert radians to degrees for UI
            float rot_deg[3];
            for (int j = 0; j < 3; j++)
                rot_deg[j] = comp->transforms[i].rotation[j] * 57.2958f;
            if (ImGui::DragFloat3("Rotation", rot_deg, 1.0f)) {
                for (int j = 0; j < 3; j++)
                    comp->transforms[i].rotation[j] = rot_deg[j] / 57.2958f;
            }

            ImGui::DragFloat3("Scale", comp->transforms[i].scale, 0.01f);

            if (ImGui::Button("Remove")) {
                RemoveInstanceTransform(comp, i);
            }
        }
        ImGui::PopID();
    }
    ImGui::EndChild();

    // Array Tools (collapsible)
    if (ImGui::CollapsingHeader("Array Tools")) {
        // Linear Array
        // Radial Array
        // Grid Array
        // Scatter Tool
    }
}
```

Update `RenderPropertyInspector()` (~line 1160):
- Add section after Script component to check for `Component_InstancedMesh`
- Call `RenderInstancedMeshComponent()`

Update "Add Component" menu (~line 1830):
- Add "Instanced Mesh" option
- Disable if entity has `Component_Render` (mutually exclusive)

### Array Generation Tools

**File:** [src/editor/instanced_mesh_tools.h](src/editor/instanced_mesh_tools.h) (new)
**File:** [src/editor/instanced_mesh_tools.cpp](src/editor/instanced_mesh_tools.cpp) (new)

Implement tools:

```c
void GenerateLinearArray(struct InstancedMeshComponent* comp,
                         int count,
                         float start[3],
                         float end[3]);

void GenerateRadialArray(struct InstancedMeshComponent* comp,
                        int count,
                        float radius,
                        float start_angle,
                        float end_angle);

void GenerateGridArray(struct InstancedMeshComponent* comp,
                      int rows, int cols,
                      float spacing_x, float spacing_z);

void GenerateScatterArray(struct InstancedMeshComponent* comp,
                         int count,
                         float min_bounds[3],
                         float max_bounds[3],
                         uint32_t seed);
```

Each tool:
1. Clears existing transforms
2. Generates new transforms based on parameters
3. Adds them via `AddInstanceTransform()`

### Visual Feedback

**File:** [src/editor/debug_render.cpp](src/editor/debug_render.cpp)

Add `RenderInstancedMeshGizmos()`:
- If selected entity has InstancedMeshComponent
- For each instance transform:
  - Draw small axis gizmo at world position
  - Draw wireframe bounds (if available)
  - Highlight if selected

Call from `RenderDebugVisualization()` when entity markers enabled.

### Conversion Tools

**File:** [src/editor/editor_state.cpp](src/editor/editor_state.cpp)

Add functions:
- `ConvertRenderToInstancedMesh()` - Convert RenderComponent entity to single-instance InstancedMeshComponent
- `ConvertInstancedMeshToEntities()` - "Explode" instanced mesh into separate entities

Add to entity list context menu in [editor_ui.cpp](src/editor/editor_ui.cpp).

### Undo/Redo

**File:** [src/editor/undo_redo.cpp](src/editor/undo_redo.cpp)

Update undo actions:
- `Action_AddComponent`: Handle InstancedMesh
- `Action_RemoveComponent`: Store/restore transforms array
- `Action_ModifyComponent`: Snapshot entire transforms array

Follow pattern from `Component_Script` undo (similar dynamic array).

---

## Phase 3: Performance Optimizations

### 3.1 Frustum Culling

**Files:**
- [src/systems/frustum_culling.h](src/systems/frustum_culling.h) (new)
- [src/systems/frustum_culling.cpp](src/systems/frustum_culling.cpp) (new)

Implement:
```c
struct Frustum {
    float planes[6][4];  // Left, Right, Top, Bottom, Near, Far
};

void ExtractFrustumPlanes(const mat4 view_proj, struct Frustum* frustum);
int TestAABBFrustum(const float min[3], const float max[3], const struct Frustum* frustum);
```

Update [src/vulkan.cpp](src/vulkan.cpp):
- Extract frustum from camera view-projection matrix
- Pass to `collect_le_instanced_mesh()` via user_data
- Cull instances outside frustum before `AddInstance()`
- Track culled vs rendered for stats

**Target:** 50%+ reduction in submitted instances for partial views

### 3.2 Multi-Draw Indirect

**File:** [src/vulkan_indirect.cpp](src/vulkan_indirect.cpp) (new)

Replace individual `vkCmdDrawIndexed` with `vkCmdDrawIndexedIndirect`:
- Create GPU buffer for `DrawIndexedIndirectCommand` structs
- Populate in `EndInstanceBatch()`
- Single draw call for all batches

**Target:** 30%+ CPU overhead reduction for 100+ batch scenes

### 3.3 LOD Support

Add to `InstancedMeshComponent`:
```c
struct LODLevel {
    char model_path[256];
    int mesh_index;
    float distance;
};
struct LODLevel lod_levels[4];
int lod_count;
```

In `collect_le_instanced_mesh()`:
- Compute distance from camera to each instance
- Select LOD level based on distance
- Use LOD's mesh_index for rendering

**Target:** 2-3x framerate improvement with proper LOD meshes (10k+ instances)

### 3.4 Dynamic Instance Buffer

**File:** [src/vulkan.cpp](src/vulkan.cpp)

Problem: Fixed 10k instance buffer wastes memory in small scenes.

Solution:
- Track instance count high-water mark over frames
- Shrink buffer if underutilized for 60 frames
- Grow buffer (2x) if exceeded
- Avoid constant reallocation

---

## Critical Files Modified

### Phase 1 (Core)
- [src/core/component.h](src/core/component.h) - Component definition
- [src/core/component.cpp](src/core/component.cpp) - Management functions
- [src/core/le_entity.cpp](src/core/le_entity.cpp) - Entity integration
- [src/level/level_saver.cpp](src/level/level_saver.cpp) - JSON save
- [src/level/level_loader.cpp](src/level/level_loader.cpp) - JSON load
- [src/vulkan.cpp](src/vulkan.cpp) - Rendering integration

### Phase 2 (Editor)
- [src/editor/editor_ui.cpp](src/editor/editor_ui.cpp) - Property inspector UI
- [src/editor/instanced_mesh_tools.h/.cpp](src/editor/instanced_mesh_tools.cpp) - Array tools (new)
- [src/editor/debug_render.cpp](src/editor/debug_render.cpp) - Visual feedback
- [src/editor/editor_state.cpp](src/editor/editor_state.cpp) - Conversion tools
- [src/editor/undo_redo.cpp](src/editor/undo_redo.cpp) - Undo support

### Phase 3 (Performance)
- [src/systems/frustum_culling.h/.cpp](src/systems/frustum_culling.cpp) - Culling (new)
- [src/vulkan_indirect.cpp](src/vulkan_indirect.cpp) - Multi-draw indirect (new)
- [src/vulkan.cpp](src/vulkan.cpp) - LOD and dynamic buffers

---

## Implementation Sequence

1. **Phase 1 - Core Component** (Foundational)
   - Steps 1-7 in order
   - Test with simple JSON level
   - Verify rendering works

2. **Phase 2 - Editor Tools** (Usability)
   - Property inspector first (essential for editing)
   - Array tools second (nice-to-have)
   - Visual feedback and conversion tools last

3. **Phase 3 - Performance** (Optimization)
   - Profile current performance first
   - Frustum culling (easiest, biggest win)
   - LOD support (if needed)
   - Multi-draw indirect and dynamic buffers (advanced)

---

## Key Design Decisions

1. **Dynamic array storage** - Separate allocation, not embedded in component
2. **New component type** - Fits ECS pattern, leverages existing infrastructure
3. **Extend existing pipeline** - Reuse instancing infrastructure, minimal changes
4. **Mutually exclusive** - Entity has RenderComponent OR InstancedMeshComponent
5. **Hierarchical transforms** - Instances relative to entity transform (supports parent/child)

## Success Metrics

- Load/save instanced meshes from JSON ✓
- Editor UI for managing instances ✓
- Render 1,000 instances from single component ✓
- Performance improvement over 1,000 separate entities ✓
- Backward compatible with existing levels ✓
