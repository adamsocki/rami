# ImGui Docking & UI Enhancements for Level Editor

## Overview
Enable ImGui docking functionality and apply UI enhancements to the level editor. This will allow users to rearrange panels freely, create custom layouts, and enjoy a more polished editor experience.

## Current State
- **ImGui Version**: 1.92.6 WIP (standard branch, no docking support)
- **Integration**: Properly setup in `src/imgui_integration.cpp`
- **Editor UI**: 7 panels with manual positioning in `src/editor/editor_ui.cpp`
- **Panels**: Toolbar, Project Explorer, Entity List, Properties, Level Settings, Asset Browser, Debug Panel

## Implementation Steps

### 1. Upgrade ImGui to Docking Branch
**Files**: `/Users/adamsocki/dev/cpp/rami/external/imgui/` (all files)

**Actions**:
- Download ImGui docking branch: `https://github.com/ocornut/imgui/tree/docking`
- Replace all files in `external/imgui/` directory
- Ensure backends are included: `backends/imgui_impl_glfw.h/cpp` and `backends/imgui_impl_vulkan.h/cpp`
- Verify compilation succeeds

### 2. Enable Docking in ImGui Initialization
**File**: `src/imgui_integration.cpp`

**Modify `InitImGui()` function (around line 27)**:
```c
// After line 27:
io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;  // ADD THIS

// After line 30 (after ImGui::StyleColorsDark()):
io.ConfigDockingWithShift = 0;  // Dock without holding Shift
io.ConfigWindowsMoveFromTitleBarOnly = 1;  // Only drag from title bar
```

### 3. Apply UI Enhancements (Theme & Styling)
**File**: `src/imgui_integration.cpp`

**Add after `ImGui::StyleColorsDark()` call (line 30)**:
```c
ImGuiStyle& style = ImGui::GetStyle();
ImVec4* colors = style.Colors;

// Dark theme with blue accents
colors[ImGuiCol_WindowBg] = ImVec4(0.12f, 0.12f, 0.13f, 1.00f);
colors[ImGuiCol_ChildBg] = ImVec4(0.15f, 0.15f, 0.16f, 1.00f);
colors[ImGuiCol_Header] = ImVec4(0.26f, 0.59f, 0.98f, 0.31f);
colors[ImGuiCol_HeaderHovered] = ImVec4(0.26f, 0.59f, 0.98f, 0.80f);
colors[ImGuiCol_HeaderActive] = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
colors[ImGuiCol_Tab] = ImVec4(0.18f, 0.18f, 0.20f, 1.00f);
colors[ImGuiCol_TabHovered] = ImVec4(0.26f, 0.59f, 0.98f, 0.80f);
colors[ImGuiCol_TabActive] = ImVec4(0.24f, 0.46f, 0.85f, 1.00f);
colors[ImGuiCol_TabUnfocused] = ImVec4(0.14f, 0.14f, 0.16f, 1.00f);
colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.20f, 0.37f, 0.70f, 1.00f);
colors[ImGuiCol_DockingPreview] = ImVec4(0.26f, 0.59f, 0.98f, 0.70f);
colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.20f, 0.20f, 0.20f, 1.00f);
colors[ImGuiCol_TitleBg] = ImVec4(0.10f, 0.10f, 0.11f, 1.00f);
colors[ImGuiCol_TitleBgActive] = ImVec4(0.16f, 0.16f, 0.18f, 1.00f);
colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.10f, 0.10f, 0.11f, 0.75f);

// Improved spacing and rounding
style.WindowPadding = ImVec2(8.0f, 8.0f);
style.FramePadding = ImVec2(5.0f, 3.0f);
style.ItemSpacing = ImVec2(8.0f, 4.0f);
style.ItemInnerSpacing = ImVec2(4.0f, 4.0f);
style.IndentSpacing = 20.0f;
style.ScrollbarSize = 14.0f;
style.WindowRounding = 4.0f;
style.ChildRounding = 4.0f;
style.FrameRounding = 3.0f;
style.PopupRounding = 4.0f;
style.ScrollbarRounding = 9.0f;
style.GrabRounding = 3.0f;
style.TabRounding = 4.0f;
style.WindowBorderSize = 1.0f;
style.FrameBorderSize = 0.0f;
style.PopupBorderSize = 1.0f;
style.TabBorderSize = 0.0f;
style.WindowMenuButtonPosition = ImGuiDir_None;
style.ColorButtonPosition = ImGuiDir_Right;
```

