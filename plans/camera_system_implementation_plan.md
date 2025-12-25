# Camera System Implementation Plan

## Phase 1: Core Infrastructure (Week 1)

### 1.1 Extend Camera Component Structure
**Files**: `src/core/component.h`, `src/core/component.c`
**Tasks**:
- Add `CameraProjectionType` enum (Perspective/Orthographic)
- Add `CameraBehaviorType` enum (EditorFree, EditorOrbit, GameFollow, GameFixed, Cinematic)
- Extend `CameraComponent` union with behavior-specific data
- Update `InitCameraComponent` to initialize new fields
- Add helper functions for projection toggling

**API Changes**:
```c
// New functions
void CameraComponent_SetProjection(struct CameraComponent* cam, enum CameraProjectionType type);
void CameraComponent_SetBehavior(struct CameraComponent* cam, enum CameraBehaviorType type);
void CameraComponent_ToggleProjection(struct CameraComponent* cam);
```

### 1.2 Create Camera Controller Base System
**Files**: `src/camera/camera_controller.h`, `src/camera/camera_controller.c`
**Tasks**:
- Define `CameraController` interface with virtual methods
- Create controller registry system
- Implement factory function for creating controllers by type
- Add update/destroy lifecycle methods

**Structure**:
```c
struct CameraController {
    void (*Update)(struct CameraController* self, float dt);
    void (*GetViewMatrix)(struct CameraController* self, float* out_matrix);
    void (*GetProjectionMatrix)(struct CameraController* self, float aspect_ratio, float* out_matrix);
    void (*HandleInput)(struct CameraController* self, struct InputEvent* event);
    void (*Destroy)(struct CameraController* self);
    void* data; // Controller-specific data
};

struct CameraController* CreateCameraController(enum CameraBehaviorType type);
```

### 1.3 Implement Smooth Movement System
**Files**: `src/camera/smooth_movement.h`, `src/camera/smooth_movement.c`
**Tasks**:
- Create `SmoothMovement` struct with velocity/acceleration fields
- Implement `UpdateSmoothMovement` with acceleration/deceleration curves
- Add damping when no input
- Support 2D and 3D movement
- Add max speed clamping

### 1.4 Update Camera System
**Files**: `src/systems/camera_system.h`, `src/systems/camera_system.c`
**Tasks**:
- Replace direct movement logic with controller system
- Maintain backward compatibility with existing API
- Add controller management to `CameraSystemState`
- Update `CameraSystemUpdate` to use active controller

## Phase 2: Editor Camera Controllers (Week 2)

### 2.1 Editor Free Camera Controller
**Files**: `src/camera/editor_free_controller.h`, `src/camera/editor_free_controller.c`
**Tasks**:
- Implement `EditorFreeCameraController` struct with movement state
- Add smooth movement for WASD keys
- Implement mouse rotation with sensitivity and smoothing
- Add panning (middle-click drag) with screen-to-world conversion
- Implement zoom (scroll wheel) with exponential curve
- Add fast movement modifier (Shift key)

**Features**:
- Acceleration/deceleration for all movements
- Mouse smoothing with configurable sensitivity
- Screen-space panning that feels intuitive
- Exponential zoom for precise control at close range

### 2.2 Editor Orbit Camera Controller
**Files**: `src/camera/editor_orbit_controller.h`, `src/camera/editor_orbit_controller.c`
**Tasks**:
- Implement `EditorOrbitCameraController` with orbital mathematics
- Add left-click drag for orbiting around target
- Implement right-click drag for dollying (move in/out)
- Add scroll wheel for zoom (adjust orbit distance)
- Implement middle-click drag for panning target position
- Add Alt+left-click for temporary free orbit

**Features**:
- Maintain up-vector consistency
- Distance constraints (min/max)
- Smooth orbital transitions
- Focus animation when target changes

### 2.3 Focus and Transition System
**Files**: `src/camera/camera_transition.h`, `src/camera/camera_transition.c`
**Tasks**:
- Create `CameraTransition` system for smooth animations
- Implement `FocusCameraOnSelection` function
- Add easing functions (linear, ease-in-out, cubic)
- Support position and rotation interpolation
- Add transition interruption handling

## Phase 3: Game Camera Controllers (Week 3)

### 3.1 Game Follow Camera Controller
**Files**: `src/camera/game_follow_controller.h`, `src/camera/game_follow_controller.c`
**Tasks**:
- Implement spring-damper system for smooth following
- Add collision avoidance using raycasting
- Implement look-ahead prediction based on target velocity
- Add occlusion handling (adjust position when obstructed)
- Support offset positions (over-shoulder, third-person)

