# Native File Dialogs - Implementation Plan

**Created:** 2025-12-18
**Status:** Planning
**Estimated Complexity:** Medium

## Overview

Implement native macOS file dialogs for "Open Level" and "Save As" operations in the level editor. This enables users to select files using the system's native UI rather than hardcoded paths. Includes keyboard shortcuts (Ctrl+O, Ctrl+Shift+S) and unsaved changes warnings.

## Context

The level editor already has working JSON serialization:
- `SaveLevel()` in `src/level/level_saver.cpp` - serializes entities to JSON
- `LoadLevel()` in `src/level/level_loader.cpp` - parses JSON and creates entities
- `EditorLoadLevel(path)` and `EditorSaveLevelAs(path)` in `src/editor/editor_state.cpp`

The File menu in `src/editor/editor_ui.cpp:116-124` has TODO comments where dialogs should be called. This plan implements the native Cocoa dialogs for macOS and wires them into the editor.

## Step-by-Step Implementation

### Phase 1: Platform Abstraction Layer

#### Step 1.1: Create file_dialog.h Header

**What:** Define a cross-platform C interface for file dialogs.

**Where:** `src/platform/file_dialog.h` (new file)

**Why:** Clean separation of platform-specific code; other platforms can implement this interface later.

**Code Example:**
```c
#ifndef FILE_DIALOG_H
#define FILE_DIALOG_H

#ifdef __cplusplus
extern "C" {
#endif

// Returns 1 on success (path selected), 0 on cancel/failure
// out_path: buffer to receive the selected file path
// max_len: size of out_path buffer (typically 256)
int ShowOpenFileDialog(char* out_path, int max_len,
                       const char* filter_desc,
                       const char** extensions, int ext_count);

int ShowSaveFileDialog(char* out_path, int max_len,
                       const char* default_name,
                       const char* filter_desc);

// Returns 1 for Yes/OK, 0 for No/Cancel
int ShowConfirmDialog(const char* title, const char* message);

#ifdef __cplusplus
}
#endif

#endif // FILE_DIALOG_H
```

**Considerations:**
- Uses `extern "C"` for C++ compatibility
- Buffer-based API avoids memory management issues
- Returns int for boolean result (C-style pattern)

#### Step 1.2: Implement macOS Cocoa Dialogs

**What:** Implement the dialog interface using NSOpenPanel, NSSavePanel, and NSAlert.

**Where:** `src/platform/file_dialog_mac.mm` (new file)

**Why:** macOS requires Objective-C++ to use Cocoa APIs for native dialogs.

**Code Example:**
```objc
#import <Cocoa/Cocoa.h>
#include "file_dialog.h"
#include <string.h>

int ShowOpenFileDialog(char* out_path, int max_len,
                       const char* filter_desc,
                       const char** extensions, int ext_count) {
    @autoreleasepool {
        NSOpenPanel* panel = [NSOpenPanel openPanel];
        [panel setCanChooseFiles:YES];
        [panel setCanChooseDirectories:NO];
        [panel setAllowsMultipleSelection:NO];

        if (ext_count > 0 && extensions) {
            NSMutableArray* types = [NSMutableArray arrayWithCapacity:ext_count];
            for (int i = 0; i < ext_count; i++) {
                [types addObject:[NSString stringWithUTF8String:extensions[i]]];
            }
            [panel setAllowedFileTypes:types];
        }

        if ([panel runModal] == NSModalResponseOK) {
            NSURL* url = [[panel URLs] firstObject];
            const char* path = [[url path] UTF8String];
            strncpy(out_path, path, max_len - 1);
            out_path[max_len - 1] = '\0';
            return 1;
        }
    }
    return 0;
}

int ShowSaveFileDialog(char* out_path, int max_len,
                       const char* default_name,
                       const char* filter_desc) {
    @autoreleasepool {
        NSSavePanel* panel = [NSSavePanel savePanel];

        if (default_name) {
            [panel setNameFieldStringValue:[NSString stringWithUTF8String:default_name]];
        }

        [panel setAllowedFileTypes:@[@"json"]];
        [panel setAllowsOtherFileTypes:NO];

        if ([panel runModal] == NSModalResponseOK) {
            NSURL* url = [panel URL];
            const char* path = [[url path] UTF8String];
            strncpy(out_path, path, max_len - 1);
            out_path[max_len - 1] = '\0';
            return 1;
        }
    }
    return 0;
}

int ShowConfirmDialog(const char* title, const char* message) {
    @autoreleasepool {
        NSAlert* alert = [[NSAlert alloc] init];
        [alert setMessageText:[NSString stringWithUTF8String:title]];
        [alert setInformativeText:[NSString stringWithUTF8String:message]];
        [alert addButtonWithTitle:@"Discard"];
        [alert addButtonWithTitle:@"Cancel"];
        [alert setAlertStyle:NSAlertStyleWarning];

        return ([alert runModal] == NSAlertFirstButtonReturn) ? 1 : 0;
    }
}
```

