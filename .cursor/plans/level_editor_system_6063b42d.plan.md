---
name: Level Editor System
overview: Build a full-featured level editor cartridge with visual entity placement, property editing, asset browser, JSON serialization, and a behavior system for entity logic.
todos:
  - id: fix-segfault
    content: Debug and fix segmentation fault on startup
    status: completed
  - id: phase1-game-manager
    content: Create GameManager struct and system registration/execution
    status: completed
  - id: phase2-component-system
    content: Implement SOA component arrays with ComponentHeader
    status: completed
  - id: phase3-entity-system
    content: Build entity table with role, name/tag lookup
    status: completed
  - id: phase4-level-json
    content: Add cJSON, implement level save/load
    status: completed
  - id: phase5-camera-system
    content: Implement all camera modes as a System
    status: completed
  - id: phase6-editor-mode
    content: Editor state, toggle, selection, property panel
    status: completed
  - id: phase7-script-system
    content: Script registration, lifecycle callbacks
    status: completed
  - id: phase8-event-system
    content: Event queue, dispatch, hybrid callbacks
    status: pending
  - id: phase9-physics
    content: Collision detection, trigger volumes
    status: pending
  - id: phase10-world-graph
    content: Multi-level, transitions, persistent entities
    status: pending
  - id: phase11-asset-browser
    content: Model scanning and placement UI
    status: pending
  - id: phase12-polish
    content: Undo/redo, multi-select, grid snapping
    status: pending
---

# Level Editor System (Revised)

## Overview

A level editor system with visual entity placement, component-based architecture, native C scripting, and a Game Manager that orchestrates all systems. Supports 2D and 3D modes, JSON save/load, and multi-level worlds with transitions.

## Architectural Decisions

| Decision | Choice |

|----------|--------|

| Entity Model | Free composition with EntityRole for compatibility |

| Entity Lookup | Name (unique) + Tag (grouping) |

| Component Storage | Per-type arrays (SOA) |

| Script Events | Hybrid: direct callbacks + generic event handler |

| JSON Library | cJSON |

| Editor Camera | Switchable (editor fly-cam / level camera preview) |

| Existing Code | Replace EntityManager with new system |

---

## Core Architecture

```mermaid
graph TB
    subgraph gameloop [Game Manager]
        InputSys[InputSystem]
        ScriptSys[ScriptSystem]
        PhysicsSys[PhysicsSystem]
        EventSys[EventDispatchSystem]
        CameraSys[CameraSystem]
        RenderSys[RenderSystem]
        InputSys --> ScriptSys --> PhysicsSys --> EventSys --> CameraSys --> RenderSys
    end
    
    subgraph components [Component Arrays SOA]
        TransformArr[Transform Array]
        RenderArr[Render Array]
        ScriptArr[Script Array]
        ColliderArr[Collider Array]
    end
    
    subgraph entities [Entity Table]
        EntityTable[Entity ID -> Component Indices]
    end
    
    gameloop --> EntityTable
    EntityTable --> components
```

---

## Entity System

### Entity Structure

```c
enum EntityRole {
    Role_Scene,      // Gravity, Background, Camera, Lights, Bounds
    Role_Prop,       // Trees, rocks, platforms, items
    Role_Character,  // Player, enemies, NPCs
    Role_System      // SpawnPoints, Triggers, Waypoints, Transitions
};

struct Entity {
    int id;                  // Unique ID
    char name[64];           // Unique name for lookup
    char tag[32];            // Grouping tag (multiple can share)
    enum EntityRole role;    // Determines valid components
    int component_mask;      // Bitfield of which components attached
    int component_indices[Component_Count];  // Index into each component array
};
```

### Component Compatibility

| Component | Scene | Prop | Character | System |

|-----------|-------|------|-----------|--------|

| Transform | Yes | Yes | Yes | Yes |

| Render | - | Yes | Yes | - |

| Script | - | Yes | Yes | - |

| Collider | - | Yes | Yes | Yes |

| Camera | Yes | - | - | - |

| Gravity | Yes | - | - | - |

| Background | Yes | - | - | - |

| SpawnPoint | - | - | - | Yes |

