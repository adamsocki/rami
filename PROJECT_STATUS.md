# Rami — Project Overview & Current Status

**Last Updated**: 2025-07-10

---

## What It Is

**Rami** is a **Vulkan-based 3D game framework** with a built-in **level editor**, written in C-style C++ (no OOP, no classes, no templates, no STL). It is not a game itself — it is a framework for building games, with the level editor as the primary application that runs by default.

---

## Architecture at a Glance

The framework is organized around several major subsystems:

| Subsystem | Location | Description |
|---|---|---|
| **Vulkan Renderer** | `src/vulkan.cpp` (~5000 lines) | PBR rendering with IBL, instancing, transparent pass, debug lines |
| **ECS (Entity-Component)** | `src/core/` | `LEEntityTable` with SOA `ComponentArrays`, index-based handles with generation counters |
| **Cartridge System** | `src/cartridge.cpp`, `src/cartridges/` | Hot-swappable game modes (level editor, duck demo, cube garden, template) |
| **Level Editor** | `src/editor/` | ImGui-based editor with entity list, property inspector, asset browser, undo/redo, debug panel |
| **Camera System** | `src/camera/`, `src/systems/` | Modular camera rig with composable modules (smooth movement, spring damper, collision avoidance, constraints) |
| **Script System** | `src/scripts/` | Script registry, hot-reload via file watcher, per-entity script instances with up to 16 typed parameters |
| **Level/World** | `src/level/` | JSON serialization via cJSON, world graph for multi-level transitions, entity references |
| **Project Management** | `src/project/` | Project data (name, root path, level list) |
| **Input** | `src/input/` | Context-based input with Button/State/Axis actions |

All state flows through a **global singleton** (`extern struct Rami* rami;`), and the build produces three targets: `rami` (executable), `rami_engine` (shared library), `rami_game` (shared library).

---

## Global Singleton

All state is accessed via the global `rami` pointer:

```c
extern struct Rami* rami;  // Defined in rami.h
```

Contains: window, Vulkan context, entity manager, camera, cartridge manager, and ImGui state.

---

## Rendering Pipeline

### Pipeline Overview

```
CPU frame:
  BeginInstanceBatch()
    → iterate entities with Render/InstancedMesh components
    → AddInstance(model_mat, color, material_id) per entity
  EndInstanceBatch()
  DrawFrame()
    → vkCmdBindPipeline (main PBR pipeline)
    → bind descriptor sets: set0=material, set1=lighting UBO, set2=IBL cubemaps
    → push constants: viewProj (mat4) + cameraPos (vec4)
    → vkCmdDrawIndexed (instanced, one draw call per mesh)
    → debug line pass (separate pipeline, VK_PRIMITIVE_TOPOLOGY_LINE_LIST)
    → ImGui pass
```

### Vertex Format (`struct Vertex`)

```c
float position[3];   // location 0
float normal[3];     // location 1
float tangent[4];    // location 2 (xyz + handedness w)
float uv[2];         // location 3
float color[3];      // location 4 (fallback vertex color)
```

### Instance Data (`struct InstanceData`, binding 1)

```c
mat4    model;        // locations 5-8 (4xvec4)
float   color[4];     // location 9
int32_t material_id;  // (packed into color slot)
```

### Descriptor Sets

| Set | Binding | Content |
|---|---|---|
| 0 | 0 | `sampler2D baseColorTex` |
| 0 | 1 | `sampler2D metallicRoughnessTex` |
| 0 | 2 | `sampler2D normalTex` |
| 0 | 3 | `MaterialParams` UBO (baseColorFactor, metallic, roughness, alpha) |
| 1 | 0 | `LightingData` UBO (ambient, IBL params, up to 16 lights) |
| 2 | 0 | `samplerCube prefilteredEnvMap` |
| 2 | 1 | `samplerCube irradianceMap` |
| 2 | 2 | `sampler2D brdfLUT` |

### Push Constants

```glsl
layout(push_constant) uniform PushConstants {
    mat4 viewProj;
    vec4 cameraPos;
} pc;
```

### Shader Features

- Full PBR: GGX NDF, Smith geometry, Fresnel-Schlick
- IBL: prefiltered env map + irradiance map + BRDF LUT
- Normal mapping (tangent-space to world-space TBN)
- Up to 16 dynamic lights (directional, point, spot) with attenuation
- Reinhard tonemapping + gamma correction
- Alpha modes: opaque, mask (discard), blend
- Separate transparent pipeline (`graphics_pipeline_transparent`)

### Resource Limits

```c
MAX_MESHES    = 256
MAX_TEXTURES  = 256
MAX_MATERIALS = 128
MAX_INSTANCES = 10,000
MAX_FRAMES_IN_FLIGHT = 2
```

---

## Entity & Component System

