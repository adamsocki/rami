# Camera Preview Viewport System Design

## 1. Overview
The Camera Preview Viewport System is a dedicated editor subsystem that allows users to view the scene from the perspective of multiple cameras simultaneously. It integrates with the Modular Camera System to provide real-time feedback on camera framing, movement, and parameters. The system supports dynamic window management, independent rendering contexts, and bidirectional synchronization with camera properties.

## 2. System Architecture

### 2.1 Core Components

#### `CameraPreviewManager`
The central coordinator responsible for:
- Managing the lifecycle of preview viewports.
- Tracking active camera previews.
- coordinating the rendering order.
- Handling session persistence (save/restore layouts).

#### `PreviewContext`
Represents a single preview instance, containing:
- **Target Camera**: Handle to the `CameraRig` or `Camera` entity.
- **Render Target**: Handle to the offscreen texture/framebuffer.
- **Viewport Settings**: Resolution, aspect ratio, render quality flags.
- **Overlay Configuration**: Visibility flags for FOV, safe frames, etc.
- **Input State**: For handling viewport-specific interactions (pan/zoom).

#### `OffscreenRenderer`
A rendering backend extension that handles:
- Creation and management of offscreen framebuffers (VkFramebuffer, VkImage).
- Rendering the scene to a specific target using a specific view/projection matrix.
- Resource sharing with the main renderer to minimize memory usage.

### 2.2 Data Flow
1.  **Update Phase**:
    - `CameraPreviewManager` updates active `PreviewContext`s.
    - Syncs camera parameters from `CameraRigComponent`.
    - Handles input for viewport manipulation.
2.  **Render Phase**:
    - Main editor render loop iterates through active previews.
    - For each visible preview, `OffscreenRenderer` renders the scene to its texture.
    - Main editor UI renders the ImGui windows, displaying the textures.

## 3. Rendering Pipeline Integration

### 3.1 Render Target Management
To support multiple viewports without excessive VRAM usage:
- **Dynamic Allocation**: Render targets are allocated only for visible preview windows.
- **Resolution Scaling**: Preview render targets can be scaled down (e.g., 0.5x, 0.25x) for performance, with an option for full resolution.
- **Texture Pooling**: Reusable pool of render targets to avoid frequent allocation/deallocation.

### 3.2 Render Loop Modifications
The current `DrawFrame` function will be refactored to support a "Render List":
```c
void DrawFrame() {
    // 1. Update Game/Editor State
    
    // 2. Render Offscreen Previews
    for (int i = 0; i < preview_count; i++) {
        if (previews[i].is_visible) {
            RenderSceneToTarget(previews[i].camera, previews[i].render_target);
        }
    }
    
    // 3. Render Main Editor View (Swapchain)
    BeginMainRenderPass();
    RenderEditorUI(); // Includes ImGui::Image calls for previews
    EndMainRenderPass();
}
```

### 3.3 Performance Optimization
- **Visibility Culling**: If a preview window is collapsed or fully occluded (checked via ImGui API), rendering is skipped.
- **Throttling**: Background or non-focused previews can update at a lower framerate (e.g., every Nth frame).
- **LOD Bias**: Use lower LOD models/textures for small preview windows.

## 4. UI Design & Interaction

### 4.1 Preview Panel
Each preview is hosted in a standard ImGui window:
- **Title Bar**: Shows camera name.
- **Toolbar**:
    - Camera Selector (Dropdown).
    - Settings Gear (Resolution, Overlays).
    - Lock Toggle (Lock to current camera).
- **Viewport Area**: Displays the rendered texture.
- **Overlays**: Drawn via `ImGui::GetWindowDrawList()`.

### 4.2 Smart Overlays
Overlays are rendered in screen space on top of the texture:
- **Safe Frames**: TV safe, 16:9, 4:3 guides.
- **Center Marker**: Crosshair.
- **Field of View**: Visual representation of the frustum limits (if applicable).
- **Camera Stats**: Resolution, Focal Length, etc.

### 4.3 Interaction
- **Navigation**:
    - Scroll: Zoom (modifies FOV or moves camera depending on mode).
    - Right-Drag: Pan/Rotate (modifies camera transform).
    - Double-Click: Reset view.
- **Selection**: Clicking the viewport selects the camera entity in the editor.

## 5. Synchronization

### 5.1 Bidirectional Sync
- **Property to Preview**: Changes in the Property Panel (e.g., FOV slider) immediately update the preview projection matrix.
- **Preview to Property**: Manipulating the preview (e.g., zooming) updates the `CameraComponent` and `CameraRigComponent`, which reflects in the Property Panel.

### 5.2 Frustum Visualization
- The main 3D viewport renders wireframe frustums for all active cameras.
- The frustum for the *currently selected* camera or *active preview* camera is highlighted.

## 6. Implementation Plan

### Phase 1: Rendering Backend (Week 1)
- [ ] Implement `RenderTarget` struct in Vulkan backend.
- [ ] Create `CreateRenderTarget` and `DestroyRenderTarget` functions.
- [ ] Refactor `DrawFrame` to support offscreen rendering passes.
- [ ] Implement `RenderSceneToTarget` function.

### Phase 2: Preview System Core (Week 2)
- [ ] Create `CameraPreviewManager` and `PreviewContext` structs.
- [ ] Implement lifecycle management (Add/Remove preview).
- [ ] Integrate with `EditorUI` to render basic ImGui windows with placeholder textures.

### Phase 3: UI & Interaction (Week 3)
- [ ] Connect `RenderSceneToTarget` to ImGui windows.
- [ ] Implement Camera Selector dropdown.
- [ ] Add input handling for viewport navigation.
- [ ] Implement Overlays (Safe frames, stats).

### Phase 4: Optimization & Polish (Week 4)
- [ ] Implement render throttling and visibility culling.
- [ ] Add session persistence (save/restore layouts).
- [ ] Add Frustum visualization in main viewport.
- [ ] Stress test with multiple viewports.

## 7. Data Structures

```c
struct RenderTarget {
    VkImage image;
    VkImageView view;
    VkDeviceMemory memory;
    VkFramebuffer framebuffer;
    VkDescriptorSet descriptor_set; // For ImGui
    uint32_t width;
    uint32_t height;
};

struct PreviewContext {
    struct LEEntityHandle camera_entity;
    struct RenderTarget* target;
    char window_name[64];
    bool is_visible;
    bool update_every_frame;
    
    // Settings
    bool show_overlays;
    bool show_safe_frames;
    float resolution_scale;
};

struct CameraPreviewManager {
    struct PreviewContext previews[MAX_PREVIEWS];
    int preview_count;
};
```