**Features**:
- Configurable follow distance and height
- Smooth transitions when target moves quickly
- Collision prevention with environment
- Dynamic field-of-view adjustment during movement

### 3.2 Game Fixed Camera Controller
**Files**: `src/camera/game_fixed_controller.h`, `src/camera/game_fixed_controller.c`
**Tasks**:
- Implement static camera positioning
- Add look-at target tracking
- Support scripted camera movements
- Add transitions between fixed points

### 3.3 Camera Constraints System
**Files**: `src/camera/camera_constraints.h`, `src/camera/camera_constraints.c`
**Tasks**:
- Create `WorldBounds` structure for level constraints
- Implement `ConstrainCameraToBounds` function
- Add view angle constraints
- Implement distance constraints
- Add collision constraints with geometry

## Phase 4: Input Integration (Week 4)

### 4.1 Camera Input Bindings
**Files**: `src/input/camera_input_bindings.h`, `src/input/camera_input_bindings.c`
**Tasks**:
- Create camera-specific input context
- Bind all camera actions to keys/mouse
- Implement context switching between editor/game modes
- Add input smoothing and filtering

**Input Actions**:
- Movement: WASD, QE
- Rotation: Mouse right-click + drag
- Panning: Mouse middle-click + drag
- Zoom: Scroll wheel
- Special: F (focus), P (toggle projection), R (reset)

### 4.2 Input Event Processing
**Tasks**:
- Convert input manager actions to camera controller events
- Handle multiple input sources (mouse, keyboard, gamepad)
- Implement input buffering for smooth transitions
- Add input configuration system

### 4.3 Context Switching
**Tasks**:
- Update `EditorToggleMode` to switch camera contexts
- Implement smooth transitions between editor/game cameras
- Preserve camera state during mode switches
- Add mode-specific input overrides

## Phase 5: Integration & Polish (Week 5)

### 5.1 Integration with Existing Systems
**Tasks**:
- Update `level_editor_cartridge.cpp` to use new camera system
- Replace direct GLFW calls with input manager actions
- Integrate with selection system for focus feature
- Connect with level bounds system for constraints

### 5.2 Debug Visualization
**Files**: `src/camera/camera_debug.h`, `src/camera/camera_debug.c`
**Tasks**:
- Implement camera frustum visualization
- Add movement vector display
- Show target and focus points
- Display constraints and bounds
- Add performance metrics overlay

### 5.3 Performance Optimization
**Tasks**:
- Profile camera update loop
- Optimize matrix calculations
- Implement lazy evaluation for unchanged cameras
- Cache computed values
- Reduce per-frame allocations

### 5.4 Configuration System
**Files**: `src/camera/camera_config.h`, `src/camera/camera_config.c`
**Tasks**:
- Create camera configuration structure
- Implement save/load from JSON/INI
- Add user preferences (sensitivity, invert axes, etc.)
- Support multiple camera profiles

## Phase 6: Testing & Refinement (Week 6)

### 6.1 Unit Tests
**Files**: `tests/camera/*.c`
**Tasks**:
- Test smooth movement system
- Test projection matrix generation
- Test camera constraints
- Test focus and transition system
- Test input processing

### 6.2 Integration Tests
**Tasks**:
- Test editor ↔ game mode transitions
- Test camera with different level sizes
- Test collision avoidance
- Test performance under load
- Test edge cases (extreme bounds, etc.)

### 6.3 User Testing
**Tasks**:
- Gather feedback on camera "feel"
- Adjust sensitivity and smoothing parameters
- Refine acceleration curves
- Polish visual feedback
- Document controls and features

## Detailed Implementation Notes

### Smooth Movement Implementation

```c
// Example implementation for EditorFreeCameraController
void EditorFreeController_Update(struct CameraController* base, float dt) {
    struct EditorFreeController* self = (struct EditorFreeController*)base->data;
    
    // Process input
    float move_input[3] = {0};
    if (self->input_state.move_forward) move_input[2] += 1.0f;
    if (self->input_state.move_backward) move_input[2] -= 1.0f;
    if (self->input_state.move_left) move_input[0] -= 1.0f;
    if (self->input_state.move_right) move_input[0] += 1.0f;
    if (self->input_state.move_up) move_input[1] += 1.0f;
    if (self->input_state.move_down) move_input[1] -= 1.0f;
    
    // Normalize diagonal movement
    if (Vec3LengthSquared(move_input) > 1.0f) {
        Vec3Normalize(move_input);
    }
    
    // Apply fast movement modifier
    float speed = self->config.movement_speed;
    if (self->input_state.fast_move) {
        speed *= self->config.fast_move_multiplier;
    }
    
    // Update smooth movement
    Vec3Scale(move_input, speed, self->movement.target_velocity);
    UpdateSmoothMovement(&self->movement, dt);
    
    // Apply movement to camera position
    float movement_delta[3];
    Vec3Scale(self->movement.current_velocity, dt, movement_delta);
    
    // Transform movement delta by camera orientation
    float world_delta[3];
    TransformVectorByOrientation(movement_delta, self->orientation, world_delta);
    Vec3Add(self->position, world_delta, self->position);
    
    // Apply constraints
    if (self->bounds) {
        ConstrainCameraToBounds(self->position, self->bounds);
    }
    
    // Update view matrix
    UpdateViewMatrix(self);
}
```