### Two Entity Systems (Legacy + Current)

| System | File | Used By |
|---|---|---|
| **Legacy** `EntityManager` | `src/entity.h` | `cube_garden_cartridge`, `duck_cartridge` |
| **Current** `LEEntityTable` | `src/core/le_entity.h` | Level editor, all new code |

The legacy system uses typed buffers (`GameObject`, `Player`, `Enemy`, `Projectile`). The current system uses a flat array of `LEEntity` with a component bitmask.

### Current ECS Design

**Entities** (`LEEntity`):
- Index-based handle (`LEEntityHandle { index, generation }`) for O(1) lookup and safe invalidation
- Roles: `Scene`, `Prop`, `Character`, `System`
- Hierarchy: linked-list parent/child (`parent_index`, `first_child_index`, `next_sibling_index`)
- Free-list recycling

**Components** (SOA layout in `ComponentArrays`):

```
Transform, Render (LERenderComponent), InstancedMesh,
Script, Collider (Box/Sphere/Capsule), Camera, CameraRig,
Light (Directional/Point/Spot), SpawnPoint, Transition,
Hierarchy (cached world matrix), Gravity (singleton), Background (singleton)
```

**Component storage**: `struct ComponentArrays` holds flat arrays for each type. Entities store `component_indices[Component_Count]` to index into the right slot.

**Entity references** (`EntityReference`): wraps `LEEntityHandle` + `ComponentType` filter; validated via generation counter; used in scripts to safely reference other entities.

**Hierarchy**: `entity_hierarchy.h` — `SetEntityParent`, `UpdateWorldTransform`, `PropagateTransformDirty`. World matrix cached in `HierarchyComponent.world_matrix[16]`.

---

## Systems Architecture

Systems are registered with `GameManager` and run in priority order:

```c
RegisterSystem(gm, "Camera",     priority=10, init, update, cleanup);
RegisterSystem(gm, "Physics",    priority=20, ...);
RegisterSystem(gm, "Script",     priority=30, ...);
RegisterSystem(gm, "Event",      priority=40, ...);
RegisterSystem(gm, "Light",      priority=50, ...);
RegisterSystem(gm, "Transition", priority=60, ...);
```

Systems can be flagged `editor_only` or `play_only`. `GameManager` also owns the event queue (ring buffer, 256 events max).

---

## Cartridge System

Cartridges are self-contained game modes that can be hot-swapped at runtime:

```c
struct Cartridge {
    const char* name;
    void (*init)(void);
    void (*update)(void);
    void (*render)(void);
    void (*input)(void);
    void (*cleanup)(void);
    void* state;   // malloc'd cartridge-specific state
};
```

**Available cartridges** (`src/cartridges/`):
- `level_editor_cartridge` — Full level editor with entity manipulation (PRIMARY)
- `duck_cartridge` — glTF duck demo
- `cube_garden_cartridge` — Interactive cube spawner demo
- `template_cartridge` — Starter template for new cartridges

---

## Script System

- Scripts are registered as `ScriptInfo` structs (name, callbacks, param defs, data size)
- Each entity's `ScriptComponent` holds a dynamic array of `ScriptInstance`s
- Callbacks: `init`, `update`, `cleanup`, `on_trigger_enter/exit/stay`, `on_collision`, `on_event`
- Parameters: up to 16 typed params (Float, Int, Bool, Vec3, EntityRef variants) — editable in the inspector
- Hot-reload: `ScriptWatcher` polls file mtimes; `ProcessScriptReload` saves state, re-registers scripts, restores state
- Custom scripts live in `src/scripts/custom/*.cpp`

---

## Camera Controls (Level Editor)

| Key | Action |
|-----|---------|
| W/A/S/D | Move forward/left/backward/right |
| C/V | Move up/down |
| Right Mouse + Move | Rotate camera |
| F1 | Toggle editor/level camera |
| F3 | Toggle debug panel |

---

## Completed Work (All Major Milestones)

1. **Math Foundation** — Custom `mat4`, `vec3`, `vec4` math library
2. **Camera System** — Free-fly camera with WASD + mouse rotation
3. **Vertex Buffers** — Position + color vertex attributes, indexed drawing
4. **Depth Buffer** — Proper depth testing for 3D occlusion
5. **Pipeline Modifications** — Vertex input, push constants for MVP transforms
6. **Shader Updates** — Full PBR (GGX NDF, Smith geometry, Fresnel-Schlick), IBL, normal mapping, up to 16 lights, tonemapping
7. **Entity Iteration** — Multi-entity rendering with component access
8. **Render Loop Integration** — Instanced rendering (up to 10,000 instances), batched draw calls
9. **Build System** — CMake with debug build variants, shared library separation
10. **Debug Panel & Visualization** — Floor grid, origin axes, camera/entity/rendering info panel, debug line rendering pipeline
11. **Cartridge System** — All 5 phases: ImGui integration, cartridge core, duck refactor, template cartridge, multi-cartridge testing
12. **Entity Hierarchy** — Parent-child transforms with world matrix caching
13. **Cross-Entity References** — `EntityReference` with generation validation
14. **Modular Camera Rig** — Composable pipeline of camera modules
15. **Script System** — Registry, library, hot-reload, custom scripts
16. **World Graph** — Multi-level game support with transitions and persistent entities
17. **Project System** — Save/load project organization
18. **Event System** — Ring buffer event queue with Collision, Trigger, Damage, Interact, StateEnter/Exit, LevelStart/End, Custom types

