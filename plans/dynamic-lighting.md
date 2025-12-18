# Dynamic Lighting System - Implementation Plan

**Created:** 2025-12-18
**Status:** Ready for Implementation
**Complexity:** High

## Overview

Replace hardcoded directional light with a full dynamic lighting system supporting Directional, Point, and Spot lights. Lights are per-entity components with proximity-based GPU culling (top 16 active lights sent to shader each frame).

## Architecture Summary

```
Scene Lights (unlimited) → CPU Culling → Top 16 → Lighting UBO → Fragment Shader
                              ↓
                    Priority = intensity / (distance + 1)
                    Directional = always included
```

**Key Design Decision:** New descriptor set at set 1 for frame-global lighting data (separate from per-material set 0).

---

## Implementation Phases

### Phase 1: Component System

**Files:**
- [src/core/component.h](src/core/component.h)
- [src/core/component.cpp](src/core/component.cpp)
- [src/core/le_entity.h](src/core/le_entity.h)
- [src/core/le_entity.cpp](src/core/le_entity.cpp)

**Changes:**

1. Add to `ComponentType` enum (line ~24):
   ```c
   Component_Light = (1 << 9),
   Component_Count = 10
   ```

2. Add `LightType` enum:
   ```c
   enum LightType { LightType_Directional, LightType_Point, LightType_Spot };
   ```

3. Add `LightComponent` struct:
   ```c
   struct LightComponent {
       struct ComponentHeader header;
       enum LightType type;
       float color[3];
       float intensity;
       float range;              // point/spot only
       float inner_cone_angle;   // spot only (radians)
       float outer_cone_angle;   // spot only (radians)
       float falloff;
       int enabled;
   };
   ```

4. Add to `ComponentArrays`:
   ```c
   struct LightComponent lights[MAX_SCENE_ENTITIES];
   int light_count;
   ```

5. Add functions: `InitLightComponent()`, `AllocateLight()`, `GetLELight()`

6. Update `AddLEComponent()` switch case for `Component_Light`

---

### Phase 2: Light System (NEW)

**Files (create new):**
- `src/systems/light_system.h`
- `src/systems/light_system.cpp`

**GPU Data Structures:**
```c
struct GPULight {
    float position[4];    // xyz=pos, w=type (0=dir,1=point,2=spot)
    float direction[4];   // xyz=dir, w=range
    float color[4];       // rgb=color, a=intensity
    float params[4];      // x=inner_cos, y=outer_cos, z=falloff, w=enabled
};

struct LightingUBOData {
    float ambient[4];     // rgb=color, a=intensity
    int light_count;
    int padding[3];
    struct GPULight lights[16];
};  // Total: 1056 bytes
```

**Culling Algorithm:**
1. Collect all enabled LightComponent entities
2. Compute priority: `intensity / (camera_distance + 1.0)` (directional = infinity)
3. Sort by priority descending
4. Take top 16, populate UBO data
5. Set `dirty = 1` for GPU upload

---

### Phase 3: Vulkan Integration

**File:** [src/vulkan.cpp](src/vulkan.cpp)

**Changes:**

1. Add to `VulkanContext` struct ([src/vulkan.h](src/vulkan.h)):
   ```c
   VkDescriptorPool lighting_descriptor_pool;
   VkDescriptorSetLayout lighting_descriptor_set_layout;
   VkDescriptorSet lighting_descriptor_set;
   VkBuffer lighting_uniform_buffer;
   VkDeviceMemory lighting_uniform_memory;
   void* lighting_ubo_mapped;
   ```

2. Create `create_lighting_descriptor_set_layout()`:
   - 1 binding: UBO at binding 0, fragment stage

3. Create `create_lighting_descriptors()`:
   - Pool for 1 UBO descriptor
   - Allocate and update descriptor set
   - Create 1056-byte buffer, persistently mapped

4. Modify pipeline layout (line ~1157):
   ```c
   VkDescriptorSetLayout set_layouts[2] = {
       vk_ctx->material_descriptor_set_layout,  // set 0
       vk_ctx->lighting_descriptor_set_layout   // set 1
   };
   pipeline_layout_info.setLayoutCount = 2;
   ```

5. Bind lighting set in DrawFrame (line ~1728):
   ```c
   vkCmdBindDescriptorSets(..., 1, 1, &vk_ctx->lighting_descriptor_set, ...);
   ```

6. Add `UpdateLightingUBO()` function

7. Add cleanup for lighting resources

