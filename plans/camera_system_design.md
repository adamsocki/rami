# Robust Camera System Design for Level Editor & Game

## Overview
A modular camera system supporting both level editor and gameplay with intuitive controls, smooth movement, and flexible behaviors.

## Current System Analysis

### Strengths
- Basic camera component system exists
- Input manager with context switching implemented
- Camera modes defined (Free, Orbital, Follow, Fixed)
- View/projection matrix generation working

### Weaknesses
- No smooth movement (instant velocity changes)
- No orthographic projection support
- Limited camera behaviors implemented
- No pan/zoom/rotate with intuitive controls
- No focus on selection feature
- No movement constraints
- "Wonky" feel due to lack of acceleration/deceleration

## Architecture Design

### Core Principles
1. **Modular Behaviors**: Separate camera controllers for different use cases
2. **Smooth Interpolation**: All movements use acceleration/deceleration curves
3. **Input-Agnostic**: Camera controllers work with any input source
4. **Extensible**: Easy to add new camera behaviors
5. **Performance**: Minimal overhead, suitable for real-time applications

### Component Structure

```c
// Enhanced Camera Component
struct CameraComponent {
    struct ComponentHeader header;
    
    // Projection settings
    enum CameraProjectionType {
        Projection_Perspective,
        Projection_Orthographic
    } projection_type;
    
    float fov;              // Perspective: vertical FOV in degrees
    float ortho_size;       // Orthographic: half-height of view volume
    float near_plane;
    float far_plane;
    float aspect_ratio;
    
    // Behavior settings
    enum CameraBehaviorType {
        Behavior_EditorFree,     // Editor free movement (WASD + mouse)
        Behavior_EditorOrbit,    // Editor orbit around selection
        Behavior_GameFollow,      // Game follow with smoothing
        Behavior_GameFixed,       // Game fixed position
        Behavior_Cinematic        // Cinematic sequence
    } behavior_type;
    
    // Behavior-specific data
    union {
        struct {
            float movement_speed;
            float mouse_sensitivity;
            float acceleration;
            float deceleration;
            float max_speed;
        } editor_free;
        
        struct {
            float target[3];
            float distance;
            float min_distance;
            float max_distance;
            float rotation_speed;
            float zoom_speed;
        } editor_orbit;
        
        struct {
            int target_entity_id;
            float offset[3];
            float follow_speed;
            float look_ahead_distance;
            float spring_constant;
            float damping_factor;
        } game_follow;
        
        struct {
            float look_at[3];
            float up_vector[3];
        } game_fixed;
    } behavior_data;
    
    int is_active;
};
```

### Camera Controller System

```
┌─────────────────────────────────────────────────────────┐
│                    Camera System                         │
├─────────────────────────────────────────────────────────┤
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────┐     │
│  │ EditorFree  │  │ EditorOrbit │  │ GameFollow  │     │
│  │ Controller │  │ Controller  │  │ Controller  │     │
│  └─────────────┘  └─────────────┘  └─────────────┘     │
│           │               │               │            │
│  ┌──────────────────────────────────────────────────┐  │
│  │             Common Camera Interface              │  │
│  │  • Update(float dt)                             │  │
│  │  • GetViewMatrix()                              │  │
│  │  • GetProjectionMatrix()                        │  │
│  │  • HandleInput(InputEvent)                      │  │
│  └──────────────────────────────────────────────────┘  │
│           │                                             │
│  ┌──────────────────────────────────────────────────┐  │
│  │           Smoothing & Constraints               │  │
│  │  • Acceleration curves                          │  │
│  │  • Velocity damping                             │  │
│  │  • Bounds checking                              │  │
│  │  • Clamping                                      │  │
│  └──────────────────────────────────────────────────┘  │
└─────────────────────────────────────────────────────────┘
```

### Camera Controllers

#### 1. Editor Free Camera Controller
- **Purpose**: Free movement in 3D space for level editing
- **Controls**:
  - WASD: Move horizontally
  - Q/E: Move up/down
  - Right-click + drag: Rotate view
  - Middle-click + drag: Pan (move camera perpendicular to view)
  - Scroll wheel: Zoom (move forward/backward)
  - Shift: Fast movement modifier
  - F: Focus on selected object
- **Features**:
  - Acceleration/deceleration for smooth starts/stops
  - Mouse smoothing for rotation
  - Zoom with exponential curve
  - Pan with screen-space to world-space conversion

#### 2. Editor Orbit Camera Controller
- **Purpose**: Orbit around selected object for precise editing
- **Controls**:
  - Left-click + drag: Orbit around target
  - Right-click + drag: Dolly (move closer/farther)
  - Scroll wheel: Zoom (adjust orbit distance)
  - Middle-click + drag: Pan target position
  - Alt + left-click: Free orbit (temporary free camera)