---

## Build Commands

- **Build and run**: `./build_mac.sh`
- **Debug builds**:
  - `./build_mac_debug_system.sh` — Enable system logging
  - `./build_mac_debug_input.sh` — Enable input logging
  - `./build_mac_debug_test.sh` — Enable test logging
  - `./build_mac_debug_all.sh` — Enable all debug logging
- **Manual build**: `cmake -S . -B build && cmake --build build && ./build/rami`
- **Unit tests**: `./build_mac_debug_test.sh` or build `rami_tests` target

### Shader Compilation

```bash
cd shaders/
glslc -fshader-stage=vertex vert.glsl -o vert.spv
glslc -fshader-stage=fragment frag.glsl -o frag.spv
glslc -fshader-stage=vertex debug_line.vert -o debug_line.vert.spv
glslc -fshader-stage=fragment debug_line.frag -o debug_line.frag.spv
```

---

## Build Status

The project currently builds with **zero errors and zero warnings**.

---

## Codebase Stats

- **~64 `.cpp` files**, **~50 `.h` files** in `src/`
- **21 design/plan documents** in `plans/`
- **4 demo cartridges** (level editor, duck, cube garden, template)
- **6 custom scripts** in `src/scripts/custom/`
- **External deps**: ImGui, cJSON, cgltf, stb_image (vendored), optional KTX2

---

## Code Style

| Kind | Convention | Example |
|---|---|---|
| Types / structs | PascalCase | `LEEntity`, `ComponentArrays` |
| Functions | PascalCase | `CreateLEEntity`, `DrawFrame` |
| Variables / fields | snake_case | `entity_count`, `mesh_index` |
| Constants / macros | ALL_CAPS | `MAX_MESHES`, `LOG_ERROR` |
| Global singletons | `g_` prefix | `g_editor_state`, `g_camera_system` |

### Rules

- **C-style C++**: No OOP, no classes, no templates, no STL
- **Memory**: `malloc`/`free`, never `new`/`delete`; `NULL` not `nullptr`
- **Logging**: `LOG_ERROR` (always on), `LOG_SYSTEM` (`-DDEBUG_SYSTEM`), `LOG_INPUT` (`-DDEBUG_INPUT`), `LOG_TEST` (`-DDEBUG_TEST`)
- **macOS**: `#define GL_SILENCE_DEPRECATION` at top of files

---

## What's NOT Yet Implemented (Roadmap)

### Phase 1: Core UX (Immediate Value)

| Feature | Status | Notes |
|---|---|---|
| **ImGuizmo 3D gizmos** | Not started | Transform editing is keyboard/property panel only |
| **Drag & Drop** | Not started | Asset assignment uses text fields/dropdowns |
| **Selection outlines** | Not started | No visual feedback for selected entities in viewport |
| **Component icons/billboards** | Not started | Lights, cameras, spawn points have no visual indicator |
| **ImGui Docking** | Not started | Fixed/floating window layout |

### Phase 2: Architecture Refactor

| Feature | Status | Notes |
|---|---|---|
| **Component metadata/reflection** | Not started | Property panel is hardcoded per component type |
| **Scene Graph in UI** | Not started | Hierarchy exists in data but entity list is flat |
| **Prefab/Template system** | Not started | No reusable entity templates |

### Phase 3: Advanced Tooling

| Feature | Status | Notes |
|---|---|---|
| **Visual Scripting** | Not started | Node-based logic editor |
| **Terrain/Heightmap** | Not started | No terrain system exists at all |
| **Animation Timeline** | Not started | No keyframe/sequencer system |

### Partially Implemented / Placeholders

| Feature | Status | Notes |
|---|---|---|
| **Entity origin markers** | Placeholder | Toggle exists in debug panel, rendering not implemented |
| **Entity bounding boxes** | Placeholder | Toggle exists in debug panel, rendering not implemented |
| **Camera frustum visualization** | Placeholder | Toggle exists in debug panel, rendering not implemented |
| **Particle systems** | Not started | Listed as future enhancement |
| **UI/HUD overlay** | Not started | Listed as future enhancement |

---

## Key Files Reference