| Transition | - | - | - | Yes |

---

## Component System (SOA Storage)

```c
// Each component type has its own array
struct ComponentArrays {
    struct TransformComponent transforms[MAX_ENTITIES];
    struct RenderComponent renders[MAX_ENTITIES];
    struct ScriptComponent scripts[MAX_ENTITIES];
    struct ColliderComponent colliders[MAX_ENTITIES];
    struct CameraComponent cameras[MAX_SCENE_ENTITIES];
    struct GravityComponent gravities[1];  // Singleton
    struct BackgroundComponent backgrounds[1];  // Singleton
    // ... etc
    
    int transform_count;
    int render_count;
    // ... etc
};

// All components have header
struct ComponentHeader {
    enum ComponentType type;
    enum ComponentCategory category;
    int enabled;
    int editor_only;
};
```

---

## Script System

### Script Definition

```c
typedef void (*ScriptInitFunc)(Entity* self);
typedef void (*ScriptUpdateFunc)(Entity* self, float dt);
typedef void (*ScriptCleanupFunc)(Entity* self);
typedef void (*ScriptTriggerFunc)(Entity* self, Entity* other);
typedef void (*ScriptCollisionFunc)(Entity* self, Entity* other, CollisionInfo* info);
typedef void (*ScriptEventFunc)(Entity* self, Event* event);

struct ScriptInfo {
    char name[64];
    
    // Lifecycle
    ScriptInitFunc init;
    ScriptUpdateFunc update;
    ScriptCleanupFunc cleanup;
    
    // Direct callbacks (common events)
    ScriptTriggerFunc on_trigger_enter;
    ScriptTriggerFunc on_trigger_exit;
    ScriptCollisionFunc on_collision;
    
    // Generic handler (custom events)
    ScriptEventFunc on_event;
    
    // Editor metadata
    char param_names[8][32];
    int param_count;
};

struct ScriptComponent {
    struct ComponentHeader header;
    char script_name[64];
    float params[16];
};
```

---

## Game Manager

### System Execution Order

```c
struct GameManager {
    struct System systems[MAX_SYSTEMS];
    int system_count;
    int paused;  // Edit mode pauses systems
    struct EventQueue event_queue;
};

// Built-in systems (in order)
// 1. InputSystem (priority 0)
// 2. ScriptSystem - calls update() (priority 10)
// 3. PhysicsSystem - movement, collision detection (priority 20)
// 4. EventDispatchSystem - delivers queued events (priority 25)
// 5. TransitionSystem - checks level transitions (priority 30)
// 6. CameraSystem - updates camera (priority 40)
// 7. AudioSystem - plays sounds (priority 50)
// 8. RenderSystem - draws everything (priority 100)
```

### Event Flow

1. PhysicsSystem detects collision → queues Event_Collision
2. EventDispatchSystem dequeues events → calls on_collision() callbacks
3. Custom events → calls on_event() handler

---

## Level Data

### JSON Format (using cJSON)

```json
{
  "name": "Forest Clearing",
  "id": "forest_01",
  "version": 1,
  "mode": "3D",
  "entities": [
    {
      "name": "MainCamera",
      "tag": "",
      "role": "scene",
      "components": {
        "transform": { "position": [0, 5, 10] },
        "camera": { "type": "orbital", "fov": 60, "is_active": true }
      }
    },
    {
      "name": "Player",
      "tag": "player",
      "role": "character",
      "persistent": true,
      "components": {
        "transform": { "position": [0, 1, 0] },
        "render": { "model": "Player.glb" },
        "collider": { "type": "capsule", "height": 2, "radius": 0.5 },
        "script": { "name": "PlayerController", "params": [] }
      }
    }
  ]
}
```

---

## Editor Mode

### Editor State

```c
struct EditorState {
    int active;                    // Edit mode on/off
    int use_editor_camera;         // Editor cam vs level cam preview
    struct Camera editor_camera;   // Free-fly editor camera
    
    EntityHandle selected;
    EntityHandle multi_selection[32];
    int multi_select_count;
    
    enum { Tool_Select, Tool_Move, Tool_Rotate, Tool_Scale } tool;
    int snap_to_grid;
    float grid_size;
    
    char current_level_path[256];
    int unsaved_changes;
};
```