- **Features**:
  - Smooth orbital motion
  - Distance constraints (min/max)
  - Focus on selection with animation
  - Up vector maintenance

#### 3. Game Follow Camera Controller
- **Purpose**: Follow player character with cinematic feel
- **Controls**:
  - Automatic following of target entity
  - Optional player-controlled rotation
  - Look-ahead prediction
- **Features**:
  - Spring-damper system for smooth following
  - Collision avoidance
  - Occlusion handling
  - Dynamic field-of-view adjustment

#### 4. Game Fixed Camera Controller
- **Purpose**: Fixed camera positions (cinematic, security cameras)
- **Features**:
  - Static or scripted movement
  - Look-at target tracking
  - Transition between fixed points

### Smooth Movement System

```c
struct SmoothMovement {
    float current_velocity[3];
    float target_velocity[3];
    float acceleration;
    float deceleration;
    float max_speed;
    float damping_factor;
};

void UpdateSmoothMovement(struct SmoothMovement* movement, float dt) {
    // Calculate acceleration vector
    float accel_vec[3];
    Vec3Subtract(movement->target_velocity, movement->current_velocity, accel_vec);
    
    // Determine if accelerating or decelerating
    float target_speed = Vec3Length(movement->target_velocity);
    float current_speed = Vec3Length(movement->current_velocity);
    
    float accel_rate = (target_speed > current_speed) ? 
                       movement->acceleration : movement->deceleration;
    
    // Apply acceleration
    if (Vec3LengthSquared(accel_vec) > 0.001f) {
        Vec3Normalize(accel_vec);
        Vec3Scale(accel_vec, accel_rate * dt, accel_vec);
        
        // Add to current velocity
        Vec3Add(movement->current_velocity, accel_vec, movement->current_velocity);
        
        // Clamp to max speed
        float speed = Vec3Length(movement->current_velocity);
        if (speed > movement->max_speed) {
            Vec3Scale(movement->current_velocity, movement->max_speed / speed, 
                     movement->current_velocity);
        }
    }
    
    // Apply damping when no input
    if (target_speed < 0.001f) {
        Vec3Scale(movement->current_velocity, 1.0f - movement->damping_factor * dt,
                 movement->current_velocity);
    }
}
```

### Input Mapping

```c
// Camera-specific input actions
enum CameraInputActions {
    // Movement
    CAM_MOVE_FORWARD,
    CAM_MOVE_BACKWARD,
    CAM_MOVE_LEFT,
    CAM_MOVE_RIGHT,
    CAM_MOVE_UP,
    CAM_MOVE_DOWN,
    CAM_FAST_MOVE,
    
    // Rotation
    CAM_ROTATE_X,
    CAM_ROTATE_Y,
    
    // Panning
    CAM_PAN_X,
    CAM_PAN_Y,
    
    // Zoom
    CAM_ZOOM_IN,
    CAM_ZOOM_OUT,
    
    // Special
    CAM_FOCUS_SELECTION,
    CAM_TOGGLE_PROJECTION,
    CAM_RESET_VIEW
};

// Input context for editor camera
static void SetupEditorCameraInput(struct InputManager* input) {
    struct InputContext* ctx = InputManager_CreateContext(input, "EditorCamera", 25);
    
    // Movement (WASD + QE)
    InputContext_BindState(ctx, "CameraMoveForward", GLFW_KEY_W, INPUT_MOD_NONE);
    InputContext_BindState(ctx, "CameraMoveBackward", GLFW_KEY_S, INPUT_MOD_NONE);
    InputContext_BindState(ctx, "CameraMoveLeft", GLFW_KEY_A, INPUT_MOD_NONE);
    InputContext_BindState(ctx, "CameraMoveRight", GLFW_KEY_D, INPUT_MOD_NONE);
    InputContext_BindState(ctx, "CameraMoveUp", GLFW_KEY_Q, INPUT_MOD_NONE);
    InputContext_BindState(ctx, "CameraMoveDown", GLFW_KEY_E, INPUT_MOD_NONE);
    InputContext_BindState(ctx, "CameraFastMove", GLFW_KEY_LEFT_SHIFT, INPUT_MOD_NONE);
    
    // Mouse look (right-click + drag)
    InputContext_BindMouseDelta(ctx, "CameraRotateX", "CameraRotateY");
    
    // Pan (middle-click + drag)
    InputContext_BindMouseDelta(ctx, "CameraPanX", "CameraPanY");
    
    // Zoom (scroll wheel)
    InputContext_BindAxis(ctx, "CameraZoom", INPUT_MOUSE_WHEEL_Y);
    
    // Special keys
    InputContext_BindButton(ctx, "CameraFocusSelection", GLFW_KEY_F, INPUT_MOD_NONE);
    InputContext_BindButton(ctx, "CameraToggleProjection", GLFW_KEY_P, INPUT_MOD_NONE);
    InputContext_BindButton(ctx, "CameraResetView", GLFW_KEY_R, INPUT_MOD_NONE);
}
```