---

### Phase 4: Shader Modifications

**File:** [shaders/frag.glsl](shaders/frag.glsl)

**Changes:**

1. Remove hardcoded constants (lines 29-32):
   ```glsl
   // DELETE: const vec3 LIGHT_DIR, LIGHT_COLOR, LIGHT_INTENSITY, AMBIENT
   ```

2. Add lighting UBO (after set 0 bindings):
   ```glsl
   #define MAX_LIGHTS 16
   struct Light {
       vec4 position;    // w = type
       vec4 direction;   // w = range
       vec4 color;       // a = intensity
       vec4 params;      // inner_cos, outer_cos, falloff, enabled
   };
   layout(set = 1, binding = 0) uniform LightingData {
       vec4 ambient;
       int light_count;
       int padding[3];
       Light lights[MAX_LIGHTS];
   } lighting;
   ```

3. Add helper functions:
   - `CalculateAttenuation(distance, range, falloff)`
   - `CalculateLightContribution(light, N, V, albedo, metallic, roughness, F0)`

4. Replace single-light calculation with loop:
   ```glsl
   vec3 ambient = lighting.ambient.rgb * lighting.ambient.a * albedo;
   vec3 Lo = vec3(0.0);
   for (int i = 0; i < lighting.light_count && i < MAX_LIGHTS; i++) {
       if (lighting.lights[i].params.w > 0.5) {
           Lo += CalculateLightContribution(lighting.lights[i], ...);
       }
   }
   vec3 color = ambient + Lo;
   ```

5. Recompile shader:
   ```bash
   glslc -fshader-stage=fragment frag.glsl -o frag.spv
   ```

---

### Phase 5: Editor Integration

**File:** [src/editor/editor_ui.cpp](src/editor/editor_ui.cpp)

**Changes:**

1. Add Light property panel (after Camera, ~line 750):
   - Type dropdown (Directional/Point/Spot)
   - Color picker
   - Intensity slider
   - Range slider (point/spot)
   - Cone angles (spot only)
   - Enabled checkbox

2. Add to "Add Component" menu (~line 890, Rendering section):
   ```c
   if (ImGui::MenuItem("Light")) {
       EditorAddComponent(g_editor_state.selected, Component_Light);
   }
   ```

---

### Phase 6: JSON Serialization

**Files:**
- [src/level/level_loader.cpp](src/level/level_loader.cpp)
- [src/level/level_saver.cpp](src/level/level_saver.cpp)

**Changes:**

1. Add `ParseLightComponent()` function
2. Add light parsing in `ParseEntity()` (~line 257)
3. Add `SerializeLight()` function
4. Add light serialization in `SerializeEntity()` (~line 228)

---

### Phase 7: System Registration

**File:** [src/game.cpp](src/game.cpp)

**Changes:**

1. `#include "systems/light_system.h"`
2. Call `RegisterLightSystem(&rami->game_manager)`
3. Before DrawFrame: upload lighting UBO if dirty

---

## Critical Files Summary

| File | Changes |
|------|---------|
| `src/core/component.h` | LightComponent struct, enum |
| `src/core/le_entity.cpp` | GetLELight accessor, AddLEComponent case |
| `src/systems/light_system.cpp` | NEW: culling + UBO population |
| `src/vulkan.cpp` | Descriptor set 1, lighting UBO, pipeline layout |
| `shaders/frag.glsl` | Dynamic light loop replacing hardcoded light |
| `src/editor/editor_ui.cpp` | Light property panel, Add Component menu |
| `src/level/level_loader.cpp` | ParseLightComponent |
| `src/level/level_saver.cpp` | SerializeLight |

---

## Testing Checklist

- [ ] Build succeeds with shader recompile
- [ ] Scene renders with ambient only (0 lights)
- [ ] Directional light illuminates all surfaces
- [ ] Point light attenuates with distance
- [ ] Spot light shows cone falloff
- [ ] 16+ lights culls correctly (no visual pop)
- [ ] Editor UI displays all properties
- [ ] Save/Load preserves light settings
- [ ] Disabled lights excluded from GPU

---

## Risks & Mitigations

| Risk | Mitigation |
|------|------------|
| Shader compile error | Keep backup, validate with glslangValidator |
| std140 alignment mismatch | Explicit padding in both C and GLSL |
| No lights = black screen | Default ambient (0.03, 0.03, 0.03) |
| Pipeline rebuild required | Create lighting layout BEFORE pipeline |