**Considerations:**
- Uses @autoreleasepool for proper memory management
- Blocks main thread (acceptable for modal dialogs)
- JSON extension enforced for level files

### Phase 2: Build System Integration

#### Step 2.1: Update CMakeLists.txt

**What:** Enable Objective-C++ compilation and link Cocoa framework.

**Where:** `CMakeLists.txt`

**Why:** macOS .mm files require OBJCXX language; Cocoa framework provides NSOpenPanel/NSSavePanel.

**Code Changes:**
```cmake
# Line 2: Add OBJCXX language
project(rami VERSION 1.0 LANGUAGES C CXX OBJCXX)

# After LEVEL_SOURCES: Add platform sources
set(PLATFORM_SOURCES
    src/platform/file_dialog_mac.mm
)

# In SOURCES list: Add ${PLATFORM_SOURCES}

# In if(APPLE) block: Add Cocoa framework
if(APPLE)
    find_library(COCOA_LIBRARY Cocoa)
    target_compile_definitions(rami PRIVATE GL_SILENCE_DEPRECATION)
    target_link_libraries(rami PRIVATE glfw Vulkan::Vulkan ${COCOA_LIBRARY})
endif()
```

**Considerations:**
- OBJCXX enables Objective-C++ compilation
- find_library locates Cocoa framework
- Only applied on APPLE platform

### Phase 3: Editor UI Integration

#### Step 3.1: Add Unsaved Changes Helper

**What:** Create helper function to warn before discarding unsaved work.

**Where:** `src/editor/editor_ui.cpp` (near top, after includes)

**Why:** Both "New Level" and "Open Level" should warn if there are unsaved changes.

**Code Example:**
```c
#include "../platform/file_dialog.h"

// Helper to warn about unsaved changes
static int CheckUnsavedChanges(void) {
    if (g_editor_state.unsaved_changes) {
        return ShowConfirmDialog("Unsaved Changes",
            "You have unsaved changes. Discard them?");
    }
    return 1; // No unsaved changes, proceed
}
```

#### Step 3.2: Wire Dialogs to Menu Items

**What:** Replace TODO comments with actual dialog calls.

**Where:** `src/editor/editor_ui.cpp:113-124` in RenderEditorMenuBar()

**Why:** Connect native dialogs to the existing menu items.

**Code Changes:**
```c
// Line 113-115: Update New Level
if (ImGui::MenuItem("New Level", "Ctrl+N")) {
    if (CheckUnsavedChanges()) {
        EditorNewLevel();
    }
}

// Line 116-118: Replace Open Level TODO
if (ImGui::MenuItem("Open Level...", "Ctrl+O")) {
    if (CheckUnsavedChanges()) {
        char path[256];
        const char* extensions[] = { "json" };
        if (ShowOpenFileDialog(path, sizeof(path), "Level Files", extensions, 1)) {
            EditorLoadLevel(path);
        }
    }
}

// Line 122-124: Replace Save As TODO
if (ImGui::MenuItem("Save As...", "Ctrl+Shift+S")) {
    char path[256];
    const char* default_name = g_editor_state.level ? g_editor_state.level->name : "untitled";
    char default_file[256];
    snprintf(default_file, sizeof(default_file), "%s.json", default_name);
    if (ShowSaveFileDialog(path, sizeof(path), default_file, "Level Files")) {
        EditorSaveLevelAs(path);
    }
}
```

### Phase 4: Keyboard Shortcuts

