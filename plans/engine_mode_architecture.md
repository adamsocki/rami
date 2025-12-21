# Engine Mode Architecture Restructure

## Goal
Restructure the cartridge system to have two top-level engine modes:
- **Edit Mode**: Universal editor that can edit ANY cartridge's content
- **Play Mode**: Selection menu at startup, then runs selected cartridge

## Current State
- Level Editor is a cartridge (index 0, default)
- No way to select mode at startup
- Cartridges don't expose their internal state for editing

## User Requirements
1. Edit Mode can edit content within cartridges AND create new cartridges from templates
2. Play Mode shows selection menu at startup
3. Universal editor works with ANY cartridge (inspecting/modifying entities/state)

---

## Implementation Plan

### Phase 1: Engine Mode Foundation

**New Files:**
- `src/engine_mode.h` - EngineMode enum and EngineModeManager struct
- `src/engine_mode.cpp` - Mode switching logic

**Modify:**
- `src/rami.h` - Add `EngineModeManager engineMode` to Rami struct
- `src/rami.cpp` - Route `RamiUpdate()` based on current engine mode
- `src/main.cpp` - Add command-line args (`--edit`, `--play`)

```c
// src/engine_mode.h
enum EngineMode {
    EngineMode_Edit,    // Universal editor mode
    EngineMode_Play     // Cartridge execution mode
};

struct EngineModeManager {
    enum EngineMode current_mode;
    enum EngineMode pending_mode;
    int selection_menu_active;      // For Play Mode cartridge selection
    int selected_cartridge_index;
};
```

### Phase 2: Play Mode Selection Menu

**New Files:**
- `src/play_mode_menu.h` - Menu interface
- `src/play_mode_menu.cpp` - ImGui cartridge selection UI

**Features:**
- List all registered cartridges with names
- Keyboard navigation (up/down, Enter to select)
- ESC during play returns to selection menu

### Phase 3: Cartridge State Interface

**Modify `src/cartridge.h`** - Add state inspection interface:

```c
// Describes an editable field in a cartridge
struct CartridgeStateField {
    char name[64];
    enum FieldType type;  // Int, Float, Vec3, String, etc.
    void* data_ptr;
    int read_only;
};

// Entity-like object in a cartridge
struct CartridgeEntityInfo {
    char name[64];
    float position[3];
    float rotation[3];
    float scale[3];
    int component_mask;
    void* entity_data;
};

// Complete cartridge state for editor
struct CartridgeStateInfo {
    char cartridge_name[64];
    struct CartridgeEntityInfo* entities;
    int entity_count;
    struct CartridgeStateField* fields;
    int field_count;

    // Callbacks
    void (*on_entity_moved)(int index, float x, float y, float z);
    void (*on_entity_deleted)(int index);
    void (*on_field_changed)(const char* field_name);
    void (*create_entity)(const char* type);
};

// Extended Cartridge struct
struct Cartridge {
    // ... existing fields ...
    CartridgeGetStateInfoFunc get_state_info;  // NULL = not editable
    int supports_editing;
};
```

### Phase 4: Universal Editor

**New Files:**
- `src/editor/universal_editor.h` - Universal editor interface
- `src/editor/universal_editor.cpp` - Main editor implementation
- `src/editor/cartridge_inspector.h` - Cartridge state inspection UI
- `src/editor/cartridge_inspector.cpp` - ImGui panels for cartridge state

**Reuse from existing Level Editor:**
- Camera system (WASD + right-click)
- Grid/axes visualization (`debug_render.cpp`)
- Tool system (Select/Move/Rotate/Scale)
- Undo/redo infrastructure

**Key Pattern:**
```c
void UniversalEditorUpdate(float dt) {
    struct Cartridge* target = GetTargetCartridge();
    if (!target || !target->get_state_info) return;

    struct CartridgeStateInfo* info = target->get_state_info();
    // Use info to render entity list, handle selection, etc.
}
```

### Phase 5: Adapt Existing Cartridges

**New Directory:** `src/cartridge_state_adapters/`

**Adapters to create:**
- `level_adapter.cpp` - Maps `LevelData` to `CartridgeStateInfo`
- `endless_runner_adapter.cpp` - Maps `EndlessRunnerState` to `CartridgeStateInfo`

**Modify existing cartridges:**
- `src/cartridges/level_editor_cartridge.cpp` - Implement `get_state_info`
- `src/cartridges/endless_runner_cartridge.cpp` - Implement `get_state_info`
- `src/cartridges/template_cartridge.cpp` - Basic `get_state_info`

### Phase 6: Cartridge Creation

**New Files:**
- `assets/templates/basic_cartridge/` - Template files

**Features:**
- "New Cartridge" dialog in Edit Mode
- Generate source files from template
- Requires rebuild (log message to user)

---

## Files to Modify

| File | Changes |
|------|---------|
| `src/rami.h` | Add `EngineModeManager` to Rami struct |
| `src/rami.cpp` | Route update based on engine mode |
| `src/cartridge.h` | Add `CartridgeStateInfo` interface |
| `src/cartridge.cpp` | Support optional state info |
| `src/main.cpp` | Command-line arg parsing |
| `src/game.cpp` | Delegate to engine mode manager |
| `CMakeLists.txt` | Add new source files |

## New Files to Create

| File | Purpose |
|------|---------|
| `src/engine_mode.h` | Engine mode enum and manager |
| `src/engine_mode.cpp` | Mode switching logic |
| `src/play_mode_menu.h` | Selection menu interface |
| `src/play_mode_menu.cpp` | ImGui cartridge selection |
| `src/editor/universal_editor.h` | Universal editor interface |
| `src/editor/universal_editor.cpp` | Universal editor implementation |
| `src/editor/cartridge_inspector.h` | State inspection UI |
| `src/editor/cartridge_inspector.cpp` | ImGui panels |
| `src/cartridge_state_adapters/level_adapter.cpp` | Level to StateInfo adapter |
| `src/cartridge_state_adapters/endless_runner_adapter.cpp` | ER to StateInfo adapter |

---

## Backward Compatibility

- Cartridges without `get_state_info` are "play-only" (cannot be edited)
- Existing Level Editor cartridge remains fully functional
- Existing ImGui-based cartridge UIs work in Play Mode

## Implementation Order

1. **Engine Mode Foundation** - Non-breaking, adds new code paths
2. **Play Mode Menu** - Self-contained feature
3. **Cartridge State Interface** - Additive to existing structs
4. **Universal Editor Core** - Reuses existing infrastructure
5. **Adapt Level Editor** - Reference implementation
6. **Adapt Other Cartridges** - Incremental per cartridge
7. **Cartridge Creation** - Optional, can defer