### Editor Features

- Tab to toggle edit/play mode
- Play mode: Game Manager runs all systems
- Edit mode: Game Manager paused, free camera, select/modify entities
- Camera toggle: Switch between editor fly-cam and level camera preview

---

## Implementation Phases

| Phase | Deliverable | Description |

|-------|-------------|-------------|

| 1 | Game Manager | System registration, execution order, pause/resume |

| 2 | Component System | SOA arrays, ComponentHeader, entity-component mapping |

| 3 | Entity System | Entity table, roles, name/tag lookup |

| 4 | Level Data + JSON | cJSON integration, save/load levels |

| 5 | Camera System | All camera modes as a System |

| 6 | Editor Mode | Toggle, selection, property panel, entity list |

| 7 | Script System | Registration, lifecycle, direct callbacks |

| 8 | Event System | Event queue, dispatch, custom events |

| 9 | Physics/Colliders | Collision detection, trigger volumes |

| 10 | World Graph | Multiple levels, transitions, persistent entities |

| 11 | Asset Browser | Model scanning, placement |

| 12 | Polish | Undo/redo, multi-select, grid snap |

---

## File Structure

```
src/
├── core/
│   ├── game_manager.h/.cpp     # System orchestration
│   ├── entity.h/.cpp           # Entity table, lookup
│   ├── component.h/.cpp        # Component arrays (SOA)
│   └── event.h/.cpp            # Event queue, dispatch
├── systems/
│   ├── input_system.cpp
│   ├── script_system.cpp
│   ├── physics_system.cpp
│   ├── camera_system.cpp
│   └── render_system.cpp
├── scripts/
│   ├── script_registry.h/.cpp  # Built-in script registration
│   ├── player_controller.cpp
│   ├── enemy_ai.cpp
│   └── ...
├── editor/
│   ├── editor_state.h/.cpp
│   ├── property_panel.cpp
│   ├── entity_list.cpp
│   └── asset_browser.cpp
├── level/
│   ├── level_data.h
│   ├── level_loader.cpp
│   └── level_saver.cpp
└── external/
    └── cjson/
        ├── cJSON.h
        └── cJSON.c
```

---

## Key Decisions Summary

1. **Everything is an Entity** with free component composition
2. **EntityRole** enforces component compatibility (Scene/Prop/Character/System)
3. **SOA Storage** for cache-efficient system iteration
4. **Game Manager** orchestrates system execution order
5. **Hybrid Events** - direct callbacks for common, generic handler for custom
6. **Persistent Tag** - entities survive level transitions
7. **Editor as Mode** - toggle within any cartridge, not separate
8. **cJSON** for simple, maintainable JSON handling

---

## Progress Tracker

### Phase Status Overview

| Phase | Name | Status | Started | Completed |

|-------|------|--------|---------|-----------|

| 1 | Game Manager | 🟢 Completed | Dec 10, 2025 | Dec 10, 2025 |

| 2 | Component System | 🟢 Completed | Dec 10, 2025 | Dec 10, 2025 |

| 3 | Entity System | 🟢 Completed | Dec 10, 2025 | Dec 10, 2025 |

| 4 | Level Data + JSON | 🟢 Completed | Dec 10, 2025 | Dec 10, 2025 |

| 5 | Camera System | 🟢 Completed | Dec 10, 2025 | Dec 10, 2025 |

| 6 | Editor Mode | 🟢 Completed | Dec 10, 2025 | Dec 10, 2025 |

| 7 | Script System | 🟢 Completed | Dec 10, 2025 | Dec 10, 2025 |

| 8 | Event System | 🔴 Not Started | - | - |

| 9 | Physics/Colliders | 🔴 Not Started | - | - |

| 10 | World Graph | 🔴 Not Started | - | - |

| 11 | Asset Browser | 🔴 Not Started | - | - |

| 12 | Polish | 🔴 Not Started | - | - |

**Legend:** 🔴 Not Started | 🟡 In Progress | 🟢 Completed

---

### Phase 1: Game Manager

**Status:** 🟢 Completed