#### Step 4.1: Add Open/Save Shortcuts

**What:** Implement Ctrl+O and Ctrl+Shift+S keyboard shortcuts.

**Where:** `src/cartridges/level_editor_cartridge.cpp` (in HandleInput function, around line 180-223)

**Why:** Users expect standard keyboard shortcuts for file operations.

**Code Changes:**
```c
#include "../platform/file_dialog.h"

// Add static for key debounce (near other statics)
static int s_open_pressed = 0;
static int s_save_as_pressed = 0;

// In HandleInput, alongside existing Ctrl+S handling:

// Ctrl+O - Open Level (with debounce)
int open_combo = glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS &&
                 (glfwGetKey(window, GLFW_KEY_LEFT_SUPER) == GLFW_PRESS ||
                  glfwGetKey(window, GLFW_KEY_RIGHT_SUPER) == GLFW_PRESS);
if (open_combo && !s_open_pressed) {
    s_open_pressed = 1;
    if (!g_editor_state.unsaved_changes ||
        ShowConfirmDialog("Unsaved Changes", "You have unsaved changes. Discard them?")) {
        char path[256];
        const char* extensions[] = { "json" };
        if (ShowOpenFileDialog(path, sizeof(path), "Level Files", extensions, 1)) {
            EditorLoadLevel(path);
        }
    }
} else if (!open_combo) {
    s_open_pressed = 0;
}

// Ctrl+Shift+S - Save As (with debounce)
int save_as_combo = glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS &&
                    glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS &&
                    (glfwGetKey(window, GLFW_KEY_LEFT_SUPER) == GLFW_PRESS ||
                     glfwGetKey(window, GLFW_KEY_RIGHT_SUPER) == GLFW_PRESS);
if (save_as_combo && !s_save_as_pressed) {
    s_save_as_pressed = 1;
    char path[256];
    if (ShowSaveFileDialog(path, sizeof(path), "untitled.json", "Level Files")) {
        EditorSaveLevelAs(path);
    }
} else if (!save_as_combo) {
    s_save_as_pressed = 0;
}
```

**Considerations:**
- Uses LEFT_SUPER and RIGHT_SUPER for macOS Cmd key
- Debounce prevents repeated triggers while keys held
- Must check Shift+S before plain S to avoid conflict with regular Save

## Dependencies

- **Cocoa Framework** (macOS system library) - provides NSOpenPanel, NSSavePanel, NSAlert
- **Existing level system** - EditorLoadLevel(), EditorSaveLevelAs() must work (confirmed working)

## Testing Strategy

1. **Build test:** `./build_mac.sh` completes without errors
2. **Open dialog test:**
   - File > Open Level... shows native macOS dialog
   - Cancel returns without changes
   - Select .json file loads level correctly
   - Ctrl+O triggers same dialog
3. **Save dialog test:**
   - File > Save As... shows native macOS save dialog
   - Cancel returns without changes
   - Selecting location saves level correctly
   - Ctrl+Shift+S triggers same dialog
4. **Unsaved warning test:**
   - Make changes to level (move an entity)
   - File > New Level shows warning dialog
   - Cancel keeps current level
   - Discard creates new level
   - File > Open Level shows same warning
5. **Edge cases:**
   - Open non-JSON file (should be filtered out)
   - Save with existing filename (overwrites)
   - Dialog while ImGui has focus (should work)

## Success Criteria

- [ ] File > Open Level... opens native macOS file picker
- [ ] File > Save As... opens native macOS save dialog
- [ ] Ctrl+O opens file picker
- [ ] Ctrl+Shift+S opens save dialog
- [ ] Unsaved changes warning appears before New Level
- [ ] Unsaved changes warning appears before Open Level
- [ ] Dialog cancellation has no side effects
- [ ] Selected paths correctly load/save levels

## Open Questions

None - all requirements clarified.

## References

- [Original plan document](.cursor/plans/editor_polish_ui_theme.plan.md) - Phase 2: Native File Dialogs
- [Apple NSOpenPanel Documentation](https://developer.apple.com/documentation/appkit/nsopenpanel)
- [Apple NSSavePanel Documentation](https://developer.apple.com/documentation/appkit/nssavepanel)
