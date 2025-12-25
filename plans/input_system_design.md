# Input Management System Implementation Plan

## Overview
Implement a centralized Input Management System to replace 40+ scattered `glfwGetKey()` calls with a clean, context-aware action system. This fixes modifier suppression issues (S vs Ctrl+S), enables remappable controls, and provides automatic debouncing.

## Goals
- ✅ Eliminate hardcoded GLFW key checks throughout the level editor
- ✅ Fix modifier suppression (Ctrl+S should not trigger 'S' movement)
- ✅ Enable context-based input (Editor vs Play mode)
- ✅ Provide automatic debouncing (no more manual `last_*_state` variables)
- ✅ Support future remapping and gamepad input

## Architecture

### Core Data Structures

**InputChord**: Represents key + modifier combination
- `key`: GLFW key code, mouse button, or special constant
- `modifiers`: Exact bitmask (0 = no mods, INPUT_MOD_CTRL, INPUT_MOD_SHIFT, etc.)

**InputAction**: Semantic action (e.g., "Save", "MoveForward")
- `name`: Action identifier
- `type`: Button (press once), State (held), or Axis (continuous value)
- `primary_chord` + `secondary_chord`: Two key bindings per action
- `is_active`, `was_active`: Runtime state for edge detection
- `value`: For axis actions (mouse delta)

**InputContext**: Collection of actions for a specific mode
- `name`: "Global", "Editor", "Camera", "Play"
- `priority`: Lower = checked first (Global=0, Editor=10, Camera=20, Play=30)
- `active`: Can be enabled/disabled based on game state
- `actions[]`: Dynamic array of InputActions

**InputManager**: Central coordinator
- `contexts[]`: Dynamic array of all contexts
- Mouse state tracking (position, delta, buttons)
- Modifier state cache (computed once per frame)
- ImGui integration (respects WantCaptureKeyboard/Mouse)

### Key Algorithm: Modifier Suppression

```
When user presses Ctrl+S:
  current_modifiers = INPUT_MOD_CTRL

  "MoveBackward" (bound to S, modifiers=0):
    current_modifiers (CTRL) != chord.modifiers (0) → NO MATCH ✗

  "Save" (bound to S, modifiers=CTRL):
    current_modifiers (CTRL) == chord.modifiers (CTRL) → MATCH ✓
```

Exact modifier matching prevents unwanted triggers!

## File Structure

```
src/input/
├── input_manager.h     [CREATE] - Core API, data structures, function signatures
└── input_manager.cpp   [CREATE] - Implementation, chord matching, update logic
```

## Implementation Phases

### Phase 1: Foundation (Non-Breaking)
**Goal**: Set up infrastructure without breaking existing code

**Tasks**:
1. Create `src/input/input_manager.h` with all struct definitions and function declarations
2. Create `src/input/input_manager.cpp` with full implementation:
   - `InputManager_Init/Cleanup`
   - `InputManager_CreateContext/EnableContext/DisableContext`
   - `InputContext_BindAction/BindButton/BindState/BindMouseDelta`
   - `InputManager_Update` (core update loop with chord matching)
   - `InputManager_GetActionPressed/GetActionState/GetActionReleased/GetAxis`
3. Update `CMakeLists.txt`: Add `src/input/input_manager.cpp` to build
4. Add `InputManager inputManager;` to `LevelEditorCartridgeState` (level_editor_cartridge.cpp:30-41)
5. Add `InputManager_Init(&state->inputManager, rami->window)` in `LevelEditorCartridgeInit` (after line 58)
6. Create `SetupInputBindings(InputManager*)` helper function to bind all actions:
   - Global context: ToggleEditor (Tab)
   - Editor context: Save/SaveAs/Open/Undo/Redo/Delete/Duplicate/Tool1-4/ToggleDebug/ToggleCamera
   - Camera context: MoveForward/Backward/Left/Right/Up/Down/FastMove/LookX/LookY
   - Play context: Same camera bindings
7. Add `InputManager_Cleanup(&state->inputManager)` in `LevelEditorCartridgeCleanup`

**Testing**: Build and run - verify no crashes, existing input still works

---

### Phase 2: Replace Global Context Actions
**Goal**: Migrate Tab toggle to validate core system