**Objectives:**

- [x] Create `GameManager` struct
- [x] Implement system registration
- [x] Implement system execution order
- [x] Add pause/resume functionality

**Files Created/Modified:**

- `src/core/game_manager.h` - GameManager struct, System struct, event queue
- `src/core/game_manager.cpp` - Implementation with priority sorting

**Notes:**

- Systems are sorted by priority (lower runs first)
- Includes event queue for physics/collision events
- Supports editor_only and play_only system flags

---

### Phase 2: Component System

**Status:** 🟢 Completed

**Objectives:**

- [x] Define `ComponentHeader` struct
- [x] Create SOA component arrays
- [x] Implement entity-component mapping
- [x] Define all component types

**Files Created/Modified:**

- `src/core/component.h` - ComponentHeader, all component types (Transform, LERenderComponent, Script, Collider, Camera, etc.)
- `src/core/component.cpp` - Component initialization functions

**Notes:**

- LERenderComponent renamed to avoid conflict with old entity.h
- Includes gravity and background singletons
- All collider shapes (box, sphere, capsule) supported

---

### Phase 3: Entity System

**Status:** 🟢 Completed

**Objectives:**

- [x] Create `Entity` struct with roles
- [x] Implement entity table
- [x] Add name lookup (unique)
- [x] Add tag lookup (grouping)

**Files Created/Modified:**

- `src/core/le_entity.h` - LEEntity struct with roles, LEEntityTable, LEEntityHandle
- `src/core/le_entity.cpp` - Entity CRUD, lookup functions, component compatibility

**Notes:**

- EntityRole enforces component compatibility (Scene/Prop/Character/System)
- Unique names enforced, tags for grouping
- Generation-based handles for safe references

---

### Phase 4: Level Data + JSON

**Status:** 🟢 Completed

**Objectives:**

- [x] Add cJSON library to external/
- [x] Define level JSON format
- [x] Implement level loader
- [x] Implement level saver

**Files Created/Modified:**

- `external/cjson/cJSON.h` - cJSON library header
- `external/cjson/cJSON.c` - cJSON library source
- `src/level/level_data.h` - LevelData struct, helper functions
- `src/level/level_data.cpp` - Level initialization, entity creation helpers
- `src/level/level_loader.cpp` - JSON parsing, entity/component deserialization
- `src/level/level_saver.cpp` - JSON serialization, file output

**Notes:**

- Full component serialization/deserialization
- Helper functions for common entity types (Prop, Character, Camera, etc.)

---

### Phase 5: Camera System

**Status:** 🟢 Completed

**Objectives:**

- [x] Implement camera as a System
- [x] Support orbital camera mode
- [x] Support fly camera mode
- [x] Support follow camera mode

**Files Created/Modified:**

- `src/systems/camera_system.h` - CameraSystemState, camera control functions
- `src/systems/camera_system.cpp` - Camera update logic, view/projection matrices

**Notes:**

- Editor camera separate from level cameras
- Supports switching between editor and level camera preview
- WASD movement, mouse look controls

---

### Phase 6: Editor Mode

**Status:** 🟢 Completed

**Objectives:**

- [x] Create `EditorState` struct
- [x] Implement edit/play toggle (Tab)
- [x] Add entity selection
- [x] Build property panel UI
- [x] Build entity list UI

**Files Created/Modified:**

- `src/editor/editor_state.h` - EditorState struct, tool enums, editor functions
- `src/editor/editor_state.cpp` - Selection, mode toggle, entity operations
- `src/editor/editor_ui.h` - UI function declarations
- `src/editor/editor_ui.cpp` - ImGui panels (entity list, properties, level settings)
- `src/cartridges/level_editor_cartridge.h` - Cartridge interface
- `src/cartridges/level_editor_cartridge.cpp` - Full level editor cartridge

**Notes:**

- Tab toggles editor/play mode
- Tool shortcuts: Q=Select, W=Move, E=Rotate, R=Scale
- Grid snapping support
- Multi-select with Ctrl+click

---

### Phase 7: Script System

**Status:** 🟢 Completed

**Objectives:**