### 4. Add Light/Dark Mode Toggle
**File**: `src/imgui_integration.cpp` and `src/imgui_integration.h`

**Add global variable and functions**:
```c
// In .cpp file at top:
static int g_use_light_theme = 0;  // 0 = dark, 1 = light

// Add function to apply themes (call from InitImGui and ToggleTheme):
static void ApplyEditorTheme(int use_light) {
    if (use_light) {
        ImGui::StyleColorsLight();
        // Apply light theme customizations
    } else {
        ImGui::StyleColorsDark();
        // Apply dark theme customizations (code from step 3)
    }
}

// Add public function (declare in .h):
void ToggleEditorTheme(void) {
    g_use_light_theme = !g_use_light_theme;
    ApplyEditorTheme(g_use_light_theme);
}

int IsLightThemeActive(void) {
    return g_use_light_theme;
}
```

**Update `RenderEditorMenuBar()` in `src/editor/editor_ui.cpp`**:
- Add "View" menu item: "Toggle Light/Dark Theme" with keyboard shortcut
- Call `ToggleEditorTheme()` when clicked

### 5. Create Root Dockspace
**File**: `src/editor/editor_ui.cpp`

**Add new function before `RenderEditorUI()`**:
```c
static void RenderEditorDockspace(void) {
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::SetNextWindowViewport(viewport->ID);

    ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoDocking;
    window_flags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse;
    window_flags |= ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove;
    window_flags |= ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;
    window_flags |= ImGuiWindowFlags_NoBackground;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));

    ImGui::Begin("DockSpaceWindow", NULL, window_flags);
    ImGui::PopStyleVar(3);

    ImGuiID dockspace_id = ImGui::GetID("MainDockSpace");
    ImGui::DockSpace(dockspace_id, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_None);

    // First-time default layout
    static int first_time = 1;
    if (first_time) {
        first_time = 0;
        ImGui::DockBuilderRemoveNode(dockspace_id);
        ImGui::DockBuilderAddNode(dockspace_id, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(dockspace_id, viewport->WorkSize);

        // Create layout: Left sidebar (20%), Right sidebar (25%), Bottom (30%)
        ImGuiID dock_main_id = dockspace_id;
        ImGuiID dock_left = ImGui::DockBuilderSplitNode(dock_main_id, ImGuiDir_Left, 0.20f, NULL, &dock_main_id);
        ImGuiID dock_right = ImGui::DockBuilderSplitNode(dock_main_id, ImGuiDir_Right, 0.25f, NULL, &dock_main_id);
        ImGuiID dock_bottom = ImGui::DockBuilderSplitNode(dock_main_id, ImGuiDir_Down, 0.30f, NULL, &dock_main_id);

        // Dock windows to default positions
        ImGui::DockBuilderDockWindow("Toolbar", dock_left);
        ImGui::DockBuilderDockWindow("Project Explorer", dock_left);
        ImGui::DockBuilderDockWindow("Entities", dock_left);
        ImGui::DockBuilderDockWindow("Properties", dock_right);
        ImGui::DockBuilderDockWindow("Level Settings", dock_right);
        ImGui::DockBuilderDockWindow("Asset Browser", dock_bottom);
        ImGui::DockBuilderDockWindow("Debug Panel", dock_bottom);

        ImGui::DockBuilderFinish(dockspace_id);
    }

    ImGui::End();
}
```

**Modify `RenderEditorUI()` function (line 216)**:
```c
void RenderEditorUI(void) {
    if (!IsEditorActive()) return;

    SyncBoolState();

    RenderEditorMenuBar();  // Menu bar stays outside dockspace
    RenderEditorDockspace();  // ADD THIS - Create dockspace

    // All panels now render inside dockspace
    RenderToolbar();  // Now dockable

    if (s_show_project_explorer) {
        RenderProjectExplorer();
    }
    // ... rest unchanged
}
```

### 6. Convert Panels to Dockable Windows
**File**: `src/editor/editor_ui.cpp`

**Remove manual positioning from all panel functions**:

**Toolbar** (lines 424-464):
- Remove `ImGui::SetNextWindowPos()` and `ImGui::SetNextWindowSize()` calls
- Remove `ImGuiWindowFlags_NoTitleBar`, `ImGuiWindowFlags_NoResize`, `ImGuiWindowFlags_NoMove` flags
- Change window title from no title to `"Toolbar"`

**Project Explorer** (lines 466-521):
- Remove `ImGui::SetNextWindowPos()` (line 467)
- Remove `ImGui::SetNextWindowSize()` (line 468)