**File**: `src/cartridges/level_editor_cartridge.cpp` (LevelEditorCartridgeInput function, lines 295-493)

**Changes**:
1. Add `InputManager_Update(&state->inputManager)` at start of LevelEditorCartridgeInput
2. Replace Tab toggle (lines 299-304):
   ```c
   // OLD: static variable + manual debouncing
   // NEW:
   if (InputManager_GetActionPressed(&state->inputManager, "ToggleEditor")) {
       EditorToggleMode(&state->gameManager);
   }
   ```

**Testing**: Tab toggles editor mode without double-triggering

---

### Phase 3: Replace Editor Context Actions
**Goal**: Migrate all editor shortcuts (bulk of work)

**File**: `src/cartridges/level_editor_cartridge.cpp` (same function)

**Replace**:
- Tool selection (lines 308-320): `GetActionPressed("Tool*")`
- Delete (lines 322-326): `GetActionPressed("Delete") || GetActionPressed("DeleteAlt")`
- Duplicate (lines 328-332): `GetActionPressed("Duplicate")`
- Save/SaveAs (lines 334-358): `GetActionPressed("SaveAs")` then `GetActionPressed("Save")`
- Open (lines 360-373): `GetActionPressed("Open")`
- Undo/Redo (lines 375-391): `GetActionPressed("Undo/Redo")`
- F3/F1 toggles (lines 393-407): `GetActionPressed("ToggleDebug/ToggleCamera")`

**Remove**: All `static int last_*_state` variables (no longer needed)

**Testing**:
- Ctrl+S saves, S alone does NOT save (modifier suppression works!)
- Ctrl+Shift+S prompts save as
- Ctrl+D duplicates, D alone does NOT duplicate
- All shortcuts work correctly
- Typing in ImGui text fields doesn't trigger actions

---

### Phase 4: Replace Camera Movement
**Goal**: Migrate WASD movement and mouse look

**File**: `src/cartridges/level_editor_cartridge.cpp` (same function)

**Editor Mode Camera** (lines 409-440):
```c
// Mouse rotation (lines 409-425)
if (rami->mouseButtonRight) {
    float look_x = InputManager_GetAxis(&state->inputManager, "LookX");
    float look_y = -InputManager_GetAxis(&state->inputManager, "LookY");
    RotateEditorCamera(look_x, look_y);
}

// WASD movement (lines 427-440)
if (rami->mouseButtonRight || g_editor_state.current_tool != Tool_Move) {
    int forward = InputManager_GetActionState(&state->inputManager, "MoveForward");
    int backward = InputManager_GetActionState(&state->inputManager, "MoveBackward");
    int left = InputManager_GetActionState(&state->inputManager, "MoveLeft");
    int right = InputManager_GetActionState(&state->inputManager, "MoveRight");
    int up = InputManager_GetActionState(&state->inputManager, "MoveUp");
    int down = InputManager_GetActionState(&state->inputManager, "MoveDown");

    MoveEditorCamera(forward, backward, left, right, up, down, (float)rami->deltaTime);
}
```

**Play Mode Camera** (lines 470-492):
```c
int forward = InputManager_GetActionState(&state->inputManager, "MoveForward");
// ... same pattern for all directions
MoveLevelCamera(forward, backward, left, right, up, down, (float)rami->deltaTime);

if (rami->mouseButtonLeft || rami->mouseButtonRight) {
    float look_x = InputManager_GetAxis(&state->inputManager, "LookX");
    float look_y = -InputManager_GetAxis(&state->inputManager, "LookY");
    RotateLevelCamera(look_x, look_y);
}
```

**Context Switching**:
Modify `EditorToggleMode` in `src/editor/editor_state.cpp` to enable/disable contexts:
```c
void EditorToggleMode(struct GameManager* gm, struct InputManager* input) {
    g_editor_state.active = !g_editor_state.active;

    if (g_editor_state.active) {
        InputManager_EnableContext(input, "Editor");
        InputManager_EnableContext(input, "Camera");
        InputManager_DisableContext(input, "Play");
    } else {
        InputManager_DisableContext(input, "Editor");
        InputManager_DisableContext(input, "Camera");
        InputManager_EnableContext(input, "Play");
    }

    // ... rest of function
}
```

Update call sites to pass InputManager pointer.

