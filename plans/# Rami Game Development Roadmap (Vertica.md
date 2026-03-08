# Rami Game Development Roadmap (Vertical Slice)

**Purpose:** A persistent reference for turning the current Rami engine + Level Editor into a bare-bones but functional 3D game framework with **levels, objectives, dialogue**, and **level transitions**.

---

## 0) North Star (what “done” means)

A playable “vertical slice” **inside the existing Level Editor Play mode** where you can:

- Load/create a level in the editor, press **Tab** to enter Play mode
- Control a **first-person flycam** (WASD + QE, RMB-look)
- Complete **event-driven objectives** shown on a HUD
- Trigger **linear dialogue** with NPCs (prompt + Next/End UI)
- Transition between levels using existing **TransitionComponent / WorldGraph**

**Decisions locked for first pass**
- Player style: **First-person flycam**
- Dialogue: **Linear text + Next**
- Objectives: **Event-driven checklist**
- IDs for content references: **Numeric IDs**
- Runtime environment: **Inside Level Editor Play mode** (not a separate game cartridge yet)

---

## 1) Current architecture snapshot (key systems)

### Entry + main loop
- `src/main.cpp` → `InitRami()` → loop calls `RamiUpdate()` → `RamiCleanup()`
- `src/rami.cpp`:
  - Loads `./build/librami_game.dylib` via `LoadScriptLibrary(...)`
  - That library registers scripts + cartridges (hot-reload capable)

### Cartridges (modes)
- `src/cartridges/game_cartridges.cpp` registers:
  - `Level Editor` cartridge (default)
  - plus demo cartridges

### Level Editor + play toggle
- `src/cartridges/level_editor_cartridge.cpp`:
  - `Tab` toggles editor vs play mode (via `EditorToggleMode(...)`)
  - Systems run through `GameManager` (camera, light, script, physics, event, transition)

- `src/editor/editor_state.cpp`:
  - `SetEditorActive(...)`:
    - Sets `GameManager` editor/play state
    - Pauses gameplay in editor mode
    - Switches input contexts (Editor/Camera vs Play)

### ECS + level data
- `src/core/le_entity.h`: entities, roles, tags, persistent flag, hierarchy indices
- `src/core/component.h`: components + SOA storage (`ComponentArrays`)
- `src/level/level_data.h/.cpp`: `LevelData` holds `LEEntityTable` + `ComponentArrays`
- `src/level/level_loader.cpp` + `src/level/level_saver.cpp`: JSON load/save for levels

### Scripts + events
- `src/systems/script_system.cpp` (play-only):
  - Initializes scripts when entering play mode
  - Iterates entities with `Component_Script`

- `src/core/event.h/.cpp` + `src/systems/event_system.cpp` (play-only):
  - Physics/trigger events feed script callbacks
  - Generic events call per-entity `on_event`

### Level transitions
- `src/systems/transition_system.cpp` (play-only):
  - Checks pending transitions, calls `ProcessTransition(...)`

- `src/level/world_graph.h/.cpp`:
  - Registers levels, processes transitions, restores persistent entities
  - Queues `Event_LevelStart` after transition

---

## 2) Gameplay conventions (first vertical slice)

### “Player” definition (for triggers/objectives/dialogue)
For the first pass:
- The **active level camera entity** is treated as the player.
- It must have:
  - `tag == "player"`
  - a `ColliderComponent` (trigger interactions rely on collisions/triggers)

### Authoring conventions
- NPC talk zones and objective zones are **trigger colliders** (`ColliderComponent.is_trigger = 1`)
- “Interact” key for first pass: **F** (edge-detected)

---

## 3) Data formats (content on disk)

All content files are stored under the **project root** (`ProjectData.root_path`).

### Objectives
File:
- `<project_root>/objectives/<level_id>.json`

Schema:
```json
{
  "objectives": [
    { "id": 1, "text": "Talk to the mechanic" },
    { "id": 2, "text": "Reach the exit door" }
  ]
}
