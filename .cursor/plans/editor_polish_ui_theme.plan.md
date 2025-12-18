# Editor Polish & UI Theme Implementation Plan

**Created:** 2025-12-17
**Status:** Planning Complete
**ID:** editor_polish_ui_theme

---

## Overview

Enhance the Rami level editor with improved workflow features and a polished, minimal aesthetic using a custom ImGui theme with terminal-style typography.

### Goals
1. Native macOS file dialogs for Open/Save Level
2. Prefab system to save and reuse entity groups
3. Enhanced asset browser with visual improvements
4. Custom ImGui theme with monospace font and minimal dark aesthetic

---

## Requirement Analysis

### Functional Requirements
- Native macOS file dialogs for Open/Save Level operations
- Prefab system to save and reuse entity groups
- Enhanced asset browser with visual thumbnails/icons
- Custom ImGui theme with monospace font and minimal dark aesthetic

### Non-Functional Requirements
- Maintain C-style patterns consistent with existing codebase
- Minimal dependencies (use existing ImGui fonts)
- Clean separation of platform-specific code

### Constraints
- macOS-focused initially (darwin platform)
- Must integrate with existing level loading/saving
- No additional external dependencies preferred

---

## Codebase Context

### Relevant Files

| File | Purpose |
|------|---------|
| `src/imgui_integration.cpp` | ImGui setup - currently uses `StyleColorsDark()` |
| `src/editor/editor_ui.cpp:116-123` | Menu bar with TODO file dialogs |
| `src/editor/asset_browser.cpp` | Asset browser - text-only listing |
| `src/level/level_loader.cpp` | Level JSON parsing |
| `src/level/level_saver.cpp` | Level JSON serialization |
| `src/editor/editor_state.h` | Editor state definitions |

### Existing Patterns
- C-style structs with standalone functions
- Global state (`g_editor_state`, `g_asset_browser`)
- ImGui headers included via `../../external/imgui/imgui.h`
- JSON serialization via cJSON

### Available Fonts
Located in `external/imgui/misc/fonts/`:
- `Cousine-Regular.ttf` - Clean monospace (terminal feel) **[RECOMMENDED]**
- `ProggyClean.ttf` - Pixel-style programmer font
- `Roboto-Medium.ttf` - Sans-serif alternative

---

## Architecture

### Component 1: Custom Theme System

**New files:**
- `src/editor/editor_theme.h`
- `src/editor/editor_theme.cpp`

```c
// Theme initialization - called after ImGui::CreateContext()
void InitEditorTheme(void);

// Optional: theme switching
void SetEditorThemeDark(void);   // Default minimal dark
void SetEditorThemeLight(void);  // Alternative
```