**Entity List** (lines 523-605):
- Remove `ImGui::SetNextWindowPos()` (line 524)
- Remove `ImGui::SetNextWindowSize()` (line 525)

**Properties Panel** (lines 607-1257):
- Remove `ImGui::SetNextWindowPos()` (line 608)
- Remove `ImGui::SetNextWindowSize()` (line 609)

**Level Settings** (lines 1259-1335):
- Remove `ImGui::SetNextWindowPos()` (line 1262)
- Remove `ImGui::SetNextWindowSize()` (line 1263)

**Debug Panel** (lines 1337-1501):
- Remove `ImGui::SetNextWindowPos()` (line 1338)
- Remove `ImGui::SetNextWindowSize()` (line 1339)

**File**: `src/editor/asset_browser.cpp`
- Remove `ImGui::SetNextWindowSize()` (line 367)

### 7. Add Visual Separators to Property Panels
**File**: `src/editor/editor_ui.cpp`

**In `RenderPropertyPanel()` and other complex panels**:
- Add between major sections:
```c
ImGui::Spacing();
ImGui::Separator();
ImGui::Spacing();
```
- Insert between: Entity Info, Transform, Render Component, Collider, Camera, Light, Script, etc.

### 8. Add Styled Action Buttons
**File**: `src/editor/editor_ui.cpp`

**Add helper function**:
```c
static int RenderColoredButton(const char* label, ImVec4 color) {
    ImGui::PushStyleColor(ImGuiCol_Button, color);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,
        ImVec4(color.x * 1.2f, color.y * 1.2f, color.z * 1.2f, color.w));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,
        ImVec4(color.x * 0.8f, color.y * 0.8f, color.z * 0.8f, color.w));
    int result = ImGui::Button(label);
    ImGui::PopStyleColor(3);
    return result;
}
```

**Apply to important actions**:
- Create Entity buttons → Green tint: `ImVec4(0.2f, 0.7f, 0.3f, 1.0f)`
- Delete Entity → Red tint: `ImVec4(0.8f, 0.2f, 0.2f, 1.0f)`
- Save buttons → Blue tint: `ImVec4(0.2f, 0.4f, 0.8f, 1.0f)`

### 9. Layout Persistence
**No code changes needed** - ImGui automatically saves docking layout to `imgui.ini` in the working directory. Layout persists across sessions automatically.

## Default Docking Layout

```
┌─────────────────────────────────────────────────┐
│  Menu Bar (File, Edit, Create, View)           │
├──────────┬──────────────────────┬───────────────┤
│ Toolbar  │                      │ Properties    │
├──────────┤                      ├───────────────┤
│ Project  │                      │ Level         │
│ Explorer │   Viewport Area      │ Settings      │
├──────────┤   (3D Scene)         │               │
│ Entities │                      │               │
├──────────┴──────────────────────┴───────────────┤
│  Asset Browser  │  Debug Panel                  │
└─────────────────┴───────────────────────────────┘
```

## Testing Checklist

- [ ] ImGui docking branch compiles successfully
- [ ] All 7 panels can be dragged and docked
- [ ] Default layout appears on first launch
- [ ] Layout persists across editor restarts
- [ ] Light/Dark theme toggle works
- [ ] Menu bar stays at top
- [ ] Toolbar is dockable
- [ ] Window visibility toggles work (View menu)
- [ ] F3 debug panel toggle works
- [ ] Visual separators appear in property panels
- [ ] Colored action buttons work
- [ ] Camera controls still work
- [ ] Entity selection still works
- [ ] All existing features continue to function

## Files to Modify

1. `/Users/adamsocki/dev/cpp/rami/external/imgui/*` - Upgrade to docking branch
2. `/Users/adamsocki/dev/cpp/rami/src/imgui_integration.h` - Add theme toggle declarations
3. `/Users/adamsocki/dev/cpp/rami/src/imgui_integration.cpp` - Enable docking, styling, theme toggle
4. `/Users/adamsocki/dev/cpp/rami/src/editor/editor_ui.cpp` - Dockspace, remove positioning, add separators and styled buttons
5. `/Users/adamsocki/dev/cpp/rami/src/editor/asset_browser.cpp` - Remove manual positioning

## Implementation Time Estimate
- ImGui upgrade: ~30 minutes
- Docking setup: ~45 minutes
- UI enhancements: ~30 minutes
- Theme toggle: ~20 minutes
- Testing: ~1 hour
- **Total**: 3-4 hours
