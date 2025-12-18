# Editor Camera Improvements

## Status: COMPLETED

All improvements have been implemented and tested.

## Summary
1. Change camera up/down keys from SPACE/SHIFT to **C/V** - DONE
2. Add keyboard shortcut to **toggle between editor and level camera** (F1) - DONE
3. Add **camera visualizer** (frustum + position/direction gizmo like Blender) - DONE

---

## Part 1: Change Up/Down Keys to C/V - COMPLETED

**File:** `src/cartridges/level_editor_cartridge.cpp`

**Changes Made:**
- Lines 275-276 (editor mode): `GLFW_KEY_SPACE` -> `GLFW_KEY_C`, `GLFW_KEY_LEFT_SHIFT` -> `GLFW_KEY_V`
- Lines 319-320 (play mode): Same changes

**New Controls:**
| Key | Action |
|-----|--------|
| W/S | Forward/backward |
| A/D | Strafe left/right |
| **C** | Move up |
| **V** | Move down |

---

## Part 2: Camera Toggle Shortcut (F1) - COMPLETED

**File:** `src/cartridges/level_editor_cartridge.cpp`

**Implementation (lines 251-257):**
```c
// Toggle Editor/Level Camera (F1)
static int last_f1_state = GLFW_RELEASE;
int f1_state = glfwGetKey(rami->window, GLFW_KEY_F1);
if (f1_state == GLFW_PRESS && last_f1_state == GLFW_RELEASE) {
    ToggleEditorCamera();
}
last_f1_state = f1_state;
```

---

## Part 3: Camera Visualizer (Blender-style) - COMPLETED

**Goal:** Show level camera as a 3D gizmo in the scene with:
1. Camera frustum (wireframe pyramid showing view cone)
2. Camera body (small box at camera position)
3. Direction indicator (axes at camera position)
4. Camera cone (lines from camera to near plane corners)

### Implementation Details

#### Step 1: Added Mat4Inverse() function
**File:** `src/math_util.cpp` (lines 107-237)

Added 4x4 matrix inverse using cofactor expansion, needed to transform NDC corners back to world space.

#### Step 2: Implemented AddDebugFrustum()
**File:** `src/editor/debug_render.cpp` (lines 436-512)

The function now:
1. Computes view-projection matrix and inverts it
2. Transforms 8 NDC corners (-1 to 1 for x/y, 0 to 1 for z in Vulkan) to world space
3. Draws near plane rectangle (4 lines)
4. Draws far plane rectangle (4 lines)
5. Draws 4 connecting edges between near and far planes
6. Extracts camera position from inverse view matrix
7. Draws camera body as wireframe box at camera position
8. Draws RGB axes at camera position showing orientation
9. Draws lines from camera to near plane corners (camera cone)

#### Step 3: Added level camera matrix helpers
**File:** `src/systems/camera_system.h` (lines 66-68)
**File:** `src/systems/camera_system.cpp` (lines 444-498)

Added two new functions:
- `GetLevelCameraViewMatrix()` - Returns the level camera's view matrix
- `GetLevelCameraProjectionMatrix()` - Returns the level camera's projection matrix

These are needed to get the level camera matrices specifically (not the current active camera) for frustum visualization.

#### Step 4: Wired up in vulkan.cpp
**File:** `src/vulkan.cpp` (lines 1792-1800)

```c
// Render level camera frustum when using editor camera
if (g_debug_render.show_camera_frustum && g_camera_system.use_editor_camera) {
    mat4 level_view, level_proj;
    float aspect = (float)vk_ctx->swapchain_extent.width / (float)vk_ctx->swapchain_extent.height;
    if (GetLevelCameraViewMatrix(level_view) && GetLevelCameraProjectionMatrix(aspect, level_proj)) {
        float frustum_color[3] = {1.0f, 0.8f, 0.2f};  // Yellow/orange
        AddDebugFrustum(level_view, level_proj, frustum_color);
    }
}
```

The frustum is only rendered when:
- `show_camera_frustum` is enabled in Debug Panel (F3)
- Editor camera is active (so you can see the level camera's frustum)

---

## Files Modified

| File | Changes |
|------|---------|
| `src/cartridges/level_editor_cartridge.cpp` | C/V keys (lines 275-276, 319-320), F1 toggle (lines 251-257) |
| `src/math_util.h` | Added `Mat4Inverse()` declaration (line 24) |
| `src/math_util.cpp` | Added `Mat4Inverse()` implementation (lines 107-237) |
| `src/editor/debug_render.cpp` | Implemented `AddDebugFrustum()` with full frustum visualization (lines 436-512) |
| `src/systems/camera_system.h` | Added `GetLevelCameraViewMatrix()` and `GetLevelCameraProjectionMatrix()` declarations (lines 66-68) |
| `src/systems/camera_system.cpp` | Added level camera matrix helper implementations (lines 444-498) |
| `src/vulkan.cpp` | Wired up frustum rendering (lines 1792-1800) |

---

## How to Use

### Camera Controls
| Key | Action |
|-----|--------|
| W/A/S/D | Move forward/left/backward/right |
| C | Move up |
| V | Move down |
| Right Mouse + Move | Rotate camera |
| F1 | Toggle between editor and level camera |
| F3 | Toggle Debug Panel |

### Camera Frustum Visualization
1. Press F3 to open Debug Panel
2. Enable "Show Camera Frustum" checkbox
3. The level camera's frustum will be rendered in yellow/orange when using the editor camera

---

## How Editor Camera Works

The editor camera is a **free-flying camera** in `camera_system.cpp`:

- **MoveEditorCamera()** - Moves camera based on WASD/C/V input
- **RotateEditorCamera()** - Rotates camera based on mouse delta (when RMB held)
- **ToggleEditorCamera()** - Switches between editor and level camera
- **UseEditorCamera(1/0)** - Explicitly sets which camera to use

**State stored in:** `g_camera_system.editor_camera` and `g_camera_system.editor_transform`

**Camera selection flag:** `g_camera_system.use_editor_camera` (1 = editor, 0 = level)