**Theme Characteristics:**
- **Colors:** Dark background (#1a1a1a), muted accents (blue-gray), subtle borders
- **Font:** Cousine-Regular at 14-15px for terminal aesthetic
- **Rounding:** Minimal (2-3px) for clean edges
- **Spacing:** Generous padding, clear visual hierarchy

### Component 2: Native File Dialogs (macOS)

**New files:**
- `src/platform/file_dialog.h` (cross-platform interface)
- `src/platform/file_dialog_mac.mm` (macOS Objective-C++ implementation)

```c
// C interface
int ShowOpenFileDialog(char* out_path, int max_len,
                       const char* filter_desc,
                       const char** extensions, int ext_count);

int ShowSaveFileDialog(char* out_path, int max_len,
                       const char* default_name,
                       const char* filter_desc);
```

**macOS Implementation:**
- Uses `NSOpenPanel` for Open dialogs
- Uses `NSSavePanel` for Save dialogs
- Runs on main thread (required by Cocoa)
- Links against Cocoa framework

### Component 3: Prefab System

**New files:**
- `src/editor/prefab.h`
- `src/editor/prefab.cpp`

```c
#define MAX_PREFAB_ENTITIES 64

struct Prefab {
    char name[64];
    char file_path[256];
    int entity_count;
    // Serialized entity data stored internally
};

// Prefab management
int SaveSelectionAsPrefab(const char* name, const char* path);
int LoadPrefab(const char* path, struct Prefab* out_prefab);
int InstantiatePrefab(struct Prefab* prefab, struct LevelData* level,
                      float x, float y, float z);

// UI
void RenderPrefabBrowserUI(void);
```

**Prefab JSON Format:**
```json
{
    "name": "TurretGroup",
    "version": 1,
    "entities": [
        {
            "name": "Turret_Base",
            "role": "prop",
            "components": { ... },
            "relative_position": [0, 0, 0]
        }
    ]
}
```

### Component 4: Asset Browser Enhancements

**Modifications to:** `src/editor/asset_browser.cpp`

- Add type-based styled icons/badges
- Grid view option for visual browsing
- Preview panel for selected asset
- Improved visual styling consistent with theme

---

## Implementation Phases

### Phase 1: Theme & Font Setup
**Priority:** High | **Complexity:** Low

- [ ] Create `src/editor/editor_theme.h` with function declarations
- [ ] Create `src/editor/editor_theme.cpp` with theme implementation
- [ ] Load Cousine-Regular.ttf font in `InitImGui()`
- [ ] Define color palette constants
- [ ] Apply theme after ImGui context creation
- [ ] Update `CMakeLists.txt` to include new source files
- [ ] Test all existing panels with new theme

**Files to Create:**
- `src/editor/editor_theme.h`
- `src/editor/editor_theme.cpp`

**Files to Modify:**
- `src/imgui_integration.cpp`
- `CMakeLists.txt`

### Phase 2: Native File Dialogs
**Priority:** High | **Complexity:** Medium

- [ ] Create `src/platform/` directory
- [ ] Create `src/platform/file_dialog.h` with C interface
- [ ] Create `src/platform/file_dialog_mac.mm` with Cocoa implementation
- [ ] Update `CMakeLists.txt` for Objective-C++ compilation and Cocoa linking
- [ ] Wire dialogs into `RenderEditorMenuBar()` for Open Level
- [ ] Wire dialogs into `RenderEditorMenuBar()` for Save As
- [ ] Test with actual level files
- [ ] Handle dialog cancellation gracefully

**Files to Create:**
- `src/platform/file_dialog.h`
- `src/platform/file_dialog_mac.mm`

**Files to Modify:**
- `src/editor/editor_ui.cpp`
- `CMakeLists.txt`

### Phase 3: Prefab System
**Priority:** Medium | **Complexity:** Medium

- [ ] Create `src/editor/prefab.h` with data structures
- [ ] Create `src/editor/prefab.cpp` with implementation
- [ ] Implement `SaveSelectionAsPrefab()` using existing serialization patterns
- [ ] Implement `LoadPrefab()` with JSON parsing
- [ ] Implement `InstantiatePrefab()` with entity ID remapping
- [ ] Add "Save Selection as Prefab..." to Edit menu
- [ ] Add prefab section to asset browser or separate panel
- [ ] Update `CMakeLists.txt`
- [ ] Test save/load cycle with multi-entity selections

**Files to Create:**
- `src/editor/prefab.h`
- `src/editor/prefab.cpp`

**Files to Modify:**
- `src/editor/editor_ui.cpp`
- `src/editor/asset_browser.cpp` (optional)
- `CMakeLists.txt`

### Phase 4: Asset Browser Polish
**Priority:** Low | **Complexity:** Low

- [ ] Add grid/list view toggle
- [ ] Improve visual styling of asset entries with theme colors
- [ ] Add larger type badges with better contrast
- [ ] Add asset info preview panel
- [ ] Improve hover states and selection feedback

**Files to Modify:**
- `src/editor/asset_browser.cpp`

---

## Theme Color Palette

```
Background:      #1a1a1a  rgb(26, 26, 26)
Panel:           #252525  rgb(37, 37, 37)
Panel Light:     #2d2d2d  rgb(45, 45, 45)
Border:          #383838  rgb(56, 56, 56)
Border Light:    #454545  rgb(69, 69, 69)

Text:            #d4d4d4  rgb(212, 212, 212)
Text Dim:        #808080  rgb(128, 128, 128)
Text Bright:     #ffffff  rgb(255, 255, 255)

Accent:          #4a90a4  rgb(74, 144, 164)   - Muted blue
Accent Hover:    #5ba3b8  rgb(91, 163, 184)
Accent Active:   #3d7a8c  rgb(61, 122, 140)
Selection:       #2d5a6b  rgb(45, 90, 107)

Error:           #a44a4a  rgb(164, 74, 74)
Warning:         #a4904a  rgb(164, 144, 74)
Success:         #4aa44a  rgb(74, 164, 74)
```

---

## Risk Analysis

### Edge Cases
| Case | Handling |
|------|----------|
| Empty selection when saving prefab | Show warning, abort operation |
| File dialog cancelled | Return 0/false, don't change state |
| Font file not found | Fall back to ImGui default font |
| Prefab with invalid entity data | Skip invalid entities, log warning |
| Very large selections (>64 entities) | Truncate with warning |

### Platform Risks
| Risk | Mitigation |
|------|------------|
| Objective-C++ build complexity | Isolated to single .mm file |
| File dialog blocks main thread | Acceptable for modal dialogs |
| Cocoa API changes | Use stable NSOpenPanel/NSSavePanel APIs |

### Integration Risks
| Risk | Mitigation |
|------|------------|
| Theme affects existing layouts | Test all panels after applying |
| Prefab entity ID conflicts | Remap IDs on instantiation |
| Font sizing affects panel sizes | Use `ImGuiCond_FirstUseEver` for window sizes |

---

## Dependencies

### Build Changes
- CMakeLists.txt needs Objective-C++ support for macOS
- CMakeLists.txt needs Cocoa framework linking on macOS

### File Dependencies
- `external/imgui/misc/fonts/Cousine-Regular.ttf` must exist
- Font loaded at ImGui initialization time

---

## Testing Checklist

### Theme Testing
- [ ] All panels render correctly with new colors
- [ ] Text is readable at all sizes
- [ ] Hover/active states are visible
- [ ] Scrollbars and sliders match theme

### File Dialog Testing
- [ ] Open dialog shows correct file types
- [ ] Save dialog suggests correct extension
- [ ] Cancellation works without side effects
- [ ] Selected paths are correct and usable

### Prefab Testing
- [ ] Single entity saves correctly
- [ ] Multi-entity selection saves with relative positions
- [ ] Prefab loads without errors
- [ ] Instantiation creates correct entities
- [ ] Entity IDs don't conflict with existing level

---

## Progress Tracking

Progress is tracked in: `.cursor/plans/progress/editor_polish_ui_theme.progress.md`