| File | Purpose |
|------|---------|
| `src/rami.h/cpp` | Framework init/update/cleanup |
| `src/game.cpp` | Cartridge registration, game entry point |
| `src/vulkan.cpp` | Vulkan renderer (instancing, PBR materials) |
| `src/main.cpp` | Entry point |
| `src/math_util.h/cpp` | mat4, vec3, vec4 math |
| `src/gltf_loader.h/cpp` | cgltf to Vulkan mesh/material/texture upload |
| `src/window.h/cpp` | GLFW window wrapper |
| `src/imgui_integration.h/cpp` | ImGui to Vulkan/GLFW bridge |
| `src/cartridge.h/cpp` | Cartridge manager |
| `src/log.h` | LOG_ERROR / LOG_SYSTEM / LOG_INPUT / LOG_TEST |
| `src/camera.h/cpp` | Legacy free-fly camera |
| `src/entity.h/cpp` | Legacy entity manager |
| `src/core/le_entity.h/cpp` | Level editor entity system |
| `src/core/component.h/cpp` | All ECS component definitions + SOA arrays |
| `src/core/game_manager.h/cpp` | System registry, event queue, game state |
| `src/core/model_cache.h/cpp` | glTF model cache (path to GLTFModel) |
| `src/core/entity_hierarchy.h/cpp` | Parent-child transforms |
| `src/core/entity_reference.h/cpp` | Safe cross-entity references |
| `src/core/event.h/cpp` | Event types and queue |
| `src/systems/camera_system.h/cpp` | Editor cam + level cam |
| `src/systems/light_system.h/cpp` | Lighting UBO upload |
| `src/systems/physics_system.h/cpp` | AABB/Sphere/Capsule collision |
| `src/systems/script_system.h/cpp` | Script init/update/cleanup, hot-reload |
| `src/systems/event_system.h/cpp` | Event dispatch |
| `src/systems/transition_system.h/cpp` | Level transitions |
| `src/editor/editor_state.h/cpp` | Global EditorState, selection, tools |
| `src/editor/editor_ui.h/cpp` | ImGui panels |
| `src/editor/debug_render.h/cpp` | Debug line rendering |
| `src/editor/asset_browser.h/cpp` | Asset browser panel |
| `src/editor/undo_redo.h/cpp` | Undo/redo system |
| `src/editor/entity_picker.h/cpp` | Viewport entity picking |
| `src/level/level_data.h/cpp` | LevelData structure |
| `src/level/level_loader.cpp` | JSON to LevelData |
| `src/level/level_saver.cpp` | LevelData to JSON |
| `src/level/world_graph.h/cpp` | Multi-level graph, transitions |
| `src/project/project_data.h/cpp` | ProjectData |
| `src/project/project_manager.h/cpp` | Project management |
| `src/input/input_manager.h/cpp` | Context-based input |
| `src/cartridges/level_editor_cartridge.cpp` | Level editor implementation |
| `src/cartridges/duck_cartridge.cpp` | Duck demo |
| `src/cartridges/cube_garden_cartridge.cpp` | Cube demo |
| `src/cartridges/template_cartridge.cpp` | Starter template |
| `src/cartridges/game_cartridges.cpp` | Registration of all cartridges |
| `src/scripts/builtin_scripts.h/cpp` | Built-in scripts |
| `src/scripts/script_registry.h/cpp` | Script registration |
| `src/scripts/custom_scripts.h/cpp` | Custom script loader |
| `src/platform/file_dialog_mac.mm` | macOS native file dialogs |

---

## Dependencies

| Dependency | Location | Purpose |
|---|---|---|
| **GLFW** | Homebrew (`brew install glfw`) | Window/input management |
| **Vulkan SDK** | LunarG SDK | Rendering + glslc shader compiler |
| **ImGui** | `external/imgui/` | Editor UI |
| **cgltf** | `external/cgltf.h` | glTF model loading |
| **stb_image** | `external/stb_image.h` | Texture loading |
| **cJSON** | `external/cjson/` | Level JSON serialization |
| **KTX-Software** | Optional (`external/ktx/`) | KTX2 texture/cubemap support |

---

## Related Documentation

| File | Content |
|---|---|
| `README.md` | Overview, build instructions, architecture summary |
| `ARCHITECTURE.md` | Detailed architecture, rendering setup, ECS design, conventions |
| `CLAUDE.md` | AI assistant guidance, key files, code style |
| `AGENTS.md` | Code style rules |
| `PROGRESS.md` | Development progress log (multi-entity rendering, debug panel) |
| `CARTRIDGE_SYSTEM_PLAN.md` | Cartridge system design and implementation progress |
| `plans/` | 21 design/plan documents for various subsystems |
| `docs/` | Additional design documents (camera, scripts, IBL, etc.) |