# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Build Commands

- **Build and run**: `./build_mac.sh`
- **Debug builds**:
  - `./build_mac_debug_system.sh` - Enable system logging
  - `./build_mac_debug_input.sh` - Enable input logging
  - `./build_mac_debug_test.sh` - Enable test logging
  - `./build_mac_debug_all.sh` - Enable all debug logging
- **Manual build**: `cmake -S . -B build && cmake --build build && ./build/rami`

### Shader Compilation

The build script (`./build_mac.sh`) auto-compiles shaders when source files change. For manual compilation:
```bash
cd shaders/
glslc -fshader-stage=vertex vert.glsl -o vert.spv
glslc -fshader-stage=fragment frag.glsl -o frag.spv
glslc -fshader-stage=vertex debug_line.vert -o debug_line.vert.spv
glslc -fshader-stage=fragment debug_line.frag -o debug_line.frag.spv
```

## Architecture Overview

"Rami" is a **Vulkan game framework** with a built-in **level editor**. Uses **C-style patterns** compiled as C++.

### Global Singleton

All state is accessed via the global `rami` pointer:
```c
extern struct Rami* rami;  // Defined in rami.h
```

Contains: window, Vulkan context, entity manager, camera, cartridge manager, and ImGui state.

### Cartridge System

Cartridges are self-contained game modes that can be hot-swapped at runtime:

```c
// Register a cartridge (in game.cpp)
RegisterCartridge(&rami->cartridgeManager, "My Game",
                  MyInit, MyUpdate, MyRender, MyInput, MyCleanup);

// Switch cartridges
RequestCartridgeSwitch(&rami->cartridgeManager, cartridge_index);
```

**Available cartridges**: `src/cartridges/`
- `level_editor_cartridge` - Full level editor with entity manipulation
- `duck_cartridge` - Duck demo
- `cube_garden_cartridge` - Cube demo
- `template_cartridge` - Starter template

### Level Editor Architecture

The level editor (`level_editor_cartridge`) is the primary development tool:

**Core Systems** (`src/core/`):
- `game_manager.h` - Orchestrates all systems, event queue, editor/play mode
- `le_entity.h` - Level editor entity system (separate from legacy `entity.h`)
- `component.h` - ECS components: Transform, Render, Script, Collider, Camera, SpawnPoint, Transition

**Editor** (`src/editor/`):
- `editor_state.h` - Selection, tools (Move/Rotate/Scale), UI panels
- `editor_ui.cpp` - ImGui panels: entity list, property inspector, level settings
- `asset_browser.cpp` - Asset management UI
- `undo_redo.cpp` - Undo/redo system
- `debug_render.cpp` - Grid, axes, bounding boxes, camera frustum visualization

**Level Data** (`src/level/`):
- `level_data.h` - Level structure with entities and components
- `level_loader.cpp` / `level_saver.cpp` - JSON serialization via cJSON
- `world_graph.cpp` - Level-to-level transitions

**Systems** (`src/systems/`):
- `camera_system.cpp` - Editor camera vs level camera, F1 to toggle
- `light_system.cpp` - Dynamic point/directional/spot lights, IBL integration
- `physics_system.cpp` - Collision detection
- `script_system.cpp` - Runtime scripting
- `event_system.cpp` - Event dispatch
- `transition_system.cpp` - Level transitions

### Camera Controls (Level Editor)

| Key | Action |
|-----|--------|
| W/A/S/D | Move forward/left/backward/right |
| C/V | Move up/down |
| Right Mouse + Move | Rotate camera |
| F1 | Toggle editor/level camera |
| F3 | Toggle debug panel |

### Component System

Components use SOA (struct of arrays) layout in `ComponentArrays`:
- `TransformComponent` - Position, rotation, scale
- `LERenderComponent` - Model path, mesh/material indices, color
- `ColliderComponent` - Box/Sphere/Capsule with trigger support
- `CameraComponent` - Free/Orbital/Follow/Fixed modes
- `ScriptComponent` - Script name and parameters
- `SpawnPointComponent` / `TransitionComponent` - Level flow

### Event System

```c
struct Event event = {0};
event.type = Event_Collision;
event.entity_a = entity_id_1;
event.entity_b = entity_id_2;
QueueEvent(&game_manager, &event);
```

Event types: Collision, Trigger, Damage, Interact, StateEnter/Exit, LevelStart/End, Custom

### Rendering Pipeline

The Vulkan renderer (`src/vulkan.cpp`) uses:

- **Instanced rendering** - Batch up to 10,000 instances per draw call
- **PBR materials** - Base color, metallic/roughness, normal, occlusion, emissive textures
- **IBL (Image-Based Lighting)** - Prefiltered environment cubemaps loaded from KTX2 files

Key functions:
```c
// Instanced rendering batch
BeginInstanceBatch();
AddInstance(model_matrix, color, material_id);
EndInstanceBatch();

// Material creation
int32_t mat_id = CreatePBRMaterial(base_tex, mr_tex, normal_tex, ...);

// Environment lighting
SetEnvironmentPrefilteredFromDirectory("assets/env/my_env");
```

IBL assets are generated using Filament's `cmgen` tool (see `tools/build_ibl.sh`).

## Code Style Requirements

**C-style C++**:
- Use `malloc`/`free`, `NULL`, `printf`/`fprintf(stderr, ...)`
- Structs with functions, not classes/methods
- Avoid `std::`, templates, OOP
- `#define GL_SILENCE_DEPRECATION` at top for macOS

**Naming**: `CamelCase` for functions/types, `snake_case` for variables/fields

**Debug logging** (`src/log.h`):
- `LOG_ERROR(...)` - Always enabled
- `LOG_SYSTEM(...)` - With `-DDEBUG_SYSTEM`
- `LOG_INPUT(...)` - With `-DDEBUG_INPUT`
- `LOG_TEST(...)` - With `-DDEBUG_TEST`

## Key Files

| File | Purpose |
|------|---------|
| `src/rami.h/cpp` | Framework init/update/cleanup |
| `src/game.cpp` | Cartridge registration, game entry point |
| `src/vulkan.cpp` | Vulkan renderer (instancing, PBR materials) |
| `src/cartridges/level_editor_cartridge.cpp` | Level editor implementation |
| `src/core/game_manager.h` | System orchestration |
| `src/core/component.h` | All ECS component definitions |
| `src/level/level_data.h` | Level structure |

## Dependencies

- **GLFW** (Homebrew): Window/input
- **Vulkan SDK**: Rendering + `glslc` shader compiler
- **ImGui** (`external/imgui/`): Editor UI
- **cgltf** (`external/cgltf.h`): glTF model loading
- **stb_image** (`external/stb_image.h`): Texture loading
- **cJSON** (`external/cjson/`): Level JSON serialization