### Input Processing Example

```c
void EditorFreeController_HandleInput(struct CameraController* base, struct InputEvent* event) {
    struct EditorFreeController* self = (struct EditorFreeController*)base->data;
    
    switch (event->type) {
        case INPUT_EVENT_KEY:
            if (strcmp(event->action_name, "CameraMoveForward") == 0) {
                self->input_state.move_forward = event->value > 0.5f;
            }
            // ... handle other movement keys
            break;
            
        case INPUT_EVENT_MOUSE_DELTA:
            if (self->input_state.rotating) {
                // Apply mouse rotation
                float yaw = -event->delta_x * self->config.mouse_sensitivity;
                float pitch = -event->delta_y * self->config.mouse_sensitivity;
                
                // Apply smoothing
                self->rotation_smoothing.target_yaw += yaw;
                self->rotation_smoothing.target_pitch += pitch;
            }
            break;
            
        case INPUT_EVENT_MOUSE_BUTTON:
            if (event->button == GLFW_MOUSE_BUTTON_RIGHT) {
                self->input_state.rotating = event->pressed;
                if (event->pressed) {
                    // Capture mouse for rotation
                    glfwSetInputMode(self->window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
                } else {
                    glfwSetInputMode(self->window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
                }
            }
            break;
            
        case INPUT_EVENT_MOUSE_WHEEL:
            // Handle zoom
            float zoom_amount = event->delta_y * self->config.zoom_speed;
            self->input_state.zoom_target += zoom_amount;
            break;
    }
}
```

## File Dependencies

```
src/camera/camera_controller.h
    ├── src/core/component.h
    ├── src/math_util.h
    └── src/input/input_manager.h

src/camera/editor_free_controller.c
    ├── src/camera/camera_controller.h
    ├── src/camera/smooth_movement.h
    └── src/camera/camera_constraints.h

src/systems/camera_system.c
    ├── src/camera/camera_controller.h
    ├── src/camera/editor_free_controller.h
    ├── src/camera/game_follow_controller.h
    └── src/input/camera_input_bindings.h
```

## Build Configuration

Update `CMakeLists.txt`:
```cmake
# Camera module
set(CAMERA_SOURCES
    src/camera/camera_controller.c
    src/camera/smooth_movement.c
    src/camera/editor_free_controller.c
    src/camera/editor_orbit_controller.c
    src/camera/game_follow_controller.c
    src/camera/camera_constraints.c
    src/camera/camera_transition.c
    src/input/camera_input_bindings.c
)

add_library(camera ${CAMERA_SOURCES})
target_link_libraries(camera PUBLIC core input math)
```

## Migration Strategy

1. **Phase 1**: Keep existing API, add new functions alongside old ones
2. **Phase 2**: Mark old camera functions as deprecated with warnings
3. **Phase 3**: Update level editor cartridge to use new system
4. **Phase 4**: Remove deprecated functions after testing confirms compatibility
5. **Phase 5**: Final cleanup and optimization

## Success Criteria

1. **Smoothness**: Camera movements feel natural without jerkiness
2. **Responsiveness**: Input lag < 50ms for all controls
3. **Intuitiveness**: New users can operate camera without instructions
4. **Performance**: Camera system uses < 1ms per frame
5. **Reliability**: No crashes or unexpected behavior in edge cases
6. **Flexibility**: Easy to configure and extend for different use cases

## Risk Mitigation

1. **Backward Compatibility**: Maintain old API during transition
2. **Incremental Development**: Each phase independently testable
3. **Extensive Testing**: Unit tests for all new components
4. **Performance Monitoring**: Profile regularly to catch regressions
5. **User Feedback**: Gather early feedback on camera feel

## Timeline Summary

- **Week 1-2**: Core infrastructure and editor cameras
- **Week 3**: Game cameras and constraints
- **Week 4**: Input integration
- **Week 5**: Polish and optimization
- **Week 6**: Testing and refinement

This plan provides a clear roadmap for implementing a robust, intuitive camera system that addresses the current "wonky" feel while adding professional-grade features for both level editing and gameplay.