- [x] Define `ScriptInfo` struct
- [x] Create script registry
- [x] Implement lifecycle callbacks (init/update/cleanup)
- [x] Implement direct callbacks (trigger/collision)

**Files Created/Modified:**

- `src/scripts/script_registry.h` - ScriptInfo struct, ScriptParamDef, registry functions
- `src/scripts/script_registry.cpp` - Registry implementation, parameter helpers
- `src/scripts/builtin_scripts.h` - Built-in script declarations
- `src/scripts/builtin_scripts.cpp` - Rotator, Oscillator, PlayerController, LookAt, TriggerZone scripts
- `src/systems/script_system.h` - ScriptSystemState, system functions
- `src/systems/script_system.cpp` - Script lifecycle management, callback dispatching

**Notes:**

- Scripts are registered by name with callbacks for init/update/cleanup
- Direct callbacks for trigger_enter/exit/stay and collision
- Generic on_event handler for custom events
- Editor metadata for parameters (float/int/bool/vec3) with min/max/description
- Script runtime data allocation via script_data_size
- Built-in scripts: Rotator, Oscillator, PlayerController, LookAt, TriggerZone

**Testing Verified (Dec 10, 2025):**

- ✅ Script registry initializes correctly
- ✅ All 5 built-in scripts register successfully
- ✅ ScriptSystem registers with priority 10 (runs before CameraSystem)
- ✅ Systems properly sorted by priority
- ✅ Level Editor Cartridge initializes with script system
- ✅ App runs without crashes

---

### Phase 8: Event System

**Status:** 🔴 Not Started

**Objectives:**

- [ ] Create event queue
- [ ] Implement event dispatch system
- [ ] Add custom event support via on_event handler
- [ ] Define built-in event types

**Files Created/Modified:**

- (none yet)

**Notes:**

- (none yet)

---

### Phase 9: Physics/Colliders

**Status:** 🔴 Not Started

**Objectives:**

- [ ] Implement collision detection
- [ ] Add trigger volume support
- [ ] Queue collision events
- [ ] Support basic collider shapes (box, sphere, capsule)

**Files Created/Modified:**

- (none yet)

**Notes:**

- (none yet)

---

### Phase 10: World Graph

**Status:** 🔴 Not Started

**Objectives:**

- [ ] Support multiple levels
- [ ] Implement level transitions
- [ ] Add persistent entity support
- [ ] Create world graph structure

**Files Created/Modified:**

- (none yet)

**Notes:**

- (none yet)

---

### Phase 11: Asset Browser

**Status:** 🔴 Not Started

**Objectives:**

- [ ] Scan assets/models directory
- [ ] Build asset browser UI
- [ ] Implement drag-and-drop placement
- [ ] Show model previews

**Files Created/Modified:**

- (none yet)

**Notes:**

- (none yet)

---

### Phase 12: Polish

**Status:** 🔴 Not Started

**Objectives:**

- [ ] Implement undo/redo
- [ ] Add multi-select support
- [ ] Add grid snapping
- [ ] Polish UI/UX

**Files Created/Modified:**

- (none yet)

**Notes:**

- (none yet)

---

## Session Log

| Date | Phase | Work Done |

|------|-------|-----------|

| Dec 10, 2025 | 1-6 | Implemented core level editor system: GameManager, Components, Entity system, JSON save/load, Camera, Editor UI. Build succeeds but runtime segfault - see Known Issues below. |

| Dec 10, 2025 | 7 | Implemented Script System: ScriptInfo struct, script registry, lifecycle callbacks (init/update/cleanup), direct callbacks (trigger/collision), and built-in scripts (Rotator, Oscillator, PlayerController, LookAt, TriggerZone). Segfault fixed. Testing verified all 5 scripts register, system priority sorting works, and app runs without crashes. |

---

## Known Issues

### Segmentation Fault on Startup (Dec 10, 2025)

**Status:** 🟢 Resolved

**Symptom:** App crashed with `Segmentation fault: 11` after Level Editor Cartridge initialized.

**Resolution:** Issue was fixed (user confirmed working).

---

## Current Status

**Status:** ✅ Active Development

Phases 1-7 completed. Ready to proceed with Phase 8 (Event System).