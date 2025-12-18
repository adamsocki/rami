# Editor Polish & UI Theme - Progress Tracker

**Plan:** `editor_polish_ui_theme.plan.md`
**Started:** 2025-12-17
**Last Updated:** 2025-12-17

---

## Current Status: Phase 1 - Not Started

### Overall Progress
| Phase | Status | Progress |
|-------|--------|----------|
| Phase 1: Theme & Font Setup | Not Started | 0/7 |
| Phase 2: Native File Dialogs | Not Started | 0/8 |
| Phase 3: Prefab System | Not Started | 0/9 |
| Phase 4: Asset Browser Polish | Not Started | 0/5 |

---

## Phase 1: Theme & Font Setup

**Status:** Not Started
**Priority:** High

### Tasks
- [ ] Create `src/editor/editor_theme.h` with function declarations
- [ ] Create `src/editor/editor_theme.cpp` with theme implementation
- [ ] Load Cousine-Regular.ttf font in `InitImGui()`
- [ ] Define color palette constants
- [ ] Apply theme after ImGui context creation
- [ ] Update `CMakeLists.txt` to include new source files
- [ ] Test all existing panels with new theme

### Files Created
- (none yet)

### Files Modified
- (none yet)

### Notes
- Using Cousine-Regular.ttf for terminal aesthetic
- Color palette defined in plan document
- Theme applied in `InitImGui()` after context creation

---

## Phase 2: Native File Dialogs

**Status:** Not Started
**Priority:** High

### Tasks
- [ ] Create `src/platform/` directory
- [ ] Create `src/platform/file_dialog.h` with C interface
- [ ] Create `src/platform/file_dialog_mac.mm` with Cocoa implementation
- [ ] Update `CMakeLists.txt` for Objective-C++ and Cocoa
- [ ] Wire dialogs into `RenderEditorMenuBar()` for Open Level
- [ ] Wire dialogs into `RenderEditorMenuBar()` for Save As
- [ ] Test with actual level files
- [ ] Handle dialog cancellation gracefully

### Files Created
- (none yet)

### Files Modified
- (none yet)

### Notes
- macOS uses NSOpenPanel/NSSavePanel
- Need to add Cocoa framework to CMakeLists.txt
- Dialogs are modal and block main thread (acceptable)

---

## Phase 3: Prefab System

**Status:** Not Started
**Priority:** Medium

### Tasks
- [ ] Create `src/editor/prefab.h` with data structures
- [ ] Create `src/editor/prefab.cpp` with implementation
- [ ] Implement `SaveSelectionAsPrefab()`
- [ ] Implement `LoadPrefab()`
- [ ] Implement `InstantiatePrefab()` with ID remapping
- [ ] Add "Save Selection as Prefab..." to Edit menu
- [ ] Add prefab section to asset browser
- [ ] Update `CMakeLists.txt`
- [ ] Test save/load cycle

### Files Created
- (none yet)

### Files Modified
- (none yet)

### Notes
- Prefabs stored as JSON, similar to level format
- Entity positions stored as relative offsets
- IDs remapped on instantiation to avoid conflicts

---

## Phase 4: Asset Browser Polish

**Status:** Not Started
**Priority:** Low

### Tasks
- [ ] Add grid/list view toggle
- [ ] Improve visual styling with theme colors
- [ ] Add larger type badges
- [ ] Add asset info preview panel
- [ ] Improve hover/selection states

### Files Created
- (none yet)

### Files Modified
- (none yet)

### Notes
- Visual improvements only, no new functionality
- Should match theme established in Phase 1

---

## Session Log

### 2025-12-17
- Created implementation plan document
- Created progress tracking structure
- Status: Ready to begin Phase 1

---

## Blockers & Issues

(none currently)

---

## Decisions Made

| Date | Decision | Rationale |
|------|----------|-----------|
| 2025-12-17 | Use Cousine-Regular.ttf | Clean monospace, good terminal aesthetic |
| 2025-12-17 | macOS-first for file dialogs | User's development platform |
| 2025-12-17 | Prefab JSON format similar to levels | Reuse existing serialization patterns |

---

## Quick Reference

**Plan location:** `.cursor/plans/editor_polish_ui_theme.plan.md`
**Color palette:** See plan document "Theme Color Palette" section
**Font file:** `external/imgui/misc/fonts/Cousine-Regular.ttf`