**Testing**:
- Camera moves with WASD in editor and play mode
- Mouse look works correctly
- Ctrl+S doesn't move camera backward (critical test!)
- Tab switches contexts properly

---

### Phase 5: Cleanup & Optimization
**Goal**: Remove obsolete code and polish

**Tasks**:
1. Remove obsolete fields from `LevelEditorCartridgeState`:
   - `int lastTabState`
   - `double lastMouseX/lastMouseY`
   - `int mouseCaptured`
2. Remove obsolete static variables:
   - `last_s_state`, `last_o_state`, `last_z_state`, `last_y_state`, `last_f3_state`, `last_f1_state`
   - `last_x`, `last_y` in play mode
3. Add debug logging with `LOG_INPUT` (if `DEBUG_INPUT` defined)
4. Run full regression test of all inputs

**Testing**: Final smoke test of all features

---

## Critical Files to Modify

| File | Change Type | Lines | Purpose |
|------|-------------|-------|---------|
| `src/input/input_manager.h` | CREATE | - | Core API and data structures |
| `src/input/input_manager.cpp` | CREATE | - | Implementation |
| `CMakeLists.txt` | MODIFY | source list | Add input_manager.cpp to build |
| `src/cartridges/level_editor_cartridge.cpp` | MODIFY | 30-41 | Add InputManager to state |
| `src/cartridges/level_editor_cartridge.cpp` | MODIFY | 58+ | Init/cleanup, SetupInputBindings |
| `src/cartridges/level_editor_cartridge.cpp` | MODIFY | 295-493 | Replace all glfwGetKey calls |
| `src/editor/editor_state.h` | MODIFY | - | Add InputManager* param to EditorToggleMode |
| `src/editor/editor_state.cpp` | MODIFY | - | Context switching in EditorToggleMode |

## Input Action Bindings

### Global Context (Priority 0)
- `ToggleEditor`: Tab

### Editor Context (Priority 10)
- `Save`: Ctrl+S
- `SaveAs`: Ctrl+Shift+S
- `Open`: Ctrl+O
- `Undo`: Ctrl+Z
- `Redo`: Ctrl+Y
- `Delete`: Delete (primary), Backspace (secondary)
- `Duplicate`: Ctrl+D
- `ToolSelect`: 1
- `ToolMove`: 2
- `ToolRotate`: 3
- `ToolScale`: 4
- `ToggleDebug`: F3
- `ToggleCamera`: F1

### Camera Context (Priority 20)
- `MoveForward`: W
- `MoveBackward`: S
- `MoveLeft`: A
- `MoveRight`: D
- `MoveUp`: Q
- `MoveDown`: E
- `FastMove`: Shift
- `LookX`: Mouse Delta X (axis)
- `LookY`: Mouse Delta Y (axis)

### Play Context (Priority 30)
- Same as Camera context (reuses bindings)

## Edge Cases Handled

1. **Modifier Suppression**: Exact modifier matching prevents S from triggering when Ctrl+S is pressed
2. **ImGui Integration**: Automatic keyboard/mouse capture checking prevents typing from moving camera
3. **Window Focus**: Mouse delta reset when window loses focus (prevents camera jitter)
4. **Context Priority**: Sorted by priority each frame - lower values checked first
5. **Debouncing**: Automatic edge detection via `is_active` vs `was_active` state

## Testing Checklist

- [ ] Phase 1: Build succeeds, no crashes
- [ ] Phase 2: Tab toggles mode without double-trigger
- [ ] Phase 3: All editor shortcuts work, **Ctrl+S doesn't move camera**
- [ ] Phase 4: Camera controls work in both modes
- [ ] Phase 5: No memory leaks, all static variables removed

## Success Criteria

✅ All existing input behavior preserved
✅ Ctrl+S saves without triggering camera movement
✅ Typing in ImGui doesn't affect game
✅ Clean API: `InputManager_GetActionPressed("Save")` instead of raw GLFW calls
✅ Remappable foundation for future customization
✅ Each phase independently testable

## Estimated Time
- Phase 1: 1-2 hours (infrastructure)
- Phase 2: 30 minutes (validation)
- Phase 3: 2-3 hours (bulk migration)
- Phase 4: 2-3 hours (camera + context switching)
- Phase 5: 1 hour (cleanup)

**Total: 6-10 hours** of focused implementation