### Projection System

```c
enum CameraProjectionType {
    Projection_Perspective,
    Projection_Orthographic
};

void GetCameraProjectionMatrix(struct CameraComponent* camera, float aspect_ratio, 
                              float* out_matrix) {
    if (camera->projection_type == Projection_Perspective) {
        float fov_rad = camera->fov * 3.14159f / 180.0f;
        Mat4Perspective(fov_rad, aspect_ratio, 
                       camera->near_plane, camera->far_plane, out_matrix);
    } else {
        float half_width = camera->ortho_size * aspect_ratio;
        Mat4Orthographic(-half_width, half_width,
                        -camera->ortho_size, camera->ortho_size,
                        camera->near_plane, camera->far_plane, out_matrix);
    }
}

void ToggleCameraProjection(struct CameraComponent* camera) {
    if (camera->projection_type == Projection_Perspective) {
        camera->projection_type = Projection_Orthographic;
        // Calculate ortho size based on current distance
        float distance = Vec3Length(camera_position);
        camera->ortho_size = distance * tanf(camera->fov * 0.5f * 3.14159f / 180.0f);
    } else {
        camera->projection_type = Projection_Perspective;
    }
}
```

### Focus System

```c
void FocusCameraOnSelection(struct CameraComponent* camera, 
                           struct TransformComponent* target_transform,
                           float animation_duration) {
    if (!target_transform) return;
    
    // Calculate target position (offset behind target)
    float target_pos[3];
    float camera_offset[3] = {0, 0, 5.0f}; // Default offset
    
    // Transform offset to world space based on target orientation
    // (Simplified: just place camera behind target)
    target_pos[0] = target_transform->position[0] - camera_offset[2];
    target_pos[1] = target_transform->position[1] + camera_offset[1];
    target_pos[2] = target_transform->position[2];
    
    // Start smooth transition
    StartCameraTransition(camera, target_pos, 
                         target_transform->position, animation_duration);
}

void StartCameraTransition(struct CameraComponent* camera,
                          float target_position[3],
                          float target_look_at[3],
                          float duration) {
    // Store start position
    memcpy(camera->transition.start_position, camera->position, sizeof(float) * 3);
    memcpy(camera->transition.start_look_at, camera->look_at, sizeof(float) * 3);
    
    // Store target
    memcpy(camera->transition.target_position, target_position, sizeof(float) * 3);
    memcpy(camera->transition.target_look_at, target_look_at, sizeof(float) * 3);
    
    // Initialize timing
    camera->transition.duration = duration;
    camera->transition.elapsed = 0.0f;
    camera->transition.active = 1;
}

void UpdateCameraTransition(struct CameraComponent* camera, float dt) {
    if (!camera->transition.active) return;
    
    camera->transition.elapsed += dt;
    float t = camera->transition.elapsed / camera->transition.duration;
    
    if (t >= 1.0f) {
        // Transition complete
        memcpy(camera->position, camera->transition.target_position, sizeof(float) * 3);
        memcpy(camera->look_at, camera->transition.target_look_at, sizeof(float) * 3);
        camera->transition.active = 0;
        return;
    }
    
    // Apply easing function (cubic ease-in-out)
    float eased_t = t < 0.5f ? 4.0f * t * t * t : 1.0f - powf(-2.0f * t + 2.0f, 3.0f) / 2.0f;
    
    // Interpolate position
    Vec3Lerp(camera->transition.start_position,
             camera->transition.target_position,
             eased_t, camera->position);
    
    // Interpolate look-at target
    Vec3Lerp(camera->transition.start_look_at,
             camera->transition.target_look_at,
             eased_t, camera->look_at);
}
```

### Constraints System

```c
struct WorldBounds {
    float min[3];
    float max[3];
    int enabled;
};

void ConstrainCameraToBounds(struct CameraComponent* camera, 
                            struct WorldBounds* bounds) {
    if (!bounds || !bounds->enabled) return;
    
    // Clamp position to bounds
    for (int i = 0; i < 3; i++) {
        if (camera->position[i] < bounds->min[i]) {
            camera->position[i] = bounds->min[i];
        }
        if (camera->position[i] > bounds->max[i]) {
            camera->position[i] = bounds->max[i];
        }
    }
    
    // Optional: Adjust look-at to keep target in bounds
    // (Implementation depends on camera behavior)
}
```

## Implementation Plan

### Phase 1: Core Infrastructure
1. **Extend CameraComponent** with new fields for projection type, behavior data
2. **Create CameraController base interface** with common methods
3. **Implement SmoothMovement system** for acceleration/deceleration
4. **Add projection toggling** (perspective ↔ orthographic)

### Phase 2: Editor Camera Controllers
1. **Implement EditorFreeCameraController** with smooth WASD movement
2. **Add mouse rotation** with sensitivity and smoothing
3. **Implement panning** (middle-click drag)
4. **Add zoom** (scroll wheel with exponential curve)
5. **Implement focus on selection** with smooth transition

### Phase 3: Game Camera Controllers
1. **Implement GameFollowCameraController** with spring-damper system
2. **Add collision avoidance** (raycast to prevent clipping)
3. **Implement look-ahead prediction** for dynamic movement
4. **Add occlusion handling** (adjust position when obstructed)

### Phase 4: Integration & Polish
1. **Integrate with input manager** context switching
2. **Add level bounds constraints**
3. **Implement camera transitions** between behaviors
4. **Add debug visualization** (frustum, target, bounds)
5. **Performance optimization** and profiling

## File Structure

```
src/camera/
├── camera_controller.h          // Base controller interface
├── camera_controller.c
├── editor_free_controller.h     // Editor free camera
├── editor_free_controller.c
├── editor_orbit_controller.h    // Editor orbit camera
├── editor_orbit_controller.c
├── game_follow_controller.h     // Game follow camera
├── game_follow_controller.c
├── smooth_movement.h           // Smooth movement system
├── smooth_movement.c
├── camera_constraints.h        // Bounds and constraints
└── camera_constraints.c

src/systems/
├── camera_system.h             // Updated system
└── camera_system.c

src/input/
├── camera_input_bindings.h     // Camera-specific input
└── camera_input_bindings.c
```

## Best Practices for Intuitive Camera

### 1. **Predictable Movement**
- Use acceleration/deceleration curves for smooth starts/stops
- Maintain consistent speed regardless of frame rate
- Avoid sudden jumps or teleportation

### 2. **Natural Controls**
- Right-click + drag for rotation (industry standard)
- Middle-click + drag for panning (CAD/3D software standard)
- Scroll wheel for zoom (universal convention)
- WASD for movement (gaming standard)

### 3. **Visual Feedback**
- Show camera frustum in editor mode
- Highlight focused object
- Display movement constraints
- Provide on-screen controls hints

### 4. **Performance Considerations**
- Use lazy evaluation for matrix updates
- Cache computed values when possible
- Avoid per-frame allocations
- Profile and optimize hot paths

### 5. **User Experience**
- Provide configurable sensitivity settings
- Support both mouse and gamepad input
- Include undo/redo for camera movements
- Save/restore camera state with level

## Success Metrics

1. **Smoothness**: No jerky movements or sudden jumps
2. **Responsiveness**: Input to movement delay < 50ms
3. **Intuitiveness**: Users can operate camera without instructions
4. **Flexibility**: Easy to switch between editor/game modes
5. **Performance**: < 0.5ms per camera update

## Migration Strategy

1. **Backward Compatibility**: Keep existing CameraComponent API
2. **Gradual Adoption**: New features optional, old code continues working
3. **Deprecation Warning**: Mark old functions for future removal
4. **Testing**: Ensure all existing camera functionality preserved

## Example Usage

```c
// Editor mode setup
struct CameraComponent* editor_cam = GetEditorCamera();
editor_cam->projection_type = Projection_Perspective;
editor_cam->behavior_type = Behavior_EditorFree;

// Game mode setup
struct CameraComponent* game_cam = GetGameCamera();
game_cam->projection_type = Projection_Perspective;
game_cam->behavior_type = Behavior_GameFollow;
game_cam->behavior_data.game_follow.target_entity_id = player_id;
game_cam->behavior_data.game_follow.follow_speed = 5.0f;

// Toggle projection
if (InputManager_GetActionPressed(input, "CameraToggleProjection")) {
    ToggleCameraProjection(active_camera);
}

// Focus on selection
if (InputManager_GetActionPressed(input, "CameraFocusSelection")) {
    struct TransformComponent* selected = GetSelectedTransform();
    FocusCameraOnSelection(active_camera, selected, 0.5f);
}
```

## Conclusion

This design provides a robust, modular camera system that addresses the current "wonky" feel while adding professional-grade features for both level editing and gameplay. The system builds on existing infrastructure (input manager, component system) while providing clear migration path and extensibility for future needs